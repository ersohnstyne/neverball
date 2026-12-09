/*
 * Copyright (C) 2026 Microsoft / Neverball authors / Jānis Rūcis
 *
 * NEVERBALL is  free software; you can redistribute  it and/or modify
 * it under the  terms of the GNU General  Public License as published
 * by the Free  Software Foundation; either version 2  of the License,
 * or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT  ANY  WARRANTY;  without   even  the  implied  warranty  of
 * MERCHANTABILITY or  FITNESS FOR A PARTICULAR PURPOSE.   See the GNU
 * General Public License for more details.
 */

/*
 * HACK: Remembering the code file differences:
 * Developers  who  programming  C++  can see more bedrock declaration
 * than C.  Developers  who  programming  C  can  see  few  procedural
 * declaration than  C++.  Keep  in  mind  when making  sure that your
 * extern code must associated. The valid file types are *.c and *.cpp,
 * so it's always best when making cross C++ compiler to keep both.
 * - Ersohn Styne
 */

/*---------------------------------------------------------------------------*/

#define DISABLE_PANORAMA

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_oldnames.h>
#define SDL_GET_KEYSYM(_e)          _e->key.key
#define SDL_GET_GAMEPAD_GAXIS(_e)   _e.gaxis
#define SDL_GET_GAMEPAD_GBUTTON(_e) _e.gbutton
#define SDL_GET_GAMEPAD_GDEVICE(_e) _e.gdevice
#elif _WIN32 && __MINGW32__
#include <SDL2/SDL.h>
#include <SDL2/SDL_stdinc.h>
#define SDL_GET_KEYSYM(_e)          _e->key.keysym.sym
#define SDL_GET_GAMEPAD_GAXIS(_e)   _e.caxis
#define SDL_GET_GAMEPAD_GBUTTON(_e) _e.cbutton
#define SDL_GET_GAMEPAD_GDEVICE(_e) _e.cdevice
#elif _WIN32 && _MSC_VER
#include <SDL.h>
#include <SDL_stdinc.h>
#define SDL_GET_KEYSYM(_e)          _e->key.keysym.sym
#define SDL_GET_GAMEPAD_GAXIS(_e)   _e.caxis
#define SDL_GET_GAMEPAD_GBUTTON(_e) _e.cbutton
#define SDL_GET_GAMEPAD_GDEVICE(_e) _e.cdevice
#elif _WIN32
#error Security compilation error: No target include file in path for Windows specified!
#else
#include <SDL.h>
#include <SDL_stdinc.h>
#define SDL_GET_KEYSYM(_e)          _e->key.keysym.sym
#define SDL_GET_GAMEPAD_GAXIS(_e)   _e.caxis
#define SDL_GET_GAMEPAD_GBUTTON(_e) _e.cbutton
#define SDL_GET_GAMEPAD_GDEVICE(_e) _e.cdevice
#endif

#if NB_STEAM_API==1
#if _MSC_VER || __GNUC__
#include <steam/steam_api.h>

#ifdef __EMSCRIPTEN__
#error Security compilation error: Cannot compile website in Steam games!
#endif

#ifdef FS_VERSION_1
#error Security compilation error: Steam OS implemented, but NO DLCs detected!
#endif

#elif _WIN32 && (!_MSC_VER || defined(__MINGW__))
#error Security compilation error: MinGW not supported! Use Visual Studio for Windows instead!
#elif _WIN64 && _MSC_VER < 1952
#error Security compilation error: Visual Studio 2026 requires MSVC 14.52.x and later version!
#elif _WIN32 && !_WIN64
#error Security compilation error: Game source code compilation requires x64 and not Win32!
#endif
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include <stdio.h>
#include <string.h>

#if defined(__GAMECUBE__) && defined(__WII__)
#include <gccore.h>
#include <ogcsys.h>
#include <ogc/conf.h>
#include <wiiuse/wpad.h>
#endif

#if __cplusplus
extern "C" {
#endif

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#if ENABLE_DUALDISPLAY==1
#include "game_dualdisplay.h"
#endif
#include "game_common.h"
#include "game_client.h"
#include "game_server.h"
#include "game_proxy.h"

#if NB_HAVE_PB_BOTH==1
#include "networking.h"
#include "account.h"
#include "account_wgcl.h"
#else
#include "st_end_support.h"
#endif

#ifdef MAPC_INCLUDES_CHKP
#include "checkpoints.h" /* New: Checkpoints */
#endif

#include "accessibility.h"

#if __cplusplus
}
#endif

#ifndef VERSION
#include "version.h"
#endif
#if __cplusplus
extern "C" {
#endif

#include "dbg_config.h"

#include "glext.h"
#include "config.h"
#include "video.h"
#if ENABLE_DUALDISPLAY==1
#include "video_dualdisplay.h"
#endif
#include "image.h"
#include "audio.h"
#include "demo.h"
#include "progress.h"
#include "gui.h"
#include "set.h"
#include "tilt.h"
#include "hmd.h"
#include "fs.h"
#include "common.h"
#include "text.h"
#include "mtrl.h"
#include "geom.h"
#include "joy.h"
#include "fetch.h"
#include "moon_taskloader.h"
#include "package.h"
#include "currency.h"
#if ENABLE_RFD==1
#include "rfd.h"
#endif
#include "log.h"
#include "game_client.h"
#include "game_server.h"
#include "game_proxy.h"
#include "strbuf/substr.h"
#include "strbuf/joinstr.h"
#include "lang.h"
#include "hud.h"

#include "activity_services.h"

#if NB_HAVE_PB_BOTH==1
#include "st_setup.h"
#include "st_wgcl.h"
#endif
#include "st_malfunction.h"
#include "st_intro.h"

#include "st_conf.h"
#include "st_title.h"
#include "st_demo.h"
#include "st_level.h"
#include "st_pause.h"
#include "st_common.h"
#include "st_start.h"
#include "st_package.h"
#include "st_game_link.h"
#include "../putt/st_all.h"
#include "../putt/hole.h"
#include "../putt/course.h"
#include "st_name.h"
#include "st_ball.h"
#include "st_play.h"
#include "st_fail.h"

#include "main_share.h"

#if __cplusplus
}
#endif

#ifndef GAME_DEFAULT
#define GAME_DEFAULT 0
#endif

#ifndef GAME_TITLE
#define GAME_TITLE "Neverball"
#endif

#ifndef GAME_ICON
#define GAME_ICON "icon/neverball.png"
#endif

#ifdef main
#undef main
#endif
#define main main_share

/* This fixes some malfunctions instead */
#define SDL_EVENT_ANTI_MALFUNCTIONS(events) do { events.type = 0; } while (0)

const char TITLE[] = GAME_TITLE;
const char ICON[] = GAME_ICON;

/*---------------------------------------------------------------------------*/

#if _MSC_VER
static_assert(GAME_DEFAULT == 0, "Mismatch game product!: GAME_DEFAULT == GAME_BALL");
#endif

static char *opt_data;
static List opt_level_multi = NULL;

static char *opt_replay;
static char *opt_link;
static enum game opt_game = GAME_DEFAULT;

#if ENABLE_DEDICATED_SERVER==1
static char *opt_ipaddr;

#ifndef DISABLE_PANORAMA
static char *opt_panorama;

#define opt_usage \
    "Usage: %s [options ...]\n" \
    "Options:\n" \
    "      --online              launch game with online version\n" \
    "      --ball                launch Neverball\n" \
    "      --putt                launch Neverputt\n" \
    "  -h, --help                show this usage message.\n" \
    "  -p, --panorama            snap background file as panorama (Only, if Unity is supported).\n" \
    "  -v, --version             show version.\n" \
    "  -s, --screensaver         show screensaver.\n" \
    "      --safetysetup         show safety video (not yet implemented).\n" \
    "      --touch               force mobile/tablet touch version instead of keyboard.\n" \
    "  -d, --data <dir>          use 'dir' as game data directory.\n" \
    "  -r, --replay <file>       play the replay 'file'.\n" \
    "  -l, --level <file>        load the level 'file'\n" \
    "      --link <file>         open the named asset\n" \
    "      --ipv4 <address>      use the IPv4 address for dedicated game network.\n" \
    "      --ipv6 <address>      use the IPv6 address for dedicated game network.\n"
#else
#define opt_usage \
    "Usage: %s [options ...]\n" \
    "Options:\n" \
    "      --online              launch game with online version\n" \
    "      --ball                launch Neverball\n" \
    "      --putt                launch Neverputt\n" \
    "  -h, --help                show this usage message.\n" \
    "  -v, --version             show version.\n" \
    "  -s, --screensaver         show screensaver.\n" \
    "      --safetysetup         show safety video (not yet implemented).\n" \
    "      --touch               force mobile/tablet touch version instead of keyboard.\n" \
    "  -d, --data <dir>          use 'dir' as game data directory.\n" \
    "  -r, --replay <file>       play the replay 'file'.\n" \
    "  -l, --level <file>        load the level 'file'\n" \
    "      --link <file>         open the named asset\n" \
    "      --ipv4 <address>      use the IPv4 address for dedicated game network.\n" \
    "      --ipv6 <address>      use the IPv6 address for dedicated game network.\n"
#endif
#else
#ifndef DISABLE_PANORAMA
static char *opt_panorama;

#define opt_usage \
    "Usage: %s [options ...]\n" \
    "Options:\n" \
    "      --online              launch game with online version\n" \
    "      --ball                launch Neverball\n" \
    "      --putt                launch Neverputt\n" \
    "  -h, --help                show this usage message.\n" \
    "  -p, --panorama            snap background file as panorama (Only, if Unity is supported).\n" \
    "  -v, --version             show version.\n" \
    "  -s, --screensaver         show screensaver.\n" \
    "      --safetysetup         show safety video (not yet implemented).\n" \
    "      --touch               force mobile/tablet touch version instead of keyboard.\n" \
    "  -d, --data <dir>          use 'dir' as game data directory.\n" \
    "  -r, --replay <file>       play the replay 'file'.\n" \
    "  -l, --level <file>        load the level 'file'\n" \
    "      --link <file>         open the named asset\n"
#else
#define opt_usage \
    "Usage: %s [options ...]\n" \
    "Options:\n" \
    "      --online              launch game with online version\n" \
    "      --ball                launch Neverball\n" \
    "      --putt                launch Neverputt\n" \
    "  -h, --help                show this usage message.\n" \
    "  -v, --version             show version.\n" \
    "  -s, --screensaver         show screensaver.\n" \
    "      --safetysetup         show safety video (not yet implemented).\n" \
    "      --touch               force mobile/tablet touch version instead of keyboard.\n" \
    "  -d, --data <dir>          use 'dir' as game data directory.\n" \
    "  -r, --replay <file>       play the replay 'file'.\n" \
    "  -l, --level <file>        load the level 'file'\n" \
    "      --link <file>         open the named asset\n"
#endif
#endif

static int opt_screensaver;
static int opt_online;

#define opt_error(option) \
    fprintf(stderr, "Option '%s' requires an argument.\n", option)

#define frame_smooth (1.0f / 25.0f) * 1000.0f

static void opt_init(int argc, char **argv)
{
    /* Scan argument list. */

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help")    == 0)
        {
            printf(opt_usage, argv[0]);
            exit(EXIT_SUCCESS);
        }

#ifndef DISABLE_PANORAMA
        if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--panorama") == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }
            opt_panorama = argv[++i];
        }
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0)
        {
            printf("%s\n", VERSION);
            exit(EXIT_SUCCESS);
        }
#endif

        if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--screensaver") == 0)
        {
            opt_screensaver = 1;
        }

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
        if (strcmp(argv[i], "--touch") == 0)
        {
            opt_touch = 1;
            i++;
        }
#endif

        if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--data")    == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }

            if (!opt_data)
                opt_data = argv[++i];
            else
#if NB_HAVE_PB_BOTH==1
                fs_add_path_with_archives(argv[++i]);
#else
                fs_add_path(argv[++i]);
#endif
        }

        if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--replay")  == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }
            opt_replay = argv[i++];
        }

        if (strcmp(argv[i], "-l") == 0 || strcmp(argv[i], "--level")  == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }
            opt_level_multi = list_cons(strdup(argv[i + 1]), opt_level_multi);
            log_printf("Added map level path to opt_level_multi: %s\n", argv[i + 1]);
            i++;
        }

        if (strcmp(argv[i], "--link") == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }
            opt_link = argv[i++];
        }

#if ENABLE_DEDICATED_SERVER==1
        if (strcmp(argv[i], "--ipv4") == 0 || strcmp(argv[i], "--ipv6") == 0)
        {
            if (i + 1 == argc)
            {
                opt_error(argv[i]);
                exit(EXIT_FAILURE);
            }

            opt_ipaddr = argv[i++];
        }
#endif

        if (strcmp(argv[i], "--online") == 0)
        {
            opt_online = 1;
            continue;
        }

        if (strcmp(argv[i], "--putt") == 0)
        {
            opt_game = GAME_PUTT;
            continue;
        }

        if (strcmp(argv[i], "--ball") == 0)
        {
            opt_game = GAME_BALL;
            continue;
        }

        /* Perform magic on a single unrecognized argument. */

        /*if (argc == 2)
        {
            size_t len = strlen(argv[i]);
            int level = 0;

            if (len > 4)
            {
                char *ext = argv[i] + len - 4;

                if (strcmp(ext, ".map") == 0)
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    strncpy_s(ext, sizeof (ext), ".sol", 4);
#else
                    strncpy(ext, ".sol", 4);
#endif

                if (strcmp(ext, ".sol") == 0)
                    level = 1;
            }

            if (level)
                opt_level = argv[i];
            else if (str_ends_with(argv[i], ".nbr") ||
                     str_ends_with(argv[i], ".nbrx"))
                opt_replay = argv[i];

            break;
        }*/

        if (argc >= 2)
        {
            if (str_ends_with(argv[i], ".nbr") ||
                str_ends_with(argv[i], ".nbrx"))
                opt_replay = argv[i];
        }
    }
}

#undef opt_usage
#undef opt_error

static void opt_quit(void)
{
    opt_replay = NULL;

    while (opt_level_multi)
    {
        free(opt_level_multi->data);
        opt_level_multi->data = NULL;
        opt_level_multi = list_rest(opt_level_multi);
    }

    opt_link   = NULL;

#if ENABLE_DEDICATED_SERVER==1
    opt_ipaddr = NULL;
#endif
}

/*---------------------------------------------------------------------------*/

