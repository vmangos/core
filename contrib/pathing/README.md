# Pathing files

mangosd finds its ways with the client's own kind of path data: a `PM4` file for each map tile and a `PD4` file for each
game object with floors to walk between. This directory makes them from a 1.12 client. They replace the `mmaps`, which are
no longer read.

| File in `<DataDir>/pathing`  | What it is                                              |
|------------------------------|---------------------------------------------------------|
| `<map>_<x>_<y>.pm4`          | one tile, numbered as its ADT: `000_32_48.pm4`          |
| `go<display id>.pd4`         | the floors of a transport: `go3015.pd4`                 |

The heights of the ground are not in them. The server takes those from `maps`, and tells water, lava and slime apart with
`maps` and `vmaps`, so all three have to come from the same
client. Otherwise floors and ground do not meet where the terrain differs.

## What is needed

* `PathingPrepare` and `PathingBuilder`, built with the extractors (`-DBUILD_EXTRACTORS=ON`). The first unpacks the client's
  archives and converts its models to the format that the second reads. Nothing has to be downloaded, and no wine is needed.
* Python 3.4 or later for `generate_pathing.py`, or bash for `generate_pathing.sh`. Both do the same, with the same options.
* 5 GB for temporary files, 1 GB for the result.

## Use

    generate_pathing.py --client <client>/Data --output <DataDir>/pathing
    generate_pathing.sh --client <client>/Data --output <DataDir>/pathing

Without `--client` it reads `Data` in the current directory, or the current directory itself if that has none. Without
`--output` it writes to `pathing` in the current directory.

All maps together take less than a minute on a fast computer, plus the unpacking. `--maps 0 1` makes only those, `--work <directory>` keeps the unpacked client for the next
run, `--threads` limits the threads (all are used otherwise), `--help` lists the rest. Maps with a failed tile or a model that was left out are named at the end.

The archives read are those of the original client. Archives that a custom client adds (`patch-3`, `patch-b`...) are not.

PathingBuilder runs with `--steepest 50`: inside buildings this client walks on slopes of up to 50 degrees, later ones on
53. Do not reuse a `--work` directory that was made with the other value.

## The library

`builder` is a C++14 library, `pathing`, and the program `PathingBuilder` on top of it. It builds within this project or
alone (`cmake -S builder -B build`), and needs only a compiler and `src/shared/nonstd` of this project. `Pathing.h` is all
that another program needs:

    Pathing::Settings settings;
    settings.clientDirectories = { "client" };     // from PathingPrepare
    settings.outputDirectory = "out";
    bool ok = Pathing::BuildMap("Azeroth", settings);

It is under the GPL, version 2 or later.

## Differences to the mmaps

* There are no off-mesh connections, and `.mmap connect` is gone.
* `.mmap path`, `loc`, `loadedtiles`, `stats`, `load` and `unload` work as before.
* The files are what the original tool would make, no more: a floor is cut only by another floor over it. A thin wall, a
  fence or a hollow prop does not cut it, and the server walks through these where the files do.
* The original tool makes a `PD4` of a WMO only. For a game object that is an M2, as most lifts are, PathingBuilder gets its
  collision as a WMO and applies the same rules. By these a platform that no other floor leads to has no `PD4`: units on
  it move in straight lines.

## Windows XP

The two programs use no Windows function that XP lacks, and `generate_pathing.py` runs with Python 3.4, the last one for XP. The
compiler's own runtime has to support XP as well: with Visual Studio that is the toolset `v141_xp`, with MinGW one that
links `msvcrt.dll` and whose thread library supports XP. Some versions of winpthreads call `GetTickCount64`, which XP lacks:
if `objdump -p PathingBuilder.exe` lists it, the program does not start there. The processor needs SSE2. A 32 bit PathingBuilder makes one map at a time, to get by with its memory;
if that is not enough, lower `--threads`.
