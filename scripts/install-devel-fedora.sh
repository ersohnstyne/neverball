#!/usr/bin/env bash

set -Eeuo pipefail

# Packages required by your project
REQUIRED_PACKAGES=(
    gcc
    gcc-c++
    binutils-devel
    filesystem
    sdl2-compat-devel
    SDL2_ttf-devel
    libpng-devel
    libjpeg-turbo-devel
    libvorbis-devel
    curl
    gettext-devel
)

# Ensure the script is running on Fedora
if [[ ! -r /etc/os-release ]]; then
    echo "Cannot identify the operating system." >&2
    exit 1
fi

source /etc/os-release

if [[ "${ID:-}" != "fedora" ]]; then
    echo "This script is intended for Fedora." >&2
    exit 1
fi

# Check for root or sudo
if [[ "${EUID}" -eq 0 ]]; then
    SUDO=""
elif command -v sudo >/dev/null 2>&1; then
    SUDO="sudo"
else
    echo "This script requires root privileges or sudo." >&2
    exit 1
fi

missing_packages=()

for package in "${REQUIRED_PACKAGES[@]}"; do
    if rpm -q "$package" >/dev/null 2>&1; then
        echo "[installed] $package"
    else
        echo "[missing]   $package"
        missing_packages+=("$package")
    fi
done

if [[ "${#missing_packages[@]}" -eq 0 ]]; then
    echo "All required packages are already installed."
    exit 0
fi

echo
echo "Installing missing packages:"
printf '  %s\n' "${missing_packages[@]}"

"$SUDO" dnf install -y "${missing_packages[@]}"

echo
echo "Package installation completed successfully."