#!/bin/sh

installed=$(pacman -Q | awk '{print $1}')

for $pkg in make mingw-w64-i686-gcc mingw-w64-i686-SDL2 mingw-w64-i686-SDL2_ttf mingw-w64-i686-libvorbis mingw-w64-i686-libpng mingw-w64-i686-libjpeg mingw-w64-i686-gettext mingw-w64-i686-curl; do
  if echo "$installed" | grep -q "^$pkg$"; then
    echo "$pkg already installed"
  else
    pacman -Syu $pkg
  fi
done