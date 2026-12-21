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

<<<<<<< HEAD
You will also need to download OpenDriveAPI for each development platforms. This project code library is available from Gitea:

| Name           |                                                           |
| -------------- | --------------------------------------------------------- |
| Source code    | https://gitea.stynegame.de/StyneGameHamburg/opendriveapi  |

=======
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe
## Compilation

Under Unix and Linux, simply run:

```shell
make
```

<<<<<<< HEAD
An shell file is available on the script folder. When running this command, this package dependencies will be automatically installed and compiles then.

Some optional features are disabled by default, if following packages is missing or not installed.

| Package name  | State         | Uses automatically |
|---------------|---------------|--------------------|
| libintl       | Disabled      | ENABLE_NLS=0       |
| libcurl       | Disabled      | ENABLE_FETCH=0     |

Under Windows, either build from the Visual Studio 2026 solution, or install the MSYS2 environment and run:
=======
Under Windows, install the MSYS2 environment and run:
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

```shell
make CRT_SECURE_NO_WARNINGS=1 ALTERNATIVE_BUILDENV=Msys2
```

<<<<<<< HEAD
Compiled source object file will automatically kicked, when building the game from Microsoft Visual Studio 2026.
=======
When things don't work, read the compiler output starting from the top - this will tell you if you're missing a library or a tool.
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

## Optional features

Optional features can be enabled at compile time by passing one or more additional arguments to make. Most of these features require additional libraries to be installed.

<<<<<<< HEAD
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

=======
### `make ENABLE_NLS=0`

>>>>>>> 28193493a21e588e147867c2869f2408331efdfe
Native language support.  This is  enabled by default. Requires an
additional library on non-GLIBC systems.

Library | URL
--------|----
libintl | http://www.gnu.org/software/gettext/

<<<<<<< HEAD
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
=======
### `make ENABLE_FETCH=curl`

Use `libcurl` for downloading addons. This is enabled by default. Set
this to any other value (e.g., ENABLE_FETCH=0) to disable downloads.

Library | URL
--------|----
libcurl | https://curl.se/libcurl/
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

### `make ENABLE_HMD=openhmd`

<<<<<<< HEAD
Library | URL
--------|----
libcurl | https://curl.se/libcurl/

### Head-mounted display (HMD) (`make ENABLE_HMD=openhmd`)

Head-mounted display support (including the Oculus Rift).
=======
Head-mounted display support (including the Oculus Rift).

Library | URL
--------|----
OpenHMD | http://openhmd.net/

### `make ENABLE_HMD=libovr`
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

Oculus Rift support.

Library | URL
--------|----
<<<<<<< HEAD
OpenHMD | https://openhmd.net/

### Oculus Rift (HMD) (`make ENABLE_HMD=libovr`)
=======
Oculus SDK | https://developer.oculusvr.com/
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

### `make ENABLE_RADIANT_CONSOLE=1`

Map compiler output to Radiant console.

Library | URL
--------|----
<<<<<<< HEAD
Oculus SDK | https://developer.oculusvr.com/

### Radiant console output (`make ENABLE_RADIANT_CONSOLE=1`)

Map compiler output to Radiant console:

```shell
make ENABLE_RADIANT_CONSOLE=1
```

Library | URL
--------|----
SDL2_net | https://www.libsdl.org/projects/SDL_net/
=======
SDL2_net | http://www.libsdl.org/projects/SDL_net/

>>>>>>> 28193493a21e588e147867c2869f2408331efdfe

## Installation

By default, an uninstalled build may be executed in place. A system-wide installation on Linux would probably copy the game to `/opt/pennyball`.

<<<<<<< HEAD
To be able to use the NetRadiant level editor, the game data and binaries must be installed in the same location. Distributions that wish to package Pennyball, and their shared data separately should take care to use symlinks and launcher scripts to support this.

=======
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe
## Distribution

The `dist` folder contains some miscellaneous files:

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
>>>>>>> 28193493a21e588e147867c2869f2408331efdfe