#if NB_STEAM_API==0 && !defined(__EMSCRIPTEN__)
static void shot(void)
{
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH==1
    if (game_setup_process())
        return;
#endif

#if NB_STEAM_API==0
    char filename_primary[MAXSTR];

    const int decimal    = config_screenshot();
    const int secdecimal = ROUND(decimal / 10000);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(filename_primary, sizeof (filename_primary),
#else
    sprintf(filename_primary,
#endif
            "Screenshots/screen_%04d-%04d.png",
            secdecimal, decimal);
    video_snap(filename_primary);

#if ENABLE_DUALDISPLAY==1
    char filename_secondary[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(filename_secondary, sizeof (filename_secondary),
#else
    sprintf(filename_secondary,
#endif
            "Screenshots/screen_%04d-%04d_secondary.png",
            secdecimal, decimal);

    video_dualdisplay_snap(filename_secondary);
#endif
#endif
#endif
}
#endif

/*---------------------------------------------------------------------------*/

#if DEVEL_BUILD && !defined(NDEBUG)
static void toggle_wire(void)
{
    glToggleWireframe_();
}
#endif

/*---------------------------------------------------------------------------*/

/*
 * Track held direction keys.
 */
static char key_pressed[4];

static const int key_other[4] = { 1, 0, 3, 2 };

static const int *key_axis[4] = {
    &CONFIG_JOYSTICK_AXIS_Y0,
    &CONFIG_JOYSTICK_AXIS_Y0,
    &CONFIG_JOYSTICK_AXIS_X0,
    &CONFIG_JOYSTICK_AXIS_X0
};

static const float key_tilt[4] = { -1.0f, +1.0f, -1.0f, +1.0f };

static int handle_key_dn(SDL_Event *e)
{
    int d = 1;
    int c = SDL_GET_KEYSYM(e); // Was: e->key.keysym.sym

    int dir = -1;

#ifdef _DEBUG
    //if (config_get_d(CONFIG_INPUT_EBF) && mainloop_ebf.iter >= 2)
        //log_printf("Input Events between frame (%d): st_keybd(%d, %d)\n", mainloop_ebf.iter - 1, c, 1);
#endif

    /* SDL made me do it. */
#ifndef __EMSCRIPTEN__
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3!=1
#ifdef __APPLE__
    if (c == SDLK_q  && e->key.keysym.mod & KMOD_GUI)
#endif
#ifdef _WIN32
    if (c == SDLK_F4 && e->key.keysym.mod & KMOD_ALT)
#endif
    {
        return 0;
    }
#endif
#endif

    /* ====== WGCL OPERATOR ====== */

    if (c == SDLK_CALL || c == SDLK_ENDCALL) {
        if (e->key.repeat) return d;

        if (c == SDLK_CALL) {
            audio_play("snd/2.2/ui_operator_startcall.ogg", 1.0f);
            audio_music_call_start(0.5f);
            hud_incomecall_start();
        }
        if (c == SDLK_ENDCALL) {
            audio_play("snd/2.2/ui_operator_endcall.ogg", 1.0f);
            audio_music_call_end(0.5f);
            hud_incomecall_end();
        }
    }

    /* ====== END WGCL OPERATOR ====== */

    /* CAPSLOCK + F1-F12 + PRINT + SCROLL + PAUSE */

    for (unsigned int i_fn_key = SDLK_CAPSLOCK; i_fn_key <= SDLK_PAUSE; i_fn_key++)
        if (c == i_fn_key) {
            if (e->key.repeat) return d;
            //return st_keybd(c, 1);
        }

    if (KEY_IS_PAUSE(c) ||
        c == SDLK_TAB || c == SDLK_CAPSLOCK || c == SDLK_LSHIFT || c == SDLK_RSHIFT)
    {
        if (e->key.repeat)
            return d;
        return st_keybd(c, 1);
    }

    if (KEY_IS_ENTER(c))
    {
        if (e->key.repeat)
            return d;
        return st_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 1);
    }

    if (KEY_IS_FULLSCREEN(c))
    {
        if (e->key.repeat)
            return d;
#if NB_HAVE_PB_BOTH!=1 || !defined(__EMSCRIPTEN__)
        video_fullscreen(!config_get_d(CONFIG_FULLSCREEN));
#if ENABLE_DUALDISPLAY==1
        video_dualdisplay_fullscreen(config_get_d(CONFIG_FULLSCREEN));
#endif
        config_save();
#endif
        return goto_state(curr_state());
    }

    switch (c)
    {
#if NB_STEAM_API==0 && !defined(__EMSCRIPTEN__)
        case KEY_SCREENSHOT:
            shot();
            break;
#endif
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
        case KEY_FPS:
            config_tgl_d(CONFIG_FPS);
            break;
        case KEY_WIREFRAME:
            if (config_cheat())
                toggle_wire();
            break;
        case KEY_RESOURCES:
            if (config_cheat())
            {
                light_load();
                mtrl_reload();
            }
        break;
#endif

        default:
            if (config_tst_d(CONFIG_KEY_FORWARD, c))
                dir = 0;
            else if (config_tst_d(CONFIG_KEY_BACKWARD, c))
                dir = 1;
            else if (config_tst_d(CONFIG_KEY_LEFT, c))
                dir = 2;
            else if (config_tst_d(CONFIG_KEY_RIGHT, c))
                dir = 3;

            if (dir != -1)
            {
                /* Ignore auto-repeat on direction keys. */

                if (e->key.repeat)
                    break;

                key_pressed[dir] = 1;
                st_stick(config_get_d(*key_axis[dir]), key_tilt[dir]);
            }
            else
                d = st_keybd(SDL_GET_KEYSYM(e), 1); // Was: e->key.keysym.sym
    }

    return d;
}

static int handle_key_up(SDL_Event *e)
{
    int d = 1;
    int c = SDL_GET_KEYSYM(e); // Was: e->key.keysym.sym

    int dir = -1;

#ifdef _DEBUG
    //if (config_get_d(CONFIG_INPUT_EBF) && mainloop_ebf.iter >= 2)
        //log_printf("Input Events between frame (%d): st_keybd(%d, %d)\n", mainloop_ebf.iter - 1, c, 0);
#endif

    if (KEY_IS_PAUSE(c))
        return st_keybd(c, 0);

    if (KEY_IS_ENTER(c))
        return st_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 0);

    switch (c)
    {
        default:
            if (config_tst_d(CONFIG_KEY_FORWARD, c))
            {
                arrow_downcounter[0] -= 1;
                arrow_downcounter[0]  = CLAMP(0, arrow_downcounter[0], 1);
                st_stick(config_get_d(CONFIG_JOYSTICK_AXIS_Y0), 0);
            }
            else if (config_tst_d(CONFIG_KEY_BACKWARD, c))
            {
                arrow_downcounter[1] -= 1;
                arrow_downcounter[1]  = CLAMP(0, arrow_downcounter[1], 1);
                st_stick(config_get_d(CONFIG_JOYSTICK_AXIS_Y0), 0);
            }
            else if (config_tst_d(CONFIG_KEY_LEFT, c))
            {
                arrow_downcounter[2] -= 1;
                arrow_downcounter[2]  = CLAMP(0, arrow_downcounter[2], 1);
                st_stick(config_get_d(CONFIG_JOYSTICK_AXIS_X0), 0);
            }
            else if (config_tst_d(CONFIG_KEY_RIGHT, c))
            {
                arrow_downcounter[3] -= 1;
                arrow_downcounter[3]  = CLAMP(0, arrow_downcounter[3], 1);
                st_stick(config_get_d(CONFIG_JOYSTICK_AXIS_X0), 0);
            }

            if (dir != -1)
            {
                key_pressed[dir] = 0;

                if (key_pressed[key_other[dir]])
                    st_stick(config_get_d(*key_axis[dir]), -key_tilt[dir]);
                else
                    st_stick(config_get_d(*key_axis[dir]), 0.0f);
            }
            else d = st_keybd(SDL_GET_KEYSYM(e), 0); // Was: e->key.keysym.sym
    }

    return d;
}

#ifdef __EMSCRIPTEN__
enum
{
    USER_EVENT_BACK  = -1,
    USER_EVENT_PAUSE = 0
};

void push_user_event(int code)
{
    SDL_Event event = { SDL_USEREVENT };
    event.user.code = code;
    SDL_PushEvent(&event);
}
#endif

/*---------------------------------------------------------------------------*/

#if ENABLE_MOON_TASKLOADER!=0
/*
 * Custom SDL event code for moon taskloader events.
 */
Uint32 MOON_TASKLOADER_EVENT = -1u;

/*
 * Push a custom SDL event on the queue from another thread.
 */
static void dispatch_moon_taskloader_event(void *data)
{
    SDL_Event e;

    memset(&e, 0, sizeof (e));

    e.type = MOON_TASKLOADER_EVENT;
    e.user.data1 = data;

    /* This is thread safe. */

    SDL_PushEvent(&e);
}

/*
 * Start the moon taskloader thread.
 *
 * SDL must be initialized at this point for moon taskloader event dispatch to work.
 */
static int initialize_moon_taskloader(void)
{
    /* Get a custom event code for fetch events. */
    MOON_TASKLOADER_EVENT = SDL_RegisterEvents(1);

    if (MOON_TASKLOADER_EVENT == 0) return 0;

    /* Start the thread. */
    return moon_taskloader_init(dispatch_moon_taskloader_event);
}
#endif

/*---------------------------------------------------------------------------*/

static int goto_level(const List level_multi)
{
    if (level_multi == NULL) return 0;

    static struct level lvl_v[30];

    int lvl_count        = 0;
    int lvl_count_loaded = 0;

    for (List p = (const List) level_multi; p && lvl_count < 30; p = p->next)
    {
        struct level *lvl  = &lvl_v[lvl_count_loaded];
        const char   *path = fs_resolve((const char *) p->data);

        if (config_putt())
        {
            if (path)
            {
                hole_init(NULL);

                if (hole_load(0, path) &&
                    hole_load(1, path) &&
                    hole_goto(1, 1))
                {
                    /* Start standalone course! */

                    return 1;
                }
            }
        }
        else if (config_ball() && path &&
                 (str_ends_with(path, ".csol")  ||
                  str_ends_with(path, ".csolx") ||
                  str_ends_with(path, ".sol")   ||
                  str_ends_with(path, ".solx")))
        {
            if (level_load(path, lvl))
            {
                /* No bonus or master levels allowed on this standalone */

                if (!lvl->is_master && !lvl->is_bonus)
                {
                    if (lvl_count_loaded > 0)
                    {
                        memset(lvl_v[lvl_count_loaded - 1].next, 0, sizeof (struct level));
                        lvl_v[lvl_count_loaded - 1].next = lvl;
                    }

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(lvl->name, sizeof (lvl->name),
#else
                    sprintf(lvl->name,
#endif
                            "%d", lvl_count_loaded + 1);

                    lvl_count_loaded++;
                }
                else memset(lvl, 0, sizeof (struct level));
            }
            else log_errorf("File %s is not in game path (at index %d)\n", p->data, lvl_count_loaded);
        }
        else log_errorf("File %s is not in game path (at index %d)\n", p->data, lvl_count_loaded);

        lvl_count++;
    }

    progress_reinit(MODE_STANDALONE);

    /* Check whether standalone set is loaded correctly. */

    if (config_ball())
    {
        /* Start standalone set! */

        if (lvl_count_loaded != 0 && progress_play(&lvl_v[0]))
            return 1;

        /* ...otherwise go to main menu screen. */

        progress_reinit(MODE_NONE);
    }

    return 0;
}

/*---------------------------------------------------------------------------*/

static int fetch_packages_offline = 0;

static void refresh_packages_done(void *data, void *extra_data)
{
    struct state *start_state = (struct state *) data;

    if (opt_link && game_link_handle(opt_link))
        return;

#if NB_HAVE_PB_BOTH==1
#ifndef __EMSCRIPTEN__
    if (!check_game_setup())
    {
        goto_game_setup(start_state, 0,
                        goto_name_setup,
                        goto_ball_setup);
        return;
    }
#endif
    goto_ball_intro(start_state);
#else
    goto_end_support(start_state);
#endif
}

static int cmp_available_packages(const void *A, const void *B)
{
    const struct package *a = (const struct package *) A;
    const struct package *b = (const struct package *) B;

    const int a_is_set = strcmp(a->type, "set") == 0;
    const int b_is_set = strcmp(b->type, "set") == 0;

    // Level sets come first.

    if (a_is_set && !b_is_set)
        return -1;

    if (b_is_set && !a_is_set)
        return +1;

    if (a_is_set && b_is_set)
    {
        // Level sets in sets.txt take precedence.

        STRBUF a_file = joinstr(a->id, ".txt");
        STRBUF b_file = joinstr(b->id, ".txt");

        int a_index = set_bundle_index(CSTR(a_file));
        int b_index = set_bundle_index(CSTR(a_file));

        if (a_index >= 0 && b_index < 0)
            return -1;

        if (b_index >= 0 && a_index < 0)
            return +1;

        if (a_index >= 0 && b_index >= 0)
            return a_index - b_index;
    }

    const int a_is_course = strcmp(a->type, "course") == 0;
    const int b_is_course = strcmp(b->type, "course") == 0;

    // Courses come after level sets.

    if (a_is_course && !b_is_course)
        return -1;

    if (b_is_course && !a_is_course)
        return +1;

    if (a_is_course && b_is_course)
    {
        const char *a_sub = strchr(a->id, '-');
        const char *b_sub = strchr(b->id, '-');

        if (a_sub && b_sub)
        {
            STRBUF a_name = joinstr("holes-", a_sub + 1);
            STRBUF b_name = joinstr("holes-", b_sub + 1);
            STRBUF a_file = joinstr(CSTR(a_name), ".txt");
            STRBUF b_file = joinstr(CSTR(b_name), ".txt");

            int a_index = course_bundle_index(CSTR(a_file));
            int b_index = course_bundle_index(CSTR(b_file));

            if (a_index >= 0 && b_index < 0)
                return -1;

            if (b_index >= 0 && a_index < 0)
                return +1;

            if (a_index >= 0 && b_index >= 0)
                return a_index - b_index;
        }
    }

    // Rest are ordered by id (e.g., "set-mym").

    return SDL_strcasecmp(a->id, b->id);
}

/*
 * Start package refresh and go to given state when done.
 */
static void main_preload(struct state *start_state, int (*start_fn)(struct state *))
{
    if (config_online())
    {
        struct fetch_callback callback = {0};

        callback.data = start_state;
        callback.done = refresh_packages_done;

        goto_state(&st_loading);

        /* To sort packages by sets.txt / courses.txt order, metadata must be loaded first. */

        set_init(0);
        course_init();

        /* Link processing works best with a package list. */

        if (package_refresh(callback, cmp_available_packages))
        {
            /* Callback takes care of link processing and starting screen. */
            return;
        }

        /* But attempt it even without a package list. */

        if (opt_link && game_link_handle(opt_link))
        {
            /* Link processing navigates to the appropriate screen. */
            return;
        }
    }

    /* Go to the starting screen. */

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (!check_game_setup())
    {
        goto_game_setup(start_state, start_fn,
                        goto_name_setup,
                        goto_ball_setup);
        return;
    }
#endif

    if (start_fn) start_fn(start_state);
    else goto_state(start_state);
}

/*---------------------------------------------------------------------------*/

#if ENABLE_DEDICATED_SERVER==1

Uint32 DEDICATED_SERVER_EVENT = -1u;
int networking_ec;

static void dispatch_networking_event(void *data)
{
    SDL_Event e;

    memset(&e, 0, sizeof (e));

    e.type       = DEDICATED_SERVER_EVENT;
    e.user.data1 = data;

    /* First, the variable values, before push the thread event. */

    SDL_PushEvent(&e);
}

static void dispatch_networking_error_event(int ec)
{
    networking_ec = ec;
}

#endif

/*---------------------------------------------------------------------------*/

static int loop(void);

int st_global_loop(void)
{
    return loop();
}

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__)
static struct SDL_TouchFingerEvent opt_touch_event;

static int opt_touch_anchor = 0;
#endif

#if defined(__GAMECUBE__) && defined(__WII__)
static int handleSysIsHomeMenu = 0;

static int handleSysQuit     = 0;
static int handleSysShutdown = 0;
static int handleSysReset    = 0;

static void console_power_pressed(void)
{
    handleSysShutdown = 1;
}

static void console_reset_pressed(void)
{
    handleSysReset = 1;
}

static void remote_power_pressed(s32 chan)
{
    handleSysShutdown = 1;
}

static s8  prevCtrlStickX    = 0;
static s8  prevCtrlStickY    = 0;
static s8  prevCStickX       = 0;
static s8  prevCStickY       = 0;
static int prevWiiX          = 0;
static int prevWiiY          = 0;
static int handleWiimoteTilt = 0;

static int clamp_stick_axis(int val)
{
    if (val > 0)
    {
        if (val > 16)
            return val - 16;
        else
            return 0;
    }
    if (val < 0)
    {
        if (val < -16)
            return val + 16;
        else
            return 0;
    }
    return 0;
}
#endif

static int main_loop_nowindowfocused = 0;

struct main_loop_ebf mainloop_ebf;

static int goto_pause(void)
{
    if (config_putt())
        return goto_putt_pause(&st_putt_over, 1);
    else if (config_ball() &&
             (curr_state() == &st_play_ready ||
              curr_state() == &st_play_set   ||
              curr_state() == &st_play_loop  ||
              curr_state() == &st_look))
        return goto_ball_pause(curr_state());
    else return 0;
}

static int loop(void)
{
    if (!config_get_d(CONFIG_INPUT_EBF) &&
        mainloop_ebf.iter >= 1 && mainloop_ebf.used)
        return 1;
    else if (config_get_d(CONFIG_INPUT_EBF) &&
             mainloop_ebf.iter >= 1 && !mainloop_ebf.used)
    {
        mainloop_ebf.used = 1;
        return 1;
    }

    mainloop_ebf.iter++;

#if defined(__GAMECUBE__) && defined(__WII__)
    if (handleSysQuit || handleSysShutdown || handleSysReset)
        goto main_loop_ebf_done;

    u16 gcButtonsPressed;
    u16 gcButtonsReleased;
    s16 ctrlStickX;
    s16 ctrlStickY;
    s16 cStickX;
    s16 cStickY;

    WPADData *wpad;
    u16 wiiButtonsPressed;
    u16 wiiButtonsReleased;
    u16 wiiButtonsHeld;

    PAD_ScanPads();
    WPAD_ScanPads();

    gcButtonsPressed = PAD_ButtonsDown(0);
    wiiButtonsPressed = WPAD_ButtonsDown(0);
    if (gcButtonsPressed)
        handleWiimoteTilt = 0;
    if (wiiButtonsPressed)
        handleWiimoteTilt = 1;
    if      (gcButtonsPressed & PAD_BUTTON_A || wiiButtonsPressed & WPAD_BUTTON_A)
        return st_buttn(0, 1);
    else if (gcButtonsPressed & PAD_BUTTON_B || wiiButtonsPressed & WPAD_BUTTON_B)
        return st_buttn(1, 1);
    else if (gcButtonsPressed & PAD_BUTTON_X || wiiButtonsPressed & WPAD_BUTTON_1)
        return st_buttn(2, 1);
    else if (gcButtonsPressed & PAD_BUTTON_Y || wiiButtonsPressed & WPAD_BUTTON_2)
        return st_buttn(3, 1);
    else if (gcButtonsPressed & PAD_BUTTON_START || wiiButtonsPressed & WPAD_BUTTON_PLUS)
        return st_buttn(8, 1);
    else if (wiiButtonsPressed & WPAD_BUTTON_LEFT)
    {
        st_stick(2, -1);
        return 1;
    }
    else if (wiiButtonsPressed & WPAD_BUTTON_RIGHT)
    {
        st_stick(2, +1);
        return 1;
    }
    else if (gcButtonsPressed & PAD_TRIGGER_Z)
        config_tgl_d(CONFIG_FPS);

    gcButtonsReleased = PAD_ButtonsUp(0);
    wiiButtonsReleased = WPAD_ButtonsUp(0);
    if      (gcButtonsReleased & PAD_BUTTON_A || wiiButtonsReleased & WPAD_BUTTON_A)
        return st_buttn(0, 0);
    else if (gcButtonsReleased & PAD_BUTTON_B || wiiButtonsReleased & WPAD_BUTTON_B)
        return st_buttn(1, 0);
    else if (gcButtonsReleased & PAD_BUTTON_X || wiiButtonsReleased & WPAD_BUTTON_1)
        return st_buttn(2, 0);
    else if (gcButtonsReleased & PAD_BUTTON_Y || wiiButtonsReleased & WPAD_BUTTON_2)
        return st_buttn(3, 0);
    else if (gcButtonsReleased & PAD_BUTTON_START || wiiButtonsReleased & WPAD_BUTTON_2)
        return st_buttn(8, 0);
    else if (wiiButtonsReleased & WPAD_BUTTON_LEFT)
    {
        st_stick(2, 0);
        return 1;
    }
    else if (wiiButtonsReleased & WPAD_BUTTON_RIGHT)
    {
        st_stick(2, 0);
        return 1;
    }

    ctrlStickX =  clamp_stick_axis(PAD_StickX(0));
    ctrlStickY = -clamp_stick_axis(PAD_StickY(0));
    if (ctrlStickX != prevCtrlStickX)
    {
        st_stick(0, (float) (ctrlStickX << 8));
        prevCtrlStickX = ctrlStickX;
    }
    if (ctrlStickY != prevCtrlStickY)
    {
        st_stick(1, (float) (ctrlStickY << 8));
        prevCtrlStickY = ctrlStickY;
    }

    cStickX =  clamp_stick_axis(PAD_SubStickX(0));
    cStickY = -clamp_stick_axis(PAD_SubStickY(0));
    if (cStickX != prevCStickX)
    {
        st_stick(2, (float) (cStickX) / 50.0);
        prevCStickX = cStickX;
    }
    if (cStickY != prevCStickY)
    {
        st_stick(3, (float) (cStickY) / 50.0);
        prevCStickY = cStickY;
    }

    wpad = WPAD_Data(WPAD_CHAN_0);

    if (wpad->ir.valid)
    {
        int xrel = wpad->ir.x - prevWiiX;
        int yrel = wpad->ir.y - prevWiiY;

        /* Convert to OpenGL coordinates. */

        int ax = +wpad->ir.x;
        int ay = -wpad->ir.y + video.window_h;
        int dx = +xrel;
        int dy = (config_get_d(CONFIG_MOUSE_INVERT) ?
                 +yrel : -yrel);

        /* Convert to pixels. */

        ax = ROUND(ax * video.device_scale);
        ay = ROUND(ay * video.device_scale);
        dx = ROUND(dx * video.device_scale);
        dy = ROUND(dy * video.device_scale);

        st_point(ax, ay, dx, dy);
        prevWiiX = ax;
        prevWiiY = ay;
    }

    if (handleWiimoteTilt)
        st_angle(wpad->orient.pitch, wpad->orient.roll);

    return 1;
#else
    SDL_Event e;

    int d = 1;

    int ax, ay, dx, dy;

#ifdef __EMSCRIPTEN__
    double clientWidth, clientHeight;

    int w, h;

    emscripten_get_element_css_size("#canvas", &clientWidth, &clientHeight);

    w = (int) clientWidth;
    h = (int) clientHeight;

    if (w != video.window_w || h != video.window_h)
        video_set_window_size(w, h);
#endif

#if NB_PB_WITH_XBOX==1
    d = joy_update();
#endif

    /* Process SDL events. */

    while (d && SDL_PollEvent(&e))
    {
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
        if (opt_touch)
        {
            switch (e.type)
            {
                case SDL_MOUSEMOTION:
                    /* Convert to bottom left origin. */

                    ax = +e.motion.x;
                    ay = -e.motion.y + video.window_h;
                    dx = +e.motion.xrel;
                    dy = (config_get_d(CONFIG_MOUSE_INVERT) ?
                         +e.motion.yrel : -e.motion.yrel);

                    /* Scale to viewport pixels. */

                    ax = ROUND(ax * video.device_scale);
                    ay = ROUND(ay * video.device_scale);
                    dx = ROUND(dx * video.device_scale);
                    dy = ROUND(dy * video.device_scale);

                    opt_touch_event.type = SDL_FINGERMOTION;
                    opt_touch_event.x    =         (((float) ax) / video.device_w);
                    opt_touch_event.y    = (1.0f - (((float) ay) / video.device_h));

                    if (opt_touch_anchor)
                    {
                        opt_touch_event.dx += ((float) +dx) / video.device_w;
                        opt_touch_event.dy += ((float) -dy) / video.device_h;

                        opt_touch_event.dx = CLAMP(-1, opt_touch_event.dx, +1);
                        opt_touch_event.dy = CLAMP(-1, opt_touch_event.dy, +1);
                    }

                    if (config_get_d(CONFIG_MOUSE_INVERT))
                        opt_touch_event.dy *= -1;

                break;

                case SDL_MOUSEBUTTONDOWN:
                    opt_touch_anchor = 1;
                    opt_touch_event.type = SDL_FINGERDOWN;
                    break;

                case SDL_MOUSEBUTTONUP:
                    opt_touch_anchor     = 0;
                    opt_touch_event.dx   = 0;
                    opt_touch_event.dy   = 0;
                    opt_touch_event.type = SDL_FINGERUP;
                    break;
            }
        }
#endif

        switch (e.type)
        {
            case SDL_QUIT:
                goto main_loop_ebf_done;

#ifdef __EMSCRIPTEN__
            case SDL_USEREVENT:
                switch (e.user.code)
                {
                    case USER_EVENT_BACK:
#if NB_HAVE_PB_BOTH==1
                        EM_ASM({
                            if (systemsettings_wgclstate_ui_enabled)
                                CoreLauncherOptions_SystemSettings_BackBtnClicked();

                            if (gameoptions_wgclstate_ui_enabled)
                                CoreLauncherOptions_GameOptions_BackBtnClicked();
                        });
#endif
                        d = st_keybd(KEY_EXIT, 1);
                        break;

                    case USER_EVENT_PAUSE:
                        if (video_get_grab())
                            d = goto_pause();
                        else if (config_ball() &&
                                 (curr_state() == &st_demo_play || curr_state() == &st_demo_look))
                            d = demo_pause_goto(1);
                        break;
                }
                break;
#endif

#if NEVERBALL_FAMILY_API == NEVERBALL_PC_FAMILY_API
            case SDL_MOUSEMOTION:
                video_has_touch = 0;

                /* Convert to bottom left origin. */

                ax = +e.motion.x;
                ay = -e.motion.y + video.window_h;
                dx = +e.motion.xrel;
                dy = (config_get_d(CONFIG_MOUSE_INVERT) ?
                     +e.motion.yrel : -e.motion.yrel);

                /* Scale to viewport pixels. */

                ax = ROUND(ax * video.device_scale);
                ay = ROUND(ay * video.device_scale);
                dx = ROUND(dx * video.device_scale);
                dy = ROUND(dy * video.device_scale);

#ifdef _DEBUG
                //if (config_get_d(CONFIG_INPUT_EBF) && mainloop_ebf.iter >= 2)
                    //log_printf("Input Events between frame (%d): st_point(%d, %d, %d, %d)\n", mainloop_ebf.iter - 1, ax, ay, dx, dy);
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
                if (opt_touch)       st_touch(&opt_touch_event);
                else if (!opt_touch)
#endif
                    st_point(ax, ay, dx, dy);

                break;

            case SDL_MOUSEBUTTONDOWN:
                video_has_touch = 0;

#ifdef _DEBUG
                //if (config_get_d(CONFIG_INPUT_EBF) && mainloop_ebf.iter >= 2)
                    //log_printf("Input Events between frame (%d): st_click(%d, %d)\n", mainloop_ebf.iter - 1, e.button.button, 1);
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
                if (opt_touch)       d = st_touch(&opt_touch_event);
                else if (!opt_touch)
#endif
                    d = st_click(e.button.button, 1);
                break;

            case SDL_MOUSEBUTTONUP:
                video_has_touch = 0;

#ifdef _DEBUG
                //if (config_get_d(CONFIG_INPUT_EBF) && mainloop_ebf.iter >= 2)
                    //log_printf("Input Events between frame (%d): st_click(%d, %d)\n", mainloop_ebf.iter - 1, e.button.button, 0);
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
                if (opt_touch)       d = st_touch(&opt_touch_event);
                else if (!opt_touch)
#endif
                    d = st_click(e.button.button, 0);
                break;
#endif

            case SDL_FINGERDOWN:
            case SDL_FINGERUP:
            case SDL_FINGERMOTION:
                video_has_touch = 1;
                d = st_touch(&e.tfinger);
                break;

#if NEVERBALL_FAMILY_API == NEVERBALL_PC_FAMILY_API
            case SDL_KEYDOWN:
                d = handle_key_dn(&e);
                break;

            case SDL_KEYUP:
                d = handle_key_up(&e);
                break;
#endif

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3!=1
            case SDL_WINDOWEVENT:
                switch (e.window.event)
#endif
                {
                    case SDL_WINDOWEVENT_FOCUS_LOST:
                        main_loop_nowindowfocused = 1;
#ifndef __EMSCRIPTEN__
                        audio_suspend();
#endif
                        if (video_get_grab())
                            d = goto_pause();
                        else if (config_ball() &&
                                 (curr_state() == &st_demo_play || curr_state() == &st_demo_look))
                            d = demo_pause_goto(1);
                        break;

                    case SDL_WINDOWEVENT_FOCUS_GAINED:
                        main_loop_nowindowfocused = 0;
#ifndef __EMSCRIPTEN__
                        audio_resume();
#endif
                        break;

                    case SDL_WINDOWEVENT_MOVED:
                        if (config_get_d(CONFIG_DISPLAY) != video_display())
                        {
                            config_set_d(CONFIG_DISPLAY, video_display());
                            goto_state(curr_state());
                        }
                        break;

                    case SDL_WINDOWEVENT_RESIZED:
                        /*log_printf("Resize event (%u, %dx%d)\n",
                                     e.window.windowID,
                                     e.window.data1,
                                     e.window.data2);*/

                        video_clear();
                        video_resize(e.window.data1, e.window.data2);
#if ENABLE_DUALDISPLAY==1
                        video_dualdisplay_resize(e.window.data1, e.window.data2);
                        video_set_window_size(e.window.data1, e.window.data2);
                        video_dualdisplay_set_window_size(e.window.data1, e.window.data2);
#endif
                        gui_resize();
                        break;

                    case SDL_WINDOWEVENT_SIZE_CHANGED:
                        /*log_printf("Size change event (%u, %dx%d)\n",
                                     e.window.windowID,
                                     e.window.data1,
                                     e.window.data2);*/

                        video_clear();
                        video_resize(e.window.data1, e.window.data2);
#if ENABLE_DUALDISPLAY==1
                        video_dualdisplay_resize(e.window.data1, e.window.data2);
                        video_set_window_size(e.window.data1, e.window.data2);
                        video_dualdisplay_set_window_size(e.window.data1, e.window.data2);
#endif
                        gui_resize();
                        config_save();
                        goto_state(curr_state());
                        break;

                    case SDL_WINDOWEVENT_MAXIMIZED:
                        config_set_d(CONFIG_MAXIMIZED, 1);
                        gui_resize();
                        config_save();
                        goto_state(curr_state());
                        break;

                    case SDL_WINDOWEVENT_RESTORED:
                        config_set_d(CONFIG_MAXIMIZED, 0);
                        gui_resize();
                        config_save();
                        goto_state(curr_state());
                        break;
                }
                break;

            case SDL_TEXTINPUT:
                text_input_str(e.text.text, 1);
                break;

//#if NEVERBALL_FAMILY_API != NEVERBALL_PC_FAMILY_API && NB_PB_WITH_XBOX==0
#if NB_PB_WITH_XBOX==0 && !defined(__EMSCRIPTEN__)
            case SDL_CONTROLLERAXISMOTION:
                joy_axis_gamectrlr(SDL_GET_GAMEPAD_GAXIS(e).which, SDL_GET_GAMEPAD_GAXIS(e).axis, JOY_VALUE(SDL_GET_GAMEPAD_GAXIS(e).value));
                break;

            case SDL_CONTROLLERBUTTONDOWN:
                d = joy_button_gamectrlr(SDL_GET_GAMEPAD_GBUTTON(e).which, (SDL_GameControllerButton) SDL_GET_GAMEPAD_GBUTTON(e).button, 1);
                break;

            case SDL_CONTROLLERBUTTONUP:
                d = joy_button_gamectrlr(SDL_GET_GAMEPAD_GBUTTON(e).which, (SDL_GameControllerButton) SDL_GET_GAMEPAD_GBUTTON(e).button, 0);
                break;

            case SDL_CONTROLLERDEVICEADDED:
                joy_add_gamectrlr(SDL_GET_GAMEPAD_GDEVICE(e).which);
                break;

            case SDL_CONTROLLERDEVICEREMOVED:
                joy_remove(SDL_GET_GAMEPAD_GDEVICE(e).which);
                break;

            /*case SDL_JOYAXISMOTION:
                joy_axis(e.jaxis.which, e.jaxis.axis, JOY_VALUE(e.jaxis.value));
                break;

            case SDL_JOYBUTTONDOWN:
                d = joy_button(e.jbutton.which, e.jbutton.button, 1);
                break;

            case SDL_JOYBUTTONUP:
                d = joy_button(e.jbutton.which, e.jbutton.button, 0);
                break;

            case SDL_JOYDEVICEADDED:
                joy_add(e.jdevice.which);
                break;

            case SDL_JOYDEVICEREMOVED:
                joy_remove(e.jdevice.which);
                break;*/
#endif

            case SDL_MOUSEWHEEL:
                st_wheel(e.wheel.x, e.wheel.y);
                break;

            default:
#if ENABLE_MOON_TASKLOADER!=0
                if (e.type == MOON_TASKLOADER_EVENT)
                    moon_taskloader_handle_event(e.user.data1);
#endif
#if ENABLE_FETCH && !defined(__EMSCRIPTEN__)
                if (e.type == FETCH_EVENT)
                    fetch_handle_event(e.user.data1);
#endif
#if ENABLE_DEDICATED_SERVER==1
                if (e.type == DEDICATED_SERVER_EVENT)
                {
                    /* FIXME: Waiting for handle event functions. */
                }
#endif
                break;
        }

        /* if (check_malfunctions())
            SDL_EVENT_ANTI_MALFUNCTIONS(e); */
    }

    /* Process events via the tilt sensor API. */

    if (tilt_stat())
    {
        int b;
        int s;

        st_angle(tilt_get_x(),
                 tilt_get_z());

        while (tilt_get_button(&b, &s))
        {
            const int L = config_get_d(CONFIG_JOYSTICK_DPAD_L);
            const int R = config_get_d(CONFIG_JOYSTICK_DPAD_R);
            const int U = config_get_d(CONFIG_JOYSTICK_DPAD_U);
            const int D = config_get_d(CONFIG_JOYSTICK_DPAD_D);

            if (b == L || b == R || b == U || b == D)
            {
                static int pad[4] = { 0, 0, 0, 0 };

                /* Track the state of the D-pad buttons. */

                if      (b == L) pad[0] = s;
                else if (b == R) pad[1] = s;
                else if (b == U) pad[2] = s;
                else if (b == D) pad[3] = s;

                d = st_dpad(b, s, pad);
            }
            else d = st_buttn(b, s);
        }
    }

    if (!d && !mainloop_ebf.done)
        mainloop_ebf.done = 1;

    return d;
#endif

main_loop_ebf_done:

    mainloop_ebf.done = 1;
    return 0;
}

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH!=1 || !defined(__EMSCRIPTEN__)
static int is_replay(struct dir_item *item)
{
    return str_ends_with(item->path, str_ends_with(item->path, ".nbrx") ? ".nbrx" : ".nbr");
}

static int is_score_file(struct dir_item *item)
{
    return str_starts_with(item->path, "neverballhs-");
}

static void make_dirs_and_migrate(void)
{
    Array items;
    int i;

    const char *src;
    char *dst;

    /* Only limited folders to be created */
    fs_mkdir("Campaign");

    if (fs_mkdir("Replays"))
    {
        if ((items = fs_dir_scan("", is_replay)))
        {
            for (i = 0; i < array_len(items); i++)
            {
                src = DIR_ITEM_GET(items, i)->path;
                dst = concat_string("Replays/", src, NULL);
                fs_rename(src, dst);
                free(dst);
                dst = NULL;
            }

            fs_dir_free(items);
        }
    }

    if (fs_mkdir("Scores"))
    {
        if ((items = fs_dir_scan("", is_score_file)))
        {
            for (i = 0; i < array_len(items); i++)
            {
                src = DIR_ITEM_GET(items, i)->path;
                dst = concat_string("Scores/",
                                    src + sizeof ("neverballhs-") - 1,
                                    ".txt",
                                    NULL);
                fs_rename(src, dst);
                free(dst);
                dst = NULL;
            }

            fs_dir_free(items);
        }
    }

    fs_mkdir("Screenshots");
}
#endif

/*---------------------------------------------------------------------------*/

static int handle_installed_action(int pi)
{
    /* Go to level set. */

    if (pi >= 0 && strcmp(package_get_type(pi), "set") == 0)
    {
        const char *package_id = package_get_id(pi);
        STRBUF file = joinstr(package_id, ".txt");
        int index = -1;

        set_init(0);

        index = set_find(CSTR(file));

        if (!(index >= 0))
            log_errorf("Failure to find level set from package ID: %s / %s\n",
                       package_id, fs_error());

        if (index >= 0) return goto_start(index, &st_package);
    }
    else if (pi >= 0 && strcmp(package_get_type(pi), "course") == 0)
    {
        const char *package_id = package_get_id(pi);
        const char *name = strchr(package_id, '-');

        if (name)
        {
            STRBUF course_name = joinstr("holes-", name + 1);
            STRBUF file = joinstr(CSTR(course_name), ".txt");
            int index;

            config_set_d(CONFIG_GAME, GAME_PUTT);
            course_init();

            index = course_find(CSTR(file));

            if (index >= 0)
            {
                course_goto(index);
                return goto_state(&st_putt_party);
            }
        }
    }

    if (pi >= 0)
        log_errorf("%s: That's not the level set or course!\n", package_get_id(pi));

    return goto_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL)) ? 1 : -1;
}

