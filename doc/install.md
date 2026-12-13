<<<<<<< HEAD
# Neverball 
=======
# Neverball
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

## Requirements

| Name      |                                        |
| --------- | -------------------------------------- |
| SDL 2.0   | https://github.com/libsdl-org/SDL      |
| SDL2_ttf  | https://github.com/libsdl-org/SDL_ttf  |
| libvorbis | https://xiph.org/vorbis                |
| libpng    | https://libpng.org/pub/png/libpng.html |
| libjpeg   | https://ijg.org                        |
<<<<<<< HEAD
| libintl   | https://www.gnu.org/software/gettext/  |
| libcurl   | https://curl.se/                       |

You will also need to download OpenDriveAPI for each development platforms. This project code library is available from Gitea:

| Name           |                                                           |
| -------------- | --------------------------------------------------------- |
| Source code    | https://gitea.stynegame.de/StyneGameHamburg/opendriveapi  |

By default during compilation, it is placed in the file, when running the script under Unix or Linux:

```shell
install-devel-linux.sh
```

Under Msys2 for Windows, it is placed in the file:

| Name      |                                          |
| --------- | ---------------------------------------- |
| Msys2     | `install-deps-msys2-<architecture>.sh`   |

Any kind of different platforms like WINE for Fedora does not supported.
=======
| libcurl   | optional, see below                    |
| libintl   | optional, see below                    |
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

### Ubuntu / Debian

```shell
<<<<<<< HEAD
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev libcurl4-openssl-dev libjpeg-dev libpng-dev libvorbis-dev
=======
sudo apt install build-essential gettext libsdl2-dev libsdl2-ttf-dev libcurl4-openssl-dev libjpeg-dev libpng-dev libvorbis-dev
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
```

### Fedora

```shell
<<<<<<< HEAD
sudo dnf install @development-tools SDL2-devel SDL2_ttf-devel libcurl-devel libjpeg-turbo-devel libpng-devel libvorbis-devel
=======
sudo dnf install @development-tools gettext-devel SDL2-devel SDL2_ttf-devel libcurl-devel libjpeg-turbo-devel libpng-devel libvorbis-devel
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
```

## Compilation

<<<<<<< HEAD
Compiled source object file will automatically kicked, when building the game from Microsoft Visual Studio 2026.

Some features are disabled by default, if following packages is missing or not installed.

| Package name  | State         | Uses automatically |
|---------------|---------------|--------------------|
| libintl       | Disabled      | ENABLE_NLS=0       |
| libcurl       | Disabled      | ENABLE_FETCH=0     |

=======
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
Under Unix and Linux, simply run:

```shell
make
```

<<<<<<< HEAD
### Windows (Visual Studio 2026 / MSYS2)

Under Windows, either build from the Visual Studio 2026 solution, or install the MSYS2 environment and run:

