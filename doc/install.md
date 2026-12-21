# Neverball 

## Requirements

| Name      |                                        |
| --------- | -------------------------------------- |
| SDL 2.0   | https://github.com/libsdl-org/SDL      |
| SDL2_ttf  | https://github.com/libsdl-org/SDL_ttf  |
| libvorbis | https://xiph.org/vorbis                |
| libpng    | https://libpng.org/pub/png/libpng.html |
| libjpeg   | https://ijg.org                        |
| libintl   | https://www.gnu.org/software/gettext/  |
| libcurl   | https://curl.se/                       |

You will also need to download OpenDriveAPI for each development platforms. This project code library is available from Gitea:

| Name           |                                                           |
| -------------- | --------------------------------------------------------- |
| Source code    | https://gitea.stynegame.de/StyneGameHamburg/opendriveapi  |

## Compilation

Under Unix and Linux, simply run:

```shell
make
```

An shell file is available on the script folder. When running this command, this package dependencies will be automatically installed and compiles then.

Some optional features are disabled by default, if following packages is missing or not installed.

| Package name  | State         | Uses automatically |
|---------------|---------------|--------------------|
| libintl       | Disabled      | ENABLE_NLS=0       |
| libcurl       | Disabled      | ENABLE_FETCH=0     |

Under Windows, either build from the Visual Studio 2026 solution, or install the MSYS2 environment and run:

```shell
make CRT_SECURE_NO_WARNINGS=1 ALTERNATIVE_BUILDENV=Msys2
```

Compiled source object file will automatically kicked, when building the game from Microsoft Visual Studio 2026.

## Optional features

Optional features can be enabled at compile time by passing one or more additional arguments to make. Most of these features require additional libraries to be installed.

### Microsoft Elite Development Lifecycle for Windows (`make CRT_SECURE_NO_WARNINGS=0`)

Use Microsoft Visual Studio 2026 Compiler Toolchain. This is enabled by default.
Requires Microsoft Visual Studio 2026 Community or better.

```shell
make CRT_SECURE_NO_WARNINGS=0
```

Application | URL
------------|----
Visual Studio 2026 | https://visualstudio.microsoft.com/

### Filesystem V1 (`make FS_VERSION=1`)

Time travel back to the original standard I/O without ZIP archives.
Payments, fetch and libcurl will ignored.

```shell
make FS_VERSION=1
```

### Steam forLinux (`make ENABLE_STEAM=1`)

```shell
make ENABLE_STEAM=1
```

Library | URL
--------|----
Steamworks | https://partner.steamgames.com/

### PhysicsFS (`make ENABLE_FS=physfs`)

Alternate file system backend that replaces standard I/O with PhysicsFS.
Requires FS_VERSION=1, bit it may causes some bugs or crashes.

```shell
make ENABLE_FS=physfs
```

Library | URL
--------|----
PhysicsFS | https://icculus.org/physfs/

### Native language support (`make ENABLE_NLS=0`)

Native language support.  This is  enabled by default. Requires an
additional library on non-GLIBC systems.

Library | URL
--------|----
libintl | http://www.gnu.org/software/gettext/

Library | URL
--------|----
libintl | http://www.gnu.org/software/gettext/

### Paypal for all platforms (`make ENABLE_IAP=paypal`)

Enable payment game. Requires libcurl for Windows or Linux (see below).

```shell
make ENABLE_IAP=paypal
```

Library | URL
--------|----
libcurl | https://curl.se/libcurl/
Paypal Developer | https://developer.paypal.com/

### Package downloads (`make ENABLE_FETCH=curl`)

Use `libcurl` for downloading addons. This is enabled by default. Set
this to any other value (e.g., ENABLE_FETCH=0) to disable downloads.

### `make ENABLE_HMD=openhmd`

Library | URL
--------|----
libcurl | https://curl.se/libcurl/

### Head-mounted display (HMD) (`make ENABLE_HMD=openhmd`)

Head-mounted display support (including the Oculus Rift).

Oculus Rift support.

Library | URL
--------|----
OpenHMD | https://openhmd.net/

### Oculus Rift (HMD) (`make ENABLE_HMD=libovr`)

### `make ENABLE_RADIANT_CONSOLE=1`

Map compiler output to Radiant console.

Library | URL
--------|----
Oculus SDK | https://developer.oculusvr.com/

### Radiant console output (`make ENABLE_RADIANT_CONSOLE=1`)

Map compiler output to Radiant console:

```shell
make ENABLE_RADIANT_CONSOLE=1
```

Library | URL
--------|----
SDL2_net | https://www.libsdl.org/projects/SDL_net/

## Installation

By default, an uninstalled build may be executed in place. A system-wide installation on Linux would probably copy the game to `/opt/pennyball`.

To be able to use the NetRadiant level editor, the game data and binaries must be installed in the same location. Distributions that wish to package Pennyball, and their shared data separately should take care to use symlinks and launcher scripts to support this.
## Distribution

The `dist` folder contains some miscellaneous files:

- `.desktop` files
- high resolution icons in PNG, SVG and ICO formats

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
