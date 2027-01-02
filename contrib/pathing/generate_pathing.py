#!/usr/bin/env python3
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

"""Makes the server's pathing directory from a 1.12 client.

    generate_pathing.py [--client <client>/Data] [--output <DataDir>/pathing]

Without these it reads Data in the current directory and writes to pathing there, like the other extractors.

Runs PathingPrepare, then PathingBuilder for the maps and the WMOs of game objects,
and gives the results the names that mangosd looks for:

    <map id>_<x>_<y>.pm4   a tile, with the numbers of its ADT
    go<display id>.pd4     a game object's model, for units on transports

Both programs are built with the other extractors (-DBUILD_EXTRACTORS=ON).
Keep to what Python 3.4 has: it is the last one for Windows XP.
generate_pathing.sh does the same without Python. Whoever changes one has to change the other.
"""
import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
EXE = '.exe' if os.name == 'nt' else ''


def absolute(path):
    return os.path.abspath(str(path))


def run_tool(tool, arguments, use):
    process = subprocess.Popen([absolute(tool)] + arguments, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    lines = []
    try:
        for line in process.stdout:
            lines.append(line.decode('utf-8', 'replace').rstrip('\r\n'))
            print(use(lines[-1]), flush=True)               # at once: it shows how far it is
    except BaseException:
        process.kill()                                      # or it goes on writing where the temporary files are deleted
        process.wait()
        raise
    finally:
        process.stdout.close()
    return process.wait(), '\n'.join(lines)


def read_table(path):
    with open(str(path), encoding='utf-8', errors='replace') as file:
        return {int(number): name for number, name in (line.rstrip('\n').split('\t', 1) for line in file)}


class TileCopier:
    """Gives each tile to the server's directory as soon as PathingBuilder says that it is there."""

    def __init__(self, project, output, maps):
        self.project, self.output, self.folders, self.copied = project, output, {}, set()
        self.numbers = {name.lower(): number for number, name in maps.items()}

    def server_name(self, file_name):
        match = re.fullmatch(r'(.+)_(\d+)_(\d+)\.pm4', file_name.lower())
        if match and match.group(1) in self.numbers:
            return '{:03}_{:02}_{:02}.pm4'.format(self.numbers[match.group(1)], int(match.group(2)), int(match.group(3)))

    def folder(self, name):
        # The case of the directories is that of whichever file came first.
        if name not in self.folders:
            self.folders[name] = next(path for path in self.project.glob('*/*/*') if str(path.relative_to(self.project)).lower() == name)
        return self.folders[name]

    def use(self, line):
        match = re.match(r'Wrote (.+)\\(.+\.pm4) \((\d+/\d+)\)$', line)
        name = match and self.server_name(match.group(2))
        if not name:
            return line
        try:
            folder = self.folder(match.group(1).lower().replace('\\', os.sep))
            shutil.copyfile(str(folder / match.group(2)), str(self.output / name))
        except (OSError, StopIteration):
            return line                                     # tried again in the end
        self.copied.add(name)
        return 'Wrote {} ({}, {})'.format(name, folder.name, match.group(3))


def has_floors(path):
    with open(str(path), 'rb') as file:
        data, offset = file.read(), 0
    while offset + 8 <= len(data):
        size = int.from_bytes(data[offset + 4:offset + 8], 'little')
        if data[offset:offset + 4] == b'RUSM':
            return size > 0
        offset += 8 + size
    return False


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--client', type=pathlib.Path, help="the client's Data directory, default: Data in the current one, or that itself")
    parser.add_argument('--builder', type=pathlib.Path, default=HERE / ('PathingBuilder' + EXE), help='default: beside this script')
    parser.add_argument('--prepare', type=pathlib.Path, default=HERE / ('PathingPrepare' + EXE), help='default: beside this script')
    parser.add_argument('--output', type=pathlib.Path, default=pathlib.Path('pathing'), help='<DataDir>/pathing, default: pathing in the current directory')
    parser.add_argument('--work', type=pathlib.Path, help='keep the unpacked client and the raw files here (5 GB)')
    parser.add_argument('--threads', type=int, help='default: all that the computer has')
    parser.add_argument('--maps', type=int, nargs='*', help='only the maps with these ids')
    options = parser.parse_args()
    if options.threads is not None and not 1 <= options.threads <= 256:
        parser.error('--threads has to be 1 to 256')
    threads = ['--threads', str(options.threads)] if options.threads else []
    if options.client is None:
        options.client = pathlib.Path('Data' if os.path.isdir('Data') else '.')

    with tempfile.TemporaryDirectory(prefix='pathing') as temporary:
        work = options.work or pathlib.Path(temporary)
        client, project = work / 'client', work / 'project'
        os.makedirs(str(project), exist_ok=True)

        if not (client / 'prepared').exists():
            subprocess.check_call([absolute(options.prepare), str(options.client), str(client)])
            (client / 'prepared').touch()
        os.makedirs(str(options.output), exist_ok=True)

        # The limit that suits this client, inside buildings. Later clients have 53.
        shared = ['--to', absolute(project), '--from', absolute(client), '--steepest', '50']
        maps = {number: name for number, name in read_table(client / 'maps.txt').items()
                if (not options.maps or number in options.maps) and (client / 'world/maps' / name.lower() / (name.lower() + '.wdt')).exists()}
        if not maps:
            print('found none of the maps in {}'.format(client), file=sys.stderr)
            return 1
        models = {}
        for display, name in read_table(client / 'gameobjects.txt').items():
            if name.lower().endswith('.wmo'):
                models.setdefault(name, []).append(display)
            elif (client / 'gameobjects/go{:04}.wmo'.format(display)).exists():
                models['gameobjects\\go{:04}.wmo'.format(display)] = [display]

        names = work / 'models.txt'                         # too many for a command line of Windows
        with open(str(names), 'w', encoding='utf-8', newline='\n') as file:
            file.writelines(name + '\n' for name in models)

        # All in one run, where one map has work for the threads that another one cannot use.
        copier = TileCopier(project, options.output, maps)
        arguments = [name for _, name in sorted(maps.items())] + ['--buildings', absolute(names)] + shared + threads
        code, output = run_tool(options.builder, arguments, copier.use)
        complete = set()
        for line in output.splitlines():
            match = re.match(r'(.+): finished after .* files, 0 failures;', line)
            if match:
                complete.add(match.group(1).lower())
        # A model that is left out leaves a hole in the map, but fails no tile.
        complete -= {name.lower() for name in re.findall(r'(.+): went without \d+ models', output)}
        failed = [name for _, name in sorted(maps.items()) if name.lower() not in complete]
        if code not in (0, 1):
            print('PathingBuilder ended with {}'.format(code), file=sys.stderr)
            return 1

        keys = {name: name.lower().replace('\\', os.sep)[:-4] + '.pd4' for name in models}
        written = {str(path.relative_to(project)).lower(): path for path in project.rglob('*.p[md]4')}

        print('Copying the rest to {}'.format(options.output), flush=True)
        objects = 0
        for name, displays in models.items():
            for display in displays:
                if keys[name] in written and has_floors(written[keys[name]]):
                    shutil.copyfile(str(written[keys[name]]), str(options.output / 'go{:04}.pd4'.format(display)))
                    objects += 1
                elif name.lower().endswith('.wmo') and keys[name] not in written:
                    print(name + ': no floors', file=sys.stderr)
        tiles = 0
        for path in project.rglob('*.pm4'):
            tile = copier.server_name(path.name)
            if tile:
                if tile not in copier.copied:               # kept from an earlier run
                    shutil.copyfile(str(path), str(options.output / tile))
                tiles += 1

        print('{} tiles and {} game objects in {}'.format(tiles, objects, options.output))
        if failed:
            print('Maps with tiles that failed or models that were left out: ' + ', '.join(failed), file=sys.stderr)
        return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