/*---------------------------------------------------------------------------*/

static void main_quit(void);

struct main_loop
{
#if _WIN64
    Uint64 start_time;
    Uint64 now;
#if ENABLE_MOTIONBLUR!=0
    Uint64 motionblur_leftover;
#endif
#else
    Uint32 start_time;
    Uint32 now;
#if ENABLE_MOTIONBLUR!=0
    Uint32 motionblur_leftover;
#endif
#endif
    unsigned int done : 1;

    Sint32 powerstate_prev, powerstate_curr,
           powerstate_sec,  powerstate_pct;
};

#if _WIN64
static void step_primary_screen(Uint64 now, Uint64 dt, int allow_clear)
#else
static void step_primary_screen(Uint32 now, Uint32 dt, int allow_clear)
#endif
{
    if (0 < dt && dt < 1000)
    {
        /* Step the game state. */

        float deltaSecond = config_get_d(CONFIG_SMOOTH_FIX) ?
                            MIN(frame_smooth, dt) : MIN(100.0f, dt);

        CHECK_GAMESPEED(20, 100);
        float speedPercent = (float) accessibility_get_d(ACCESSIBILITY_SLOWDOWN) / 100;
        st_timer(MAX((0.001f * deltaSecond) * speedPercent, 0));
        hud_incomecall_timer(MAX((0.001f * dt), 0));
        audio_music_call_step(dt);

        hmd_step();
    }

    /* Render. */

    st_paint(0.001f * now, allow_clear);
}