```shell
make CRT_SECURE_NO_WARNINGS=1 ALTERNATIVE_BUILDENV=Msys2
=======
### Windows (MSYS2)

Under Windows, install the MSYS2 environment and run:

```shell
make
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
```

### Cross-compilation for Windows (Fedora example)

<<<<<<< HEAD
Cross-compilation for Windows is also supported. On Fedora Linux, run:
=======
Cross-compilation for Windows is supported. On Fedora Linux:
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

```shell
make sols clean-src
mingw32-make -o sols PLATFORM=mingw
```

## Optional features

<<<<<<< HEAD
Optional features can be enabled at compile time by passing one or more additional arguments to make. Most of these features require additional libraries to be installed.

### Microsoft Elite Development Lifecycle for Windows

```shell
make CRT_SECURE_NO_WARNINGS=0
```

- Enabled by default.
- Requires Visual Studio 2026 Community or later.

### Filesystem V1

Time travel back to the original standard I/O without ZIP archives:

```shell
make FS_VERSION=1
```

- Payments, fetch and libcurl will ignored.

### Steam for Windows 11 and Linux

```shell
make ENABLE_STEAM=1
```

Dependency: Steamworks: https://partner.steamgames.com/

### PhysicsFS

Alternate file system backend that replaces standard I/O with PhysicsFS:

```shell
make ENABLE_FS=physfs
```

- Requires FS_VERSION=1.
- May causes some bugs or crashes.

Dependency: PhysicsFS: https://icculus.org/physfs/
=======
Optional features can be enabled at compile time by passing one or more additional arguments to `make`. Most of these features require additional libraries to be installed.
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

### Native language support

Disable NLS:

```shell
make ENABLE_NLS=0
```

- Enabled by default.
- Requires an additional library on non-GLIBC systems.
- Dependency: libintl (GNU gettext): https://www.gnu.org/software/gettext/

<<<<<<< HEAD
### Editions for Windows and Linux

Recipes for Disaster Edition:

```shell
make ENABLE_RFD=1
```

- Must have provided filename: rfdconf.txt
- Requires an administrator permissions to modify recipes

### Paypal for all platforms

Enable payment game:

```shell
make ENABLE_IAP=paypal
```

- Requires libcurl for Windows or Linux (see below).
- Dependency: Paypal Developer: https://developer.paypal.com/, libcurl: https://curl.se/libcurl/

=======
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
### Package downloads

Use libcurl for package downloads (enabled by default). Set this to any other value (e.g. `ENABLE_FETCH=0`) to disable downloads:

```shell
make ENABLE_FETCH=curl
```

- Dependency: libcurl: https://curl.se/libcurl

<<<<<<< HEAD
Use Google Drive with libcurl for package downloads on same time:

```shell
make ENABLE_FETCH=curl_gdrive
```

- Requires libcurl for Windows or Linux.
- Set this to Google Drive only, if you don't have custom website URL (e.g., ENABLE_FETCH=curl_gdrive_only).

=======
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
### Tilt input devices

Nintendo Wii Remote support on Linux:

```shell
make ENABLE_TILT=wii
```

<<<<<<< HEAD
Depencency: BlueZ: https://www.bluez.org/, libwiimote https://libwiimote.sourceforge.net/
=======
- Dependencies: BlueZ (https://www.bluez.org), libwiimote (https://libwiimote.sourceforge.net)
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

Hillcrest Labs Loop support:

```shell
make ENABLE_TILT=loop
```

<<<<<<< HEAD
Dependency: libusb-1.0: https://libusb.org/wiki/Libusb1.0, libfreespace: https://libfreespace.hillcrestlabs.com/

### Head-mounted display (HMD)

Head-mounted display support (including the Oculus Rift).
=======
- Dependencies: libusb-1.0 (http://libusb.org/wiki/Libusb1.0), libfreespace (https://github.com/hcrest/libfreespace)

Leap Motion support on Linux:

```shell
make ENABLE_TILT=leapmotion
```

- Dependency: Leap Motion V2 SDK: https://developer.leapmotion.com

### Head-mounted display (HMD)

OpenHMD support (including the Oculus Rift):
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

```shell
make ENABLE_HMD=openhmd
```

<<<<<<< HEAD
Dependency: OpenHMD: https://openhmd.net/
=======
- Dependency: OpenHMD: http://openhmd.net
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

Oculus Rift support:

```shell
make ENABLE_HMD=libovr
```

<<<<<<< HEAD
Dependency: Oculus SDK: https://developer.oculusvr.com/
=======
- Dependency: Oculus SDK: https://developer.oculusvr.com
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

### Radiant console output

Map compiler output to Radiant console:

```shell
make ENABLE_RADIANT_CONSOLE=1
```

<<<<<<< HEAD
Dependency: SDL2_net: https://www.libsdl.org/projects/SDL_net/

## Installation

By default, an uninstalled build may be executed in place. A system-wide installation on Linux would probably copy the game to `/opt/pennyball`.

To be able to use the NetRadiant level editor, the game data and binaries must be installed in the same location. Distributions that wish to package Pennyball, and their shared data separately should take care to use symlinks and launcher scripts to support this.
=======
- Dependency: SDL2_net: https://github.com/libsdl-org/SDL_net

## Installation

By default, an uninstalled build may be executed in place. A system-wide installation on Linux would probably copy the game to `/opt/neverball`.

To be able to use the NetRadiant level editor, the game data and binaries must be installed in the same location. Distributions that wish to package Neverball, Neverputt, and their shared data separately should take care to use symlinks and launcher scripts to support this.
>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095

## Distribution

The `dist` subdirectory contains some miscellaneous files:

- `.desktop` files
- high resolution icons in PNG, SVG and ICO formats

<<<<<<< HEAD
## Editions

If you've recently logged in into [Pennyball + Neverball Game Core Launcher](https://pennyball.stynegame.de), run this command:

```shell
make EDITION=home
```

Visit Discord Server [**Pennyball + Neverball**](https://discord.gg/qnJR263Hm2) and verify, to upgrade the game edition. Once upgraded, you can use by following the valid editions:

| Name              | Command line options             |
| ----------------- | -------------------------------- |
| Professional      | `make EDITION=pro`               |
| Enterprise        | `make EDITION=enterprise`        |
| Education         | `make EDITION=education`         |
| Server Essentials | `make EDITION=server_essentials` |
| Server Standard   | `make EDITION=server_standard`   |
| Server Datacenter | `make EDITION=server_datacenter` |

🌐 *Web: https://neverball.org/*
=======
Web: https://neverball.org

>>>>>>> 64bab7fc5483d75428d986df1c3db30cd4e72095
