#!/bin/sh
# tools/ci/packages.sh - the packages the GitHub workflows install on Ubuntu 24.04 (lane 6.B): the 32-bit compilers of
# the unit tests and the audio tests (gcc / clang -m32), the tools to build SDL 3, and the development files of the video
# and audio systems SDL 3 loads at run time (X11, Wayland, ALSA, PulseAudio, PipeWire, D-Bus, udev).
set -eu
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  gcc-multilib g++-multilib clang cmake ninja-build pkg-config python3 git \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev libgles-dev libdrm-dev libgbm-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev
