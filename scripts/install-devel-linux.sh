#!/bin/bash

for $package in build-essential libsdl2-dev libsdl2-ttf-dev libvorbis-dev libpng-dev libjpeg-dev gettext libcurl4-openssl-dev; do
  if dpkg-query -W -f='${Status}' "$package" 2>/dev/null |
     grep -q '^install ok installed$'; then
    echo "$package already installed"
  else
    if [[ "$EUID" -ne 0 ]]
      apt-get update;
      apt-get install -y $package;
    else
      echo "$package not installed! Please run as root to install dependencies: $package"
      exit 1
    fi
  fi
done
