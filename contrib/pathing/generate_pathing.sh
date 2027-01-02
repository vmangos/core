#!/usr/bin/env bash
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

# Does the same as generate_pathing.py, for systems without Python. Whoever changes one has to change the other.
# Keep to what bash 3.2 has: it is the one of macOS.

set -e
export LC_ALL=C

usage()
{
    cat <<'END'
Makes the server's pathing directory from a 1.12 client.

    generate_pathing.sh [--client <client>/Data] [--output <DataDir>/pathing] [options]

Without these it reads Data in the current directory and writes to pathing there, like the other extractors.

Runs PathingPrepare, then PathingBuilder for the maps and the WMOs of game objects,
and gives the results the names that mangosd looks for:

    <map id>_<x>_<y>.pm4   a tile, with the numbers of its ADT
    go<display id>.pd4     a game object's model, for units on transports

Both programs are built with the other extractors (-DBUILD_EXTRACTORS=ON).

    --client <directory>   the client's Data directory, default: Data in the current one, or that itself
    --output <directory>   <DataDir>/pathing, default: pathing in the current directory
    --builder <file>       PathingBuilder, default: beside this script
    --prepare <file>       PathingPrepare, default: beside this script
    --work <directory>     keep the unpacked client and the raw files here (5 GB)
    --threads <number>     default: all that the computer has
    --maps <id>...         only the maps with these ids
END
}

fail()
{
    echo "generate_pathing.sh: $1" >&2
    exit "${2:-1}"
}

absolute()
{
    case $1 in
        /*) printf '%s\n' "$1" ;;
        *) printf '%s\n' "$PWD/$1" ;;
    esac
}

# Whether a model's file has floors: a RUSM chunk that is not empty
has_floors()
{
    [ "$(od -An -v -tu1 "$1" 2>/dev/null | awk '
        {
            for (i = 1; i <= NF; ++i)
            {
                if (skip > 0) { --skip; continue }
                head[++count] = $i
                if (count < 8) continue
                count = 0
                skip = head[5] + 256 * (head[6] + 256 * (head[7] + 256 * head[8]))
                if (head[1] == 82 && head[2] == 85 && head[3] == 83 && head[4] == 77) { print (skip > 0); exit }
            }
        }')" = 1 ]
}

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
client= output=pathing work= threads= maps=
builder=$here/PathingBuilder
prepare=$here/PathingPrepare

while [ $# -gt 0 ]; do
    case $1 in
        -h|--help) usage; exit 0 ;;
        --*=*) option=${1%%=*} value=${1#*=}; shift; set -- "$option" "$value" "$@"; continue ;;
        --maps)
            shift
            while [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; do
                case $1 in ''|*[!0-9]*) fail "--maps needs numbers, not '$1'" 2 ;; esac
                maps="$maps $((10#$1))"
                shift
            done
            continue ;;
        --client|--output|--builder|--prepare|--work|--threads)
            [ -n "$2" ] || fail "$1 needs a value" 2
            case $1 in
                --client) client=$2 ;;
                --output) output=$2 ;;
                --builder) builder=$(absolute "$2") ;;
                --prepare) prepare=$(absolute "$2") ;;
                --work) work=$2 ;;
                --threads) threads=$2 ;;
            esac
            shift 2 ;;
        *) fail "unknown option '$1', see --help" 2 ;;
    esac
done

if [ -z "$client" ]; then
    if [ -d Data ]; then client=Data; else client=.; fi
fi
if [ -n "$threads" ]; then
    case $threads in *[!0-9]*|????*) fail '--threads has to be 1 to 256' 2 ;; esac
    threads=$((10#$threads))
    [ "$threads" -ge 1 ] && [ "$threads" -le 256 ] || fail '--threads has to be 1 to 256' 2
fi

temporary=$(mktemp -d "${TMPDIR:-/tmp}/pathing.XXXXXX")
trap 'rm -rf "$temporary"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

work=$(absolute "${work:-$temporary}")
output=$(absolute "$output")
unpacked=$work/client
project=$work/project
mkdir -p "$project"

if [ ! -e "$unpacked/prepared" ]; then
    "$prepare" "$client" "$unpacked" || fail "PathingPrepare ended with $?"
    touch "$unpacked/prepared"
fi
mkdir -p "$output"

# Lines of: map id, name. On Windows the tables have its line ends.
tab=$(printf '\t')
names=() ids=()
while IFS=$tab read -r number name; do
    lower=$(printf '%s' "$name" | tr '[:upper:]' '[:lower:]')
    case " $maps " in '  '|*" $number "*) ;; *) continue ;; esac
    [ -e "$unpacked/world/maps/$lower/$lower.wdt" ] || continue
    names+=("$name")
    ids+=("$number")
    printf '%s\t%s\n' "$number" "$name"
done < <(tr -d '\r' < "$unpacked/maps.txt" | sort -n) > "$temporary/maps"

[ ${#names[@]} -gt 0 ] || fail "found none of the maps in $unpacked"

# Lines of: display id, name of the model
while IFS=$tab read -r display name; do
    case $name in
        *.[wW][mM][oO]) ;;
        *)
            name=$(printf 'gameobjects\\go%04d.wmo' "$display")
            [ -e "$unpacked/gameobjects/${name#*\\}" ] || continue ;;
    esac
    printf '%s\t%s\n' "$display" "$name"
done < <(tr -d '\r' < "$unpacked/gameobjects.txt") > "$temporary/models"
cut -f 2 "$temporary/models" | awk '!seen[$0]++' > "$work/models.txt"

# Gives each tile to the server's directory as soon as PathingBuilder says that it is there, and shows its output
copy_tiles()
{
    local wrote='^Wrote (.+)\\((.+)_([0-9]+)_([0-9]+)\.pm4) \(([0-9]+/[0-9]+)\)$' line file map x y count i at name folders=()
    shopt -s nocasematch
    while IFS= read -r line; do
        line=${line%$'\r'}
        if [[ $line =~ $wrote ]]; then
            file=${BASH_REMATCH[2]} map=${BASH_REMATCH[3]} x=${BASH_REMATCH[4]} y=${BASH_REMATCH[5]} count=${BASH_REMATCH[6]}
            at=
            for i in "${!names[@]}"; do
                [[ ${names[i]} == "$map" ]] && at=$i        # the last one: some maps share a directory
            done
            if [ -n "$at" ]; then
                # The case of the directories is that of whichever file came first.
                [ -n "${folders[at]}" ] || folders[at]=$(find "$project" -type d -ipath "*/world/maps/$map" | head -n 1)
                printf -v name '%03d_%02d_%02d.pm4' "$((10#${ids[at]}))" "$((10#$x))" "$((10#$y))"
                if cp "${folders[at]}/$file" "$output/$name"; then
                    printf '%s\n' "$name" >> "$temporary/copied"
                    line="Wrote $name ($map, $count)"
                fi
            fi
        fi
        printf '%s\n' "$line"
    done
}

# All in one run, where one map has work for the threads that another one cannot use.
# The steepest floor is the limit that suits this client, inside buildings. Later clients have 53.
arguments=("${names[@]}" --buildings "$work/models.txt" --to "$project" --from "$unpacked" --steepest 50)
[ -z "$threads" ] || arguments+=(--threads "$threads")
: > "$temporary/copied"
set +e
"$builder" "${arguments[@]}" 2>&1 | tee "$temporary/log" | copy_tiles
code=${PIPESTATUS[0]}
set -e
[ "$code" -le 1 ] || fail "PathingBuilder ended with $code"

# Lines of: path of a finished file, its name for the server. In place of the path, + for a tile that is already there and
# - for a building without a file
cd "$project"
find . -name '*.p[md]4' | sed 's/^\.\///' > "$temporary/written"
awk -F '\t' '
    FILENAME == ARGV[1] { ids[tolower($2)] = $1; next }
    FILENAME == ARGV[2] { copied[$0] = 1; next }
    FILENAME == ARGV[3] {
        path = tolower($0)
        written[path] = $0
        name = path
        sub(/.*\//, "", name)
        if (name !~ /^.+_[0-9]+_[0-9]+\.pm4$/) next
        sub(/\.pm4$/, "", name)
        count = split(name, parts, "_")
        map = substr(name, 1, length(name) - length(parts[count - 1]) - length(parts[count]) - 2)
        if (!(map in ids)) next
        name = sprintf("%03d_%02d_%02d.pm4", ids[map], parts[count - 1], parts[count])
        printf "%s\t%s\n", name in copied ? "+" : $0, name
        next
    }
    {
        key = tolower($2)
        gsub(/\\/, "/", key)
        sub(/\.wmo$/, ".pd4", key)
        if (key in written) printf "%s\tgo%04d.pd4\n", written[key], $1
        else printf "-\t%s\n", $2
    }' "$temporary/maps" "$temporary/copied" "$temporary/written" "$temporary/models" > "$temporary/results"

echo "Copying the rest to $output"
tiles=0 objects=0
while IFS=$tab read -r path name; do
    case $path in
        -) echo "$name: no floors" >&2 ;;
        +) tiles=$((tiles + 1)) ;;
        *.[pP][mM]4) cp "$path" "$output/$name"; tiles=$((tiles + 1)) ;;
        *) if has_floors "$path"; then cp "$path" "$output/$name"; objects=$((objects + 1)); fi ;;
    esac
done < "$temporary/results"
echo "$tiles tiles and $objects game objects in $output"

# A model that is left out leaves a hole in the map, but fails no tile.
failed=$(awk -F '\t' '
    FILENAME == ARGV[1] {
        if (match($0, /: finished after .* files, 0 failures;/)) complete[tolower(substr($0, 1, RSTART - 1))] = 1
        if (match($0, /: went without [0-9]+ models/)) without[tolower(substr($0, 1, RSTART - 1))] = 1
        next
    }
    !(tolower($2) in complete) || tolower($2) in without { list = list (list == "" ? "" : ", ") $2 }
    END { print list }' "$temporary/log" "$temporary/maps")
[ -z "$failed" ] || fail "Maps with tiles that failed or models that were left out: $failed"