static void step(void *data)
{
    struct main_loop *mainloop = (struct main_loop *) data;

    mainloop_ebf.iter = 0;
    int running = !mainloop_ebf.done && loop();
    mainloop_ebf.used = 0;

    if (main_loop_nowindowfocused && running)
    {
#ifndef __EMSCRIPTEN__
        audio_suspend();
#endif
        if (video_get_grab())
        {
            if (curr_state() == &st_play_ready ||
                curr_state() == &st_play_set   ||
                curr_state() == &st_play_loop  ||
                curr_state() == &st_look)
                running = goto_ball_pause(curr_state());
        }
        else if (curr_state() == &st_demo_play ||
                 curr_state() == &st_demo_look)
                 running = demo_pause_goto(1);
    }

    if (running)
    {
        mainloop->powerstate_curr = SDL_GetPowerInfo(&mainloop->powerstate_sec, &mainloop->powerstate_pct);
        
#if _WIN64
        Uint64 now = (SDL_GetTicks64() - mainloop->start_time);
        Uint64 dt  = (now - mainloop->now);
#else
        Uint32 now = (SDL_GetTicks() - mainloop->start_time);
        Uint32 dt  = (now - mainloop->now);
#endif
        
        if (mainloop->powerstate_prev != mainloop->powerstate_curr &&
            mainloop->powerstate_curr != SDL_POWERSTATE_UNKNOWN &&
            mainloop->now > 500 && dt >= 0 && dt < 1000) {
            if (mainloop->powerstate_curr == SDL_POWERSTATE_CHARGED ||
                mainloop->powerstate_curr == SDL_POWERSTATE_CHARGING)
            {
                audio_play("snd/miui_charge_10.ogg", 1.0f);
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
                EM_ASM({
                    CoreLauncher_ChargeBatteryUI_ShowUI();
                    chargebatteryui_timeout_handle = setTimeout(CoreLauncher_ChargeBatteryUI_HideUI, 3000);
                });
#endif
            }
            else if (mainloop->powerstate_curr == SDL_POWERSTATE_ON_BATTERY)
            {
                audio_play("snd/miui_disconnect_10.ogg", 1.0f);
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
                EM_ASM({ CoreLauncher_ChargeBatteryUI_HideUI(); });
#endif
            }
        }

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        if (mainloop->powerstate_curr == SDL_POWERSTATE_CHARGED ||
            mainloop->powerstate_curr == SDL_POWERSTATE_CHARGING)
            EM_ASM({ CoreLauncher_ChargeBatteryUI_UpdatePercent($0); }, mainloop->powerstate_pct);
#endif

        mainloop->powerstate_prev = mainloop->powerstate_curr;

        activity_services_step(dt);

#if ENABLE_DUALDISPLAY==1
        video_set_current();
#endif

#if ENABLE_MOTIONBLUR!=0
        if (config_get_d(CONFIG_MOTIONBLUR) && video_perf() < UPS)
        {
            /* TODO: Do we have 90 FPS? */

            int first_frame = 1;

            const float expected_dt = DT * 1000.f;
            mainloop->motionblur_leftover += config_get_d(CONFIG_SMOOTH_FIX) ?
                                             MIN(frame_smooth, dt) : MIN(100.0f, dt);

            while (mainloop->motionblur_leftover > expected_dt && running)
            {
                if (first_frame && running) {
                    mainloop_ebf.iter = 0;
                    running = !mainloop_ebf.done && loop();
                    mainloop_ebf.used = 0;
                }

                const float blur_alpha = mainloop->motionblur_leftover > expected_dt ?
                                         ((float) (expected_dt / mainloop->motionblur_leftover)) :
                                         1.0f;

                video_motionblur_alpha_set(CLAMP(0, blur_alpha, 1));

                Uint32 fixed_dt = MIN(mainloop->motionblur_leftover, expected_dt);
                
                if (running)
                    step_primary_screen(mainloop->now + (dt - mainloop->motionblur_leftover),
                                        fixed_dt, first_frame);

                mainloop->motionblur_leftover -= expected_dt;

                first_frame = 0;
            }

            if (running) {
                mainloop_ebf.iter = 0;
                running = !mainloop_ebf.done && loop();
                mainloop_ebf.used = 0;

                video_motionblur_alpha_set(1);
                
                if (running)
                    step_primary_screen(mainloop->now + (dt - mainloop->motionblur_leftover),
                                        mainloop->motionblur_leftover, 0);

                mainloop->motionblur_leftover = 0;
            }
        }
        else
        {
            video_motionblur_alpha_set(1);
#endif

            if (running)
                step_primary_screen(now, dt, 1);

#if ENABLE_MOTIONBLUR!=0
        }
#endif

        if (curr_state() == &st_null && time_state() >= 3.0f) video_clear();
        video_can_swap_window = 1;
        video_swap();

#if ENABLE_DUALDISPLAY==1
        video_dualdisplay_set_current();
        video_dualdisplay_clear();
        game_dualdisplay_draw();

        video_dualdisplay_swap();
#endif

        mainloop->now = now;

        if (main_loop_nowindowfocused && running)
            SDL_Delay(40);
        else if (config_get_d(CONFIG_NICE))
            SDL_Delay((1.0f / 60.0f) * 1000);
    }

    mainloop->done = !running;

#ifdef __EMSCRIPTEN__
    if (mainloop->done)
    {
        emscripten_cancel_main_loop();
        main_quit();

        EM_ASM({
            Neverball.quit();
        });
    }
#endif
}

