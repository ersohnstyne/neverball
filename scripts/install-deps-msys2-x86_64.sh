#!/bin/sh

installed=$(pacman -Q | awk '{print $1}')

for $pkg in make mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_ttf mingw-w64-x86_64-libvorbis mingw-w64-x86_64-libpng mingw-w64-x86_64-libjpeg mingw-w64-x86_64-gettext mingw-w64-x86_64-curl; do
  if echo "$installed" | grep -q "^$pkg$"; then
    echo "$pkg already installed"
  else
    pacman -Syu $pkg
  fi
done