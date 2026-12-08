#!/bin/sh
# tools/ci/sdl3.sh VERSION PREFIX - SDL 3 built from its release tag into PREFIX (lane 6.B; the GitHub workflows, whose
# Ubuntu has no SDL 3 package).  The video and audio back ends SDL finds headers for are built in and loaded at run time
# (X11, Wayland, ALSA, PulseAudio, PipeWire: the workflow installs their development packages first).
set -eu
ver=$1; prefix=$2
work=${TMPDIR:-/tmp}/sdl3-src
test -d "$work" || git clone --depth 1 --branch "release-$ver" https://github.com/libsdl-org/SDL.git "$work"
cmake -S "$work" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" \
      -DCMAKE_INSTALL_LIBDIR=lib -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_INSTALL_DOCS=OFF
cmake --build "$work/build"
cmake --install "$work/build"
cp "$work/LICENSE.txt" "$prefix/LICENSE-SDL3.txt"