#ifndef DISABLE_PANORAMA
static void panorama_snap(char *panorama_sides)
{
    char *filename = concat_string("Screenshots/shot-panorama/panorama_volcano_",
                                   panorama_sides, ".png", NULL);

    video_clear();
    back_draw_easy();
    log_printf("Creating panorama image (%s)\n", panorama_sides);
    video_snap(filename);
    video_swap();

    free(filename);
    filename = NULL;
}

static void panorama_snap_sides(void)
{
    glMatrixMode(GL_MODELVIEW);
    {
        glRotatef(0, 0, 1, 0);
        panorama_snap("north");
        glLoadIdentity();
        glRotatef(90, 0, 1, 0);
        panorama_snap("east");
        glLoadIdentity();
        glRotatef(180, 0, 1, 0);
        panorama_snap("south");
        glLoadIdentity();
        glRotatef(-90, 0, 1, 0);
        panorama_snap("west");
        glLoadIdentity();

        glRotatef(-90, 1, 0, 0);
        panorama_snap("up");
        glLoadIdentity();
        glRotatef(90, 1, 0, 0);
        panorama_snap("down");
        glLoadIdentity();
    }
}
#endif

static int main_init_checksteam(const char *filename, const char *needle) {
    fs_file handle;
    char *out_line, *c;
    int found = 0;

    if ((handle = fs_open_read(filename))) {
        while (read_line(&out_line, handle)) {
            for (c = (char *) needle; *c && *out_line; c++, out_line++)
                if (*c != *out_line)
                    break;

            if ((*c == 0) && (*out_line == ' ' || *out_line == '\0'))
                found = 1;

            if (found) break;

            if (out_line) {
                free(out_line); out_line = NULL;
            }
        }

        if (out_line) {
            free(out_line); out_line = NULL;
        }
    }

    return found;
}

