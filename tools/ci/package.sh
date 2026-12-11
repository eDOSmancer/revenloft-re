#!/bin/sh
# tools/ci/package.sh NAME EXE SDLPREFIX OUTDIR - the release archive of the drop-in program (lane 6.B; the GitHub workflow
# release.yml): OUTDIR/NAME.tar.gz with NAME/ holding
#   ravenloft            the program (debug information taken off; it finds libSDL3.so.0 beside itself first: rpath $ORIGIN)
#   libSDL3.so.0         SDL 3 as the workflow built it (zlib licence: LICENSE-SDL3.txt); delete it to use the system's
#   README.txt           how to install and start it (docs/RUNNING.md's "Drop-in" part; the switches the build has on)
#   FIX.TXT              (a build with switches: FIX=release) the switches it was built with, as the build wrote it
#   LICENSE.txt          the project's licence; LICENSE-ymfm.txt the OPL emulator's (BSD 3-Clause), LICENSE-SDL3.txt
# Nothing of the game is in it: the player copies the program into their own installed game.
set -eu
name=$1; exe=$2; sdl=$3; out=$4
root=$(cd "$(dirname "$0")/../.." && pwd)
stage="$out/$name"
mkdir -p "$stage"
cp "$exe" "$stage/ravenloft"
strip --strip-debug "$stage/ravenloft"
cp -L "$sdl/lib/libSDL3.so.0" "$stage/libSDL3.so.0"
cp "$sdl/LICENSE-SDL3.txt" "$stage/LICENSE-SDL3.txt"
cp "$root/LICENSE" "$stage/LICENSE.txt"
cp "$root/src/thirdparty/ymfm/LICENSE" "$stage/LICENSE-ymfm.txt"
fix="$(dirname "$exe")/FIX.TXT"
if [ -f "$fix" ]; then
    cp "$fix" "$stage/FIX.TXT"
    python3 "$root/tools/ci/readme.py" "$root/docs/RUNNING.md" "$fix" > "$stage/README.txt"
else
    python3 "$root/tools/ci/readme.py" "$root/docs/RUNNING.md" > "$stage/README.txt"
fi
tar -C "$out" -czf "$out/$name.tar.gz" "$name"
( cd "$out" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256" )
echo "package: $out/$name.tar.gz"