static int main_init(int argc, char *argv[])
{
    GAMEDBG_SIGFUNC_PREPARE;

#if NB_STEAM_API==1
    if (!SteamAPI_Init())
    {
        log_errorf("SteamAPI_Init() failed! Steam must be running to play this game.\n");
        return 0;
    }
#endif

#if defined(__GAMECUBE__) && defined(__WII__)
    /* HACK! When run in Dolphin, argc is set to zero and argv is NULL.
     * This abomination must be corrected. */
    if (argc == 0)
    {
        static char *argv_[1];
        argv = argv_;
        argc = 1;
    }
    /* HACK! We need to make sure we have the right path when booting from the
     * network (via wiiload). */
    static char argv0[] = "/apps/neverball/boot.dol";
    argv[0] = argv0;
#endif

    if (!fs_init(argc > 0 ? argv[0] : NULL))
    {
        fprintf(stderr, "Failure to initialize file system (%s)\n",
                        fs_error());
        return 0;
    }

    srand((unsigned int) time(NULL));

    opt_init(argc, argv);

    config_paths(NULL);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
    log_init("Neverball " VERSION, "neverball.log");
#else
    log_init(TITLE, "neverball.log");
#endif
    config_log_userpath();

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    fs_mkdir("Scores");
    fs_mkdir("Replays");
#else
    make_dirs_and_migrate();
#endif

    /* Initialize SDL. */

    int sdlinit_steamui = 0;

    if (main_init_checksteam("/etc/os-release", "steamos") ||
        main_init_checksteam("/etc/machine-info", "steamdeck"))
        sdlinit_steamui = 1;

    /* HACK: SDL_SetHint must be first called prior to SDL_Init. - Ersohn Styne */

#ifdef SDL_HINT_ENABLE_SCREEN_KEYBOARD
    SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "0");
#endif

#ifdef SDL_HINT_TOUCH_MOUSE_EVENTS
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
#endif

#if defined(__EMSCRIPTEN__)
    // Uncomment, if you want to lock the keyboard element as #canvas
    //SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
#elif !defined(__NDS__) && !defined(__3DS__) && \
      !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
      !defined(__SWITCH__)
#if NEVERBALL_FAMILY_API == NEVERBALL_XBOX_FAMILY_API \
    && defined(SDL_HINT_JOYSTICK_HIDAPI_XBOX)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX, "1");
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_XBOX_360_FAMILY_API \
    && defined(SDL_HINT_JOYSTICK_HIDAPI_XBOX_360) && defined(SDL_HINT_JOYSTICK_HIDAPI_XBOX_360_PLAYER_LED)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX_360, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX_360_PLAYER_LED, "1");
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_PS_FAMILY_API
#if defined(SDL_HINT_JOYSTICK_HIDAPI_PS5) && defined(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED, "1");
#elif defined(SDL_HINT_JOYSTICK_HIDAPI_PS4)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4, "1");
#elif defined(SDL_HINT_JOYSTICK_HIDAPI_PS3)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS3, "1");
#else
#error Security compilation error: No Playstation HIDAPI specified!
#endif
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_STEAMDECK_FAMILY_API
#if defined(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, "1");
#endif
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_SWITCH_FAMILY_API
#if defined(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS)
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_SWITCH)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_SWITCH_HOME_LED)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH_HOME_LED, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_SWITCH_PLAYER_LED)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH_PLAYER_LED, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_JOY_CONS)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_JOY_CONS, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_JOYCON_HOME_LED)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_JOYCON_HOME_LED, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_VERTICAL_JOY_CONS)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_VERTICAL_JOY_CONS, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_COMBINE_JOY_CONS)
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_COMBINE_JOY_CONS, "1");
#endif
#endif
#endif

    if (sdlinit_steamui) {
#if defined(SDL_HINT_JOYSTICK_HIDAPI_STEAM)
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
#endif
#if defined(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK)
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, "1");
#endif
    }

#if !defined(__GAMECUBE__) && !defined(__WII__)
#if _cplusplus
    try {
#endif
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    if (!SDL_Init(SDL_INIT_VIDEO))
#else
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
#endif
    {
        log_errorf("Failure to initialize SDL (%s)\n", GAMEDBG_GETSTRERROR_CHOICES_SDL);
        return 0;
    }
#if _cplusplus
    } catch (const char *xS) {
        log_errorf("Failure to initialize SDL: Exception caught! (%s - %s)\n", GAMEDBG_GETSTRERROR_CHOICES_SDL, xS);
        return 0;
    } catch (...) {
        log_errorf("Failure to initialize SDL: Exception caught! (%s)\n", GAMEDBG_GETSTRERROR_CHOICES_SDL);
        return 0;
    }
#endif

#ifndef NDEBUG
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
    SDL_SetLogPriority(SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_DEBUG);
#else
    SDL_LogSetPriority(SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_DEBUG);
#endif
#endif
#endif

    /* Initialize configuration. */

    config_init();
    config_load();

    /* Force game at runtime. */

    config_set_d(CONFIG_GAME, opt_game);

    /* Force enable online mode. */

    if (opt_online)
        config_set_d(CONFIG_ONLINE, 1);

    if (!fetch_enable(config_get_d(CONFIG_ONLINE)))
    {
        if (config_online())
            fetch_packages_offline = 1;

        config_set_d(CONFIG_ONLINE, 0);
    }

    package_init();

    package_set_installed_action(handle_installed_action);

#if ENABLE_RFD==1
    /* Initialize RFD. */

    rfd_init();
    rfd_load();
#endif

#ifndef DISABLE_PANORAMA
    if (!opt_panorama)
    {
#endif
#ifndef __EMSCRIPTEN__
        /* Initialize currency units. */

        currency_init();
#endif
#if ENABLE_DEDICATED_SERVER==1
        if (opt_ipaddr)
            config_set_s(CONFIG_DEDICATED_IPADDRESS, opt_ipaddr);

        /* Initialize dedicated server. */

        if (networking_init(1))
        {
            DEDICATED_SERVER_EVENT = SDL_RegisterEvents(1);

            networking_init_dedicated_event(dispatch_networking_event,
                                            dispatch_networking_error_event);
        }
#else
        networking_init(1);
#endif
#if ENABLE_MOON_TASKLOADER!=0
        if (!initialize_moon_taskloader()) return 0;
#endif

        package_set_installed_action(handle_installed_action);
#ifndef DISABLE_PANORAMA
    }
#endif

    /* Enable joystick events. */

#if !defined(__GAMECUBE__) && !defined(__WII__)
#ifndef __EMSCRIPTEN__
    if (!joy_init()) return 0;
#endif

#if NB_HAVE_PB_BOTH==1
#if NEVERBALL_FAMILY_API == NEVERBALL_PC_FAMILY_API
    console_init_controller_type(PLATFORM_PC);
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_XBOX_FAMILY_API
    console_init_controller_type(PLATFORM_XBOX);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_XBOX_360_FAMILY_API
    console_init_controller_type(PLATFORM_XBOX);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_PS_FAMILY_API
    console_init_controller_type(PLATFORM_PS);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_STEAMDECK_FAMILY_API
    console_init_controller_type(PLATFORM_STEAMDECK);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_SWITCH_FAMILY_API || \
    defined(__SWITCH__)
    console_init_controller_type(PLATFORM_SWITCH);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_HANDSET_FAMILY_API
    console_init_controller_type(PLATFORM_HANDSET);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_WII_FAMILY_API
    console_init_controller_type(PLATFORM_WII);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_WIIU_FAMILY_API || \
    defined(__WIIU__)
    console_init_controller_type(PLATFORM_WIIU);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#if NEVERBALL_FAMILY_API == NEVERBALL_ENERGIZELAB_FAMILY_API
    console_init_controller_type(PLATFORM_ENERGIZELAB);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif
#endif
#else
    console_init_controller_type(PLATFORM_WII);
    config_set_d(CONFIG_JOYSTICK, 1);
    config_save();
#endif

    /*
     * If Steam Deck or SteamOS was detected, then Steam gamepad controller
     * will being used
     */

    if (sdlinit_steamui) {
        console_init_controller_type(PLATFORM_STEAMDECK);
        config_set_d(CONFIG_JOYSTICK, 1);
        config_save();
    }

#if NB_STEAM_API==1 || NB_EOS_SDK==1
    config_set_d(CONFIG_FPS, 0);
    config_save();
#endif

    /* Initialize accessibility. */

    accessibility_init();
#if NB_STEAM_API==0 && NB_EOS_SDK==0
    accessibility_load();
#endif

#ifndef DISABLE_PANORAMA
    if (!opt_panorama)
    {
#endif
#if NB_HAVE_PB_BOTH==1
        /* Initialize account. */

        int account_res = account_wgcl_init();

        if (account_res == 0)
        {
#if NB_STEAM_API==1
            log_errorf("Steam user is not logged in! Steam user must be logged in to play this game (SteamUser()->BLoggedOn() returned false).\n");
            return 0;
#elif NB_EOS_SDK==1
            return 0;
#endif
        }

        account_wgcl_load();

        if (server_policy_get_d(SERVER_POLICY_EDITION) > 1 &&
            account_get_d(ACCOUNT_SET_UNLOCKS) < 1)
            account_set_d(ACCOUNT_SET_UNLOCKS, 1);

        account_wgcl_save();
#endif

        /* Initialize audio. */

        audio_init();

#if ENABLE_NLS==1 || _MSC_VER
        /* Initialize localization. */

        lang_init();
#endif

        tilt_init();

        /* Start activity service. */

        activity_services_init();

#if defined(__GAMECUBE__) && defined(__WII__)
        GXRModeObj *rmode = VIDEO_GetPreferredMode(NULL);

        if (rmode == 0)
            return 0;

        rmode->viWidth = CONF_GetAspectRatio() == CONF_ASPECT_16_9 ? 854 : 640;
        rmode->viXOrigin = (VI_MAX_WIDTH_PAL - rmode->viWidth) / 2;
        VIDEO_Configure(rmode);

        config_set_d(CONFIG_WIDTH,
                     CONF_GetAspectRatio() == CONF_ASPECT_16_9 ? 854 : 640);
        config_set_d(CONFIG_HEIGHT, 480);
#endif

        if (!video_init())
            return 0;

#if ENABLE_DUALDISPLAY==1
        video_dualdisplay_init();
#endif

#ifndef DISABLE_PANORAMA
    }
    else
    {
        if (!video_mode(0, 1024, 1024)) return 0;
#if ENABLE_DUALDISPLAY==1
        !video_dualdisplay_mode(0, 1024, 1024);
#endif
    }
#endif

#if defined(__GAMECUBE__) && defined(__WII__)
    /* Initialize Wii console system callback */

    SYS_SetPowerCallback(console_power_pressed);
    SYS_SetResetCallback(console_reset_pressed);

    /* Initialize Wiimote and GameCube controller */

    PAD_Init();
    WPAD_Init();
    //WPAD_SetPowerCallback(remote_power_pressed);
    WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC_IR);
    WPAD_SetVRes(WPAD_CHAN_ALL, video.window_w, video.window_h);
#endif

    /* Material system. */

    mtrl_init();

#ifdef DEMO_QUARANTINED_MODE
    if (config_get_d(CONFIG_ACCOUNT_SAVE) > 2)
        config_set_d(CONFIG_ACCOUNT_SAVE, 2);
    if (config_get_d(CONFIG_ACCOUNT_LOAD) > 2)
        config_set_d(CONFIG_ACCOUNT_LOAD, 2);

    config_save();
#endif

    return 1;
}

static void main_quit(void)
{
    progress_stat(GAME_NONE);
    progress_exit();

    demo_replay_stop(0);
    game_client_free(NULL);
    game_server_free(NULL);
    game_proxy_clr();

    course_free();

    if (fetch_packages_offline)
        config_set_d(CONFIG_ONLINE, 1);

#ifndef DISABLE_PANORAMA
    if (!opt_panorama)
#endif
    {
#if NB_STEAM_API==0 && NB_EOS_SDK==0
        accessibility_save();
#endif
#ifdef CONFIG_INCLUDES_ACCOUNT
        account_wgcl_save();
#endif
    }

    config_save();

    /* Free loaded sets, in case of link processing. */

    campaign_quit();
    set_quit();

    /* Free everything else. */

    goto_state(&st_null);

    mtrl_quit ();
#if ENABLE_DUALDISPLAY==1
    video_dualdisplay_quit();
#endif
    video_quit();
    activity_services_quit();
    tilt_free();
#if ENABLE_NLS==1
    lang_quit();
#endif
    audio_free();

#ifdef CONFIG_INCLUDES_ACCOUNT
    account_wgcl_quit();
#endif

//#if (NEVERBALL_FAMILY_API != NEVERBALL_PC_FAMILY_API || NB_PB_WITH_XBOX==1) && \
    !defined(__GAMECUBE__) && !defined(__WII__)
#if !defined(__GAMECUBE__) && !defined(__WII__)
    joy_quit();
#endif

#ifndef DISABLE_PANORAMA
    if (!opt_panorama)
    {
#endif
#if ENABLE_MOON_TASKLOADER!=0
        moon_taskloader_quit();
#endif
#if NB_HAVE_PB_BOTH==1
        networking_quit();
#endif
#ifndef DISABLE_PANORAMA
    }
#endif

#if ENABLE_RFD==1
    rfd_quit();
#endif

#ifndef DISABLE_PANORAMA
    if (!opt_panorama)
    {
#endif
        package_quit();
        fetch_enable(0);
#ifndef DISABLE_PANORAMA
    }
#endif

    config_quit();

#if _cplusplus
    try {
#endif
        SDL_Quit();
#if _cplusplus
    } catch (...) {}
#endif

#if NB_EOS_SDK==1
    /* TODO: Add the EOS SDK shutdown! */
#endif

    log_quit();
    opt_quit();
    fs_quit();

#if NB_STEAM_API==1
    /* We're done here */
    SteamAPI_Shutdown();
#endif

#if defined(__GAMECUBE__) && defined(__WII__)
    if (handleSysShutdown)
        SYS_ResetSystem(SYS_POWEROFF, 0, 0);
    else if (handleSysReset)
        SYS_ResetSystem(SYS_RESTART, 0, 0);
    else
        SYS_ResetSystem(SYS_RETURNTOMENU, 0, 0);
#endif
}

#ifdef __cplusplus
extern "C"
#endif
int main_share(int argc, char *argv[])
{
    struct main_loop mainloop = { 0 };

#if NB_HAVE_PB_BOTH==1
    struct state *start_state = &st_intro;
#else
    struct state *start_state;

    int val = config_get_d(CONFIG_GRAPHIC_RESTORE_ID);

    if (val == -1)
        start_state = config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL);
    else
        start_state = &st_intro_restore;
#endif

#if _cplusplus
    try {
#endif
    if (!main_init(argc, argv))
        return 1;
#if _cplusplus
    } catch (...) { return 1; }
#endif

    /* Screen states. */

    start_state = config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL);

    init_state(&st_null);

#ifndef DISABLE_PANORAMA
    if (opt_panorama)
    {
        const char *path = fs_resolve(opt_panorama);
        geom_init();

        if (path)
        {
            back_init(path);

            int fov_cache = config_get_d(CONFIG_VIEW_FOV);
            config_set_d(CONFIG_VIEW_FOV, 90);

            video_set_perspective((float) config_get_d(CONFIG_VIEW_FOV), 0.1f, FAR_DIST);
            panorama_snap_sides();

            config_set_d(CONFIG_VIEW_FOV, fov_cache);
            back_free();

            log_printf("Panorama created! Placed in \"shot-panorama\"\n");
        }
        else log_errorf("File %s is not in game path\n", opt_panorama);

        geom_free();
    }
    else
#endif

    if (opt_replay &&
        fs_add_path(dir_name(opt_replay)) &&
        progress_replay(base_name(opt_replay)))
    {
        if (demo_play_goto(1))
            start_state = &st_demo_play;
    }
    else if (opt_level_multi)
    {
        if (goto_level(opt_level_multi))
            start_state = config_putt() ? &st_putt_next : &st_level;
#ifndef SKIP_END_SUPPORT
        else
            start_state = &st_end_support;
#endif
    }

#ifndef SKIP_END_SUPPORT
    main_preload(start_state, goto_end_support);
#else
    main_preload(start_state, goto_ball_intro);
#endif

    /* Run the main game loop. */

    mainloop_ebf.done = 0;

#if _WIN64 && !(NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1)
    mainloop.start_time = SDL_GetTicks64();
#else
    mainloop.start_time = SDL_GetTicks();
#endif
    mainloop.now = mainloop.start_time;

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(step, (void *) &mainloop, 0, 1);
#else
#ifndef DISABLE_PANORAMA
    while (!mainloop.done && !opt_panorama)
        step(&mainloop);
#else
    while (!mainloop.done)
        step(&mainloop);
#endif

    main_quit();
#endif

    return 0;
}

/*---------------------------------------------------------------------------*/
