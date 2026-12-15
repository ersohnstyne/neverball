/*
 * Copyright (C) 2026 Microsoft / Neverball authors / Jānis Rūcis
 *
 * PENNYBALL is  free software; you can redistribute  it and/or modify
 * it under the  terms of the GNU General  Public License as published
 * by the Free  Software Foundation; either version 2  of the License,
 * or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT  ANY  WARRANTY;  without   even  the  implied  warranty  of
 * MERCHANTABILITY or  FITNESS FOR A PARTICULAR PURPOSE.   See the GNU
 * General Public License for more details.
 */

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <string.h>

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#if NB_HAVE_PB_BOTH==1
#include "networking.h"
#include "account.h"
#include "account_wgcl.h"
#include "config_wgcl.h"
#endif

#include "state.h"
#include "base_config.h"
#include "common.h"
#include "gui.h"
#include "transition.h"
#include "vec3.h"
#include "demo.h"
#include "geom.h"
#include "hud.h"
#include "audio.h"
#include "config.h"
#include "cmd.h"
#include "demo_dir.h"
#ifndef VERSION
#include "version.h"
#endif
#include "key.h"
#include "progress.h"
#include "text.h"

#ifdef _DEBUG
#include "log.h"
#endif

#include "activity_services.h"

#include "game_common.h"
#include "game_server.h"
#include "game_client.h"
#include "game_proxy.h"

#if NB_HAVE_PB_BOTH==1
#include "game_transitions.h"
#endif

#include "st_intro.h"

#include "st_shop.h"
#include "st_title.h"
#include "st_help.h"
#include "st_demo.h"
#include "st_conf.h"
#include "st_set.h"
#include "st_name.h"
#include "st_shared.h"
#if ENABLE_FETCH
#include "st_package.h"
#endif
#include "st_play.h"
#include "../putt/st_all.h"

#if NB_HAVE_PB_BOTH==1
#include "st_wgcl.h"
#endif

#if _WIN32 || defined(__EMSCRIPTEN__)
#define TITLE_USE_DVD_BOX
#endif

#if NB_HAVE_PB_BOTH==1
#define TITLE_PAN_360_MODE
#endif

#ifdef SWITCHBALL_GUI
#define SWITCHBALL_TITLE
#define SWITCHBALL_TITLE_BTN_V2
#endif

#define TITLE_BG_DEMO_INIT(_mode, _show_ball)  \
    do {                                       \
        game_client_toggle_show_balls(1);      \
        game_client_fly(0.0f);                 \
        real_time = 0.0f; mode = _mode;        \
    } while (0)

#if defined(__WII__)
/* We're using SDL 1.2 on Wii, which has SDLKey instead of SDL_Keycode. */
typedef SDLKey SDL_Keycode;
#endif

/*---------------------------------------------------------------------------*/

#define TITLE_PROXY_CALL(_cmd_fn_enum, _cmd_fn_body) \
    do {                                             \
        union cmd cmd = { _cmd_fn_enum };            \
        _cmd_fn_body                                 \
        game_proxy_enq(&cmd);                        \
        game_client_sync(NULL);                      \
    } while (0)

static int switchball_useable(void)
{
    const SDL_Keycode k_auto = config_get_d(CONFIG_KEY_CAMERA_TOGGLE);
    const SDL_Keycode k_cam1 = config_get_d(CONFIG_KEY_CAMERA_1);
    const SDL_Keycode k_cam2 = config_get_d(CONFIG_KEY_CAMERA_2);
    const SDL_Keycode k_cam3 = config_get_d(CONFIG_KEY_CAMERA_3);
    const SDL_Keycode k_caml = config_get_d(CONFIG_KEY_CAMERA_L);
    const SDL_Keycode k_camr = config_get_d(CONFIG_KEY_CAMERA_R);

    SDL_Keycode k_arrowkey[4] = {
        config_get_d(CONFIG_KEY_FORWARD),
        config_get_d(CONFIG_KEY_LEFT),
        config_get_d(CONFIG_KEY_BACKWARD),
        config_get_d(CONFIG_KEY_RIGHT)
    };

    if (k_auto == SDLK_c && k_cam1 == SDLK_3 && k_cam2 == SDLK_1 && k_cam3 == SDLK_2 &&
        k_caml == SDLK_RIGHT && k_camr == SDLK_LEFT &&
        k_arrowkey[0] == SDLK_w && k_arrowkey[1] == SDLK_a && k_arrowkey[2] == SDLK_s && k_arrowkey[3] == SDLK_d)
        return 1;
    else if (k_auto == SDLK_c && k_cam1 == SDLK_3 && k_cam2 == SDLK_1 && k_cam3 == SDLK_2 &&
             k_caml == SDLK_d && k_camr == SDLK_a &&
             k_arrowkey[0] == SDLK_UP && k_arrowkey[1] == SDLK_LEFT && k_arrowkey[2] == SDLK_DOWN && k_arrowkey[3] == SDLK_RIGHT)
        return 1;

    /*
     * If the Switchball input preset is not detected,
     * Try it with the Neverball by default.
     */

    return 0;
}

static int title_check_balls_shown(void)
{
    const time_t time_local = time(NULL);
    struct tm output_tm;
#if _MSC_VER
    localtime_s(&output_tm, &time_local);
#else
    struct tm *p_localtime = localtime(&time_local);
    if (!p_localtime) memcpy(&output_tm, p_localtime, sizeof (output_tm));
#endif

#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
#ifndef NDEBUG
    const int ball_shown = config_cheat() ||
                           (!CHECK_ACCOUNT_BANKRUPT &&
                            (output_tm.tm_hour > 5 &&
                             output_tm.tm_hour < 22));
#else
    const int ball_shown = (!CHECK_ACCOUNT_BANKRUPT &&
                            (output_tm.tm_hour > 5 &&
                             output_tm.tm_hour < 22));
#endif
#else
    const int ball_shown = 1;
#endif

    game_client_toggle_show_balls(ball_shown);

    if (!ball_shown) demo_replay_stop(0);

    return ball_shown;
}

int load_title_background(void)
{
    const float home_pos[3] = {
        switchball_useable() ? 0.0f : -1.0f,
        7.5f,
        10.0f
    };

    game_view_set_static_cam_view(1, home_pos);

    if (switchball_useable())
    {
        if (game_client_init("gui/title/switchball-title.sol"))
        {
            if (!title_check_balls_shown()) return 1;

            TITLE_PROXY_CALL(CMD_GOAL_OPEN, {});

            game_client_fly(1.0f);

            return 1;
        }
    }
    else if (game_client_init("gui/title/title.sol"))
    {
        if (!title_check_balls_shown()) return 1;

        TITLE_PROXY_CALL(CMD_GOAL_OPEN, {});

        game_client_fly(1.0f);

        return 1;
    }

    return 0;
}

static const char *check_unlocked_demo(struct demo *raw_demo)
{
    if (!raw_demo) return NULL;

    const int limit = config_get_d(CONFIG_ACCOUNT_LOAD);
    const int max   = raw_demo->status == 3 ? 3 :
                     (raw_demo->status == 1 || raw_demo->status == 0) ? 2 :
                     (raw_demo->status == 2) ? 1 : 0;

#ifdef _DEBUG
    if (max > limit) {
        if (limit == 2) switch (raw_demo->status) {
            case 3: log_errorf("%s: Current level status exceeds level status limit!: Current: GAME_FALL; Limit: GAME_TIME\n", raw_demo->path); break;
        } else
        if (limit == 1) switch (raw_demo->status) {
            case 1: log_errorf("%s: Current level status exceeds level status limit!: Current: GAME_TIME; Limit: GAME_GOAL\n", raw_demo->path); break;
            case 3: log_errorf("%s: Current level status exceeds level status limit!: Current: GAME_FALL; Limit: GAME_GOAL\n", raw_demo->path); break;
        }
    }
#endif

    return (max <= limit) ? raw_demo->path : NULL;
}

static const char *pick_demo(Array items)
{
    /* Do not allow pick replay, if replay files are empty. */

    int total;
    if ((total = array_len(items)) < 1) return NULL;

    demo_dir_load(items, 0, total - 1);

    const int selected = rand_between(0, total - 1);
    struct demo *demo_data;

    if (!DEMO_CHECK_GET(demo_data, items, selected < total ? selected : 0))
        return NULL;

#if NB_HAVE_PB_BOTH==1
    /* Challenge only? */

    if (demo_data->mode != MODE_NORMAL
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
     && demo_data->mode != MODE_CAMPAIGN
#endif
#ifdef LEVELGROUPS_INCLUDES_ZEN
     && demo_data->mode != MODE_ZEN
#endif
        ) {
        if (server_policy_get_d(SERVER_POLICY_EDITION) == 0 ||
            !server_policy_get_d(SERVER_POLICY_PLAYMODES_ENABLED_MODE_CHALLENGE))
            return NULL;

#ifdef CONFIG_INCLUDES_ACCOUNT
        if (CHECK_ACCOUNT_BANKRUPT) return NULL;
#endif
    }

    /* Less than ten minutes? */

    if ((demo_data->timer / 6000.0f) >= 10) return NULL;
#endif

    /* OK, demo file opened, but test! */

#if defined(COVID_HIGH_RISK)
    const char *demopath = check_unlocked_demo(demo_data);
    if (demopath) return demopath;
    else
    {
        log_errorf("Replay files deleted due covid high risks!: %s",
                   demo_data->path);
        demo_is_loaded = 0;
        demo_dir_free(items);
        fs_remove(demo_data->path);
        items = NULL;
        return NULL;
    }
#else
    return check_unlocked_demo(demo_data);
#endif
}

/*---------------------------------------------------------------------------*/

enum
{
    TITLE_MODE_NONE,

    TITLE_MODE_LEVEL,      /* Pan / 360 view */
    TITLE_MODE_LEVEL_FADE,
    TITLE_MODE_DEMO,       /* Player demos */
    TITLE_MODE_DEMO_FADE,

    TITLE_MODE_MAX
};

static int   title_load_lockscreen = 1;
static int   title_lockscreen = 1;
static int   title_can_unlock = 1;

static int   title_swap_help_and_addons = 1;

static int   title_lockscreen_gamename_id;
static int   title_lockscreen_press_id;

static int   title_intro_animation;

static int   title_freeze_all;
static int   title_prequit;
static float title_demo_shiftbeforefade = 0.0f;

static float real_time = 0.0f;
static int   mode      = TITLE_MODE_NONE;

static int   builtin_demo_count = 0;
static int   builtin_demo_used = 0;
static int   builtin_demo_left_handed = 1;
static int   builtin_demo_allcoins = 0;

static Array items;

static int play_id = 0;
static int motd_id = 0;

#ifndef __EMSCRIPTEN__
static int support_exit = 1;
#endif

#define TITLE_DEMO_DIR_RESCAN(_items) \
    do {                              \
        if (_items) {                 \
            demo_dir_free(_items);    \
            _items = NULL;            \
        } _items = demo_dir_scan();   \
    } while (0)

static const char editions_common[][26] = {
    "%s Home Edition",
    "%s Professional Edition",
    "%s Enterprise Edition",
    "%s Education Edition",
    "%s Essential Edition",
    "%s Server Edition",
    "%s Datacenter Edition"
};

static const char editions_developer[][33] = {
    "%s Home Edition / %s",
    "%s Professional Edition / %s",
    "%s Enterprise Edition / %s",
    "%s Education Edition / %s",
    "%s Essential Edition / %s",
    "%s Server Edition / %s",
    "%s Datacenter Edition / %s"
};

enum
{
    TITLE_PLAY = GUI_LAST,
    TITLE_SHOP,
    TITLE_HELP,
    TITLE_DEMO,
    TITLE_CONF,
    TITLE_PACKAGES,
    TITLE_PUTT,

    TITLE_UNLOCK_FULL_GAME = 99,

    TITLE_SOCIAL = 199
};

static int edition_id;

static int title_check_playername(const char *regname)
{
    for (int i = 0; i < text_length(regname); i++)
    {
        if (regname[i] == '\\' || regname[i] == '/' || regname[i] == ':'  ||
            regname[i] == '*'  || regname[i] == '?' || regname[i] == '"'  ||
            regname[i] == '<'  || regname[i] == '>' || regname[i] == '|')
            return 0;
    }

    return text_length(regname) >= 3;
}

static int title_goto_playgame(struct state *st)
{
    return goto_playgame();
}

static void title_refresh_packages_done(void *data1, void *data2)
{
    struct fetch_done *dn = data2;

    if (dn->success)
    {
#if NB_HAVE_PB_BOTH == 1
        goto_wgcl_addons_login(0, config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL), 0);
#else
        goto_package(0, config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
#endif
    }
    else audio_play("snd/uierror.ogg", 1.0f);
}

static unsigned int title_refresh_packages(void)
{
    package_change_category(PACKAGE_CATEGORY_ALL);

    struct fetch_callback callback = {0};

    callback.data = NULL;
    callback.done = title_refresh_packages_done;

    return package_refresh(callback, set_cmp_available_packages);
}

static int title_action(int tok, int val)
{
<<<<<<< HEAD
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
    static const char cheatcode[] = "msxdev";
    static unsigned char cheatcode_hits = 0;
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
    char linkstr_cmd[MAXSTR];
#endif
=======
    static const char cheatcode[] = "xyzzy";
    static unsigned char cheatcode_hits = 0;
>>>>>>> 201c506b5c35ed8697c332d8424fb171f261a4a9

#if NB_HAVE_PB_BOTH==1
    const char title_social_url[3][MAXSTR] = {
        "https://gitea.stynegame.de/Neverball",
        "https://github.com/Neverball",
        "https://discord.gg/qnJR263Hm2/",
    };
#else
    const char title_social_url[2][MAXSTR] = {
        "https://github.com/Neverball",
        "https://discord.gg/HhMfr4N6H6/",
    };
#endif

    KEYBOARD_GAMEMENU_ACTION(9999);

    switch (tok)
    {

        case GUI_BACK:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            if (support_exit)
#endif
            {
                title_prequit = 1;

                /* bye! */

<<<<<<< HEAD
                return 0;
            }
#endif
            break;

        case TITLE_SOCIAL:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifdef __EMSCRIPTEN__
            EM_ASM({ window.open(UTF8ToString($0), "_blank");}, title_social_url[val]);
#else
#if _WIN32
            SAFECPY(linkstr_cmd, "explorer ");
#elif defined(__APPLE__)
            SAFECPY(linkstr_cmd, "open ");
#elif defined(__linux__)
            SAFECPY(linkstr_cmd, "x-www-browser ");
#endif

            SAFECAT(linkstr_cmd, title_social_url[val]);

            system(linkstr_cmd);
#endif
#endif
            break;

        case TITLE_PLAY:
#if NB_HAVE_PB_BOTH==1
#ifdef __EMSCRIPTEN__
            account_wgcl_autokick_state_prepare(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
            if (EM_ASM_INT({ return navigator.onLine ? 1 : 0; }))
                return goto_playgame();
#else
            if (server_policy_get_d(SERVER_POLICY_EDITION) == 0 &&
                !account_wgcl_name_read_only())
                return goto_wgcl_login(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL), 0, 0, title_goto_playgame);
#endif
#endif

            return title_check_playername(config_get_s(CONFIG_PLAYER)) ?
                                          goto_playgame() : goto_playgame_register();
            break;

#ifdef CONFIG_INCLUDES_ACCOUNT
        case TITLE_SHOP:
#ifdef __EMSCRIPTEN__
            account_wgcl_autokick_state_prepare(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
#endif
            return goto_shop(curr_state(), 0);
            break;
#endif
        case TITLE_HELP: return goto_state(&st_help); break;
        case TITLE_DEMO: return goto_state(&st_demo); break;
        case TITLE_CONF:
            game_fade(+4.0);
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_WGCL_GAME_OPTIONS)
            WGCL_InitGameOptions(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
            return goto_state(&st_null);
#else
            return goto_conf(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL), 0, 0);
#endif
            break;
#if ENABLE_FETCH
        case TITLE_PACKAGES: return title_refresh_packages(); break;
#endif
        case TITLE_PUTT:
            //hud_free();
            //transition_quit();
            //gui_free();
            config_set_d(CONFIG_GAME, GAME_PUTT);
            //gui_init();
            //transition_init();
            return goto_state(&st_putt_title);
            break;
#if NB_HAVE_PB_BOTH!=1
        case TITLE_UNLOCK_FULL_GAME:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if defined(__EMSCRIPTEN__)
            EM_ASM({ window.open("https://pennyball.stynegame.de/", "_blank"); });
#elif _WIN32
            SAFECPY(linkstr_cmd, "start msedge https://pennyball.stynegame.de/");
#elif defined(__APPLE__)
            SAFECPY(linkstr_cmd, "open https://pennyball.stynegame.de/");
#elif defined(__linux__)
            SAFECPY(linkstr_cmd, "x-www-browser https://pennyball.stynegame.de/");
#endif
=======
        if ((char) val == cheatcode[cheatcode_hits])
            cheatcode_hits++;
        else
            cheatcode_hits = 0u;

        if (cheatcode_hits >= MAXSTRLEN(cheatcode))
        {
            config_set_cheat();
            /*
             * Translators: ‘menu^’ is not displayed to users but is a
             * contextual prefix so that if the same string appears in a
             * different context but should be translated differently there,
             * they can have separate translations even though the source
             * string is equivalent.  If no translation is available, the
             * prefix is removed.
             *
             * Please remove contextual prefixes like ‘menu^’ from the output
             * translation strings.
             */
            gui_set_label(play_id, gt_prefix("menu^Cheat"));
            gui_pulse(play_id, 1.2f);
        }
        else if (config_cheat())
        {
            config_clr_cheat();
            gui_set_label(play_id, gt_prefix("menu^Play"));
            gui_pulse(play_id, 1.2f);
        }
>>>>>>> 201c506b5c35ed8697c332d8424fb171f261a4a9

            system(linkstr_cmd);
#endif
            break;
#endif
#ifndef __EMSCRIPTEN__
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
        case GUI_CHAR:

            if ((char) val == cheatcode[cheatcode_hits])
                cheatcode_hits++;
            else
                cheatcode_hits = 0u;

            /* Developer or Public */
            char os_env[MAXSTR], dev_env[MAXSTR];
#if  PENNYBALL_FAMILY_API != PENNYBALL_PC_FAMILY_API || !defined(TITLE_USE_DVD_BOX)
#if ENABLE_HMD
            sprintf(dev_env, _(editions_developer[EDITION_CURRENT]),
                             "OpenHMD", _("Developer Mode"));
            sprintf(os_env, _(editions_common[EDITION_CURRENT]), "OpenHMD");
#elif defined(COMMUNITY_EDITION)
            sprintf(dev_env, _("%s Edition / %s"),
                             _("Community"), _("Developer Mode"));
            sprintf(os_env, _("%s Edition"), _("Community"));
#else
            if (current_platform == PLATFORM_PC)
            {
#if defined(__linux__)
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_CINMAMON, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_CINMAMON);
#else
                sprintf(dev_env, _(editions_developer[EDITION_CURRENT]),
                                 TITLE_PLATFORM_WINDOWS, _("Developer Mode"));
                sprintf(os_env, _(editions_common[EDITION_CURRENT]),
                                TITLE_PLATFORM_WINDOWS);
#endif
            }
            else if (current_platform == PLATFORM_ENERGIZELAB)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_ENERGIZELAB, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_ENERGIZELAB);
            }
            else if (current_platform == PLATFORM_XBOX)
            {
#if PENNYBALL_FAMILY_API == PENNYBALL_XBOX_360_FAMILY_API
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_XBOX_360, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_XBOX_360);
#else
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_XBOX_ONE, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_XBOX_ONE);
#endif
            }
            else if (current_platform == PLATFORM_PS)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_PS, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_PS);
            }
            else if (current_platform == PLATFORM_STEAMDECK)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_STEAMDECK, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_STEAMDECK);
            }
            else if (current_platform == PLATFORM_SWITCH)
            {
                sprintf(dev_env, _("%s Edition / %s"), TITLE_PLATFORM_SWITCH2, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_SWITCH2);
            }
            else if (current_platform == PLATFORM_WII)
            {
                sprintf(dev_env, _("%s Edition / %s"), TITLE_PLATFORM_WII, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_WII);
            }
            else if (current_platform == PLATFORM_WIIU)
            {
                sprintf(dev_env, _("%s Edition / %s"), TITLE_PLATFORM_WIIU, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_WIIU);
            }
#endif

#if ENABLE_RFD==1
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(dev_env, sizeof (dev_env), _("RFD Edition / %s"),
                                       _("Developer Mode"));
            sprintf_s(os_env, sizeof (os_env), _("Recipes for Disaster Edition"));
#else
            sprintf(dev_env, _("RFD Edition / %s"), _("Developer Mode"));
            sprintf(os_env, _("Recipes for Disaster Edition"));
#endif
#endif

#elif NB_HAVE_PB_BOTH==1
            if (server_policy_get_d(SERVER_POLICY_EDITION) == 10002)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Datacenter / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Datacenter Edition"));
#else
                sprintf(dev_env, _("Server Datacenter / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Datacenter Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 10001)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Standard / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Standard Edition"));
#else
                sprintf(dev_env, _("Server Standard / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Standard Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 10000)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Essential / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Essential Edition"));
#else
                sprintf(dev_env, _("Server Essential / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Essential Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 3)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Edu Edition / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Edu Edition"));
#else
                sprintf(dev_env, _("Edu Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Edu Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 2)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Enterprise Edition / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Enterprise Edition"));
#else
                sprintf(dev_env, _("Enterprise Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Enterprise Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 1)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Pro Edition / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Pro Edition"));
#else
                sprintf(dev_env, _("Pro Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Pro Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 0)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Home Edition / %s"),
                                           _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Home Edition"));
#else
                sprintf(dev_env, _("Home Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Home Edition"));
#endif
            }
#endif

#if ENABLE_RFD==1
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(dev_env, sizeof (dev_env), _("RFD Edition / %s"),
                     _("Developer Mode"));
            sprintf_s(os_env, sizeof (os_env), _("Recipes for Disaster Edition"));
#else
            sprintf(dev_env, _("RFD Edition / %s"), _("Developer Mode"));
            sprintf(os_env, _("Recipes for Disaster Edition"));
#endif
#endif

#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
            if (cheatcode_hits >= MAXSTRLEN(cheatcode))
            {
                title_check_balls_shown();
                config_set_cheat();
                /*
                 * Translators: ‘menu^’ is not displayed to users but is a
                 * contextual prefix so that if the same string appears in a
                 * different context but should be translated differently there,
                 * they can have separate translations even though the source
                 * string is equivalent.  If no translation is available, the
                 * prefix is removed.
                 *
                 * Please remove contextual prefixes like ‘menu^’ from the output
                 * translation strings.
                 */
                gui_set_label(play_id, gt_prefix("menu^Cheat"));
                gui_pulse(play_id, 1.2f);
                if (!video_get_hatsune_miku() && !glext_get_hatsune_miku() && edition_id)
                    gui_set_label(edition_id, dev_env);
            }
            else if (config_cheat())
            {
                if (config_get_d(CONFIG_ACCOUNT_SAVE) > 2)
                    config_set_d(CONFIG_ACCOUNT_SAVE, 2);
                if (config_get_d(CONFIG_ACCOUNT_LOAD) > 2)
                    config_set_d(CONFIG_ACCOUNT_LOAD, 2);

                glSetWireframe_(0);
                config_clr_cheat();
                title_check_balls_shown();
                gui_set_label(play_id, gt_prefix("menu^Play"));
                gui_pulse(play_id, 1.2f);
                if (!video_get_hatsune_miku() && !glext_get_hatsune_miku() && edition_id)
                    gui_set_label(edition_id, os_env);
            }
#endif
            break;
#endif
#endif
    }

    return 1;
}

static int title_splash_count;

/*
 * This variable name will be redirected to title_splash_count for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `title_splash_count` to `title_motd_count`.
 */
#define title_motd_count title_splash_count

static const char *pick_splash_text(void)
{
    title_splash_count = 0;

    static const char *const splash_texts[] = {
#if NB_HAVE_PB_BOTH==1
        // Minecraft Java 26.3
        N_("As seen on TV!"),
        N_("Awesome!"),
        N_("100% pure!"),
        N_("May contain nuts!"),
        N_("More polygons!"),
        N_("Moderately attractive!"),
        N_("Limited edition!"),
        N_("Flashing letters!"),
        N_("It's here!"),
        N_("Best in class!"),
        N_("It's finished!"),
        N_("Kind of dragon free!"),
        N_("Excitement!"),
        N_("More than 500 sold!"),
        N_("One of a kind!"),
        N_("Heaps of hits on YouTube!"),
        N_("Indev!"),
        N_("Spiders everywhere!"),
        N_("Check it out!"),
        N_("Holy cow, man!"),
        N_("It's a game!"),
        N_("Made in Sweden!"),
        N_("Uses LWJGL!"),
        N_("Reticulating splines!"),
        N_("Minecraft!"),
        N_("Yaaay!"),
        N_("Singleplayer!"),
        N_("Keyboard compatible!"),
        N_("Ingots!"),
        N_("Exploding creepers!"),
        N_("That's no moon!"),
        N_("l33t!"),
        N_("Create!"),
        N_("Survive!"),
        N_("Dungeon!"),
        N_("Exclusive!"),
        N_("The bee's knees!"),
        N_("Closed source!"),
        N_("Classy!"),
        N_("Wow!"),
        N_("Not on steam!"),
        N_("Oh man!"),
        N_("Awesome community!"),
        N_("Pixels!"),
        N_("Teetsuuuuoooo!"),
        N_("Kaaneeeedaaaa!"),
        N_("Now with difficulty!"),
        N_("Enhanced!"),
        N_("90% bug free!"),
        N_("Pretty!"),
        N_("12 herbs and spices!"),
        N_("Fat free!"),
        N_("Absolutely no memes!"),
        N_("Free dental!"),
        N_("Ask your doctor!"),
        N_("Cloud computing!"),
        N_("Legal in Finland!"),
        N_("Hard to label!"),
        N_("Technically good!"),
        N_("Bringing home the bacon!"),
        N_("Indie!"),
        N_("GOTY!"),
        N_("Ceci n'est pas une title screen!"),
        N_("Euclidian!"),
        N_("Now in 3D!"),
        N_("Inspirational!"),
        N_("Herregud!"),
        N_("Complex cellular automata!"),
        N_("Yes, sir!"),
        N_("Played by cowboys!"),
        N_("Now on OpenGL 3.3 core profile!"),
        N_("Now on Vulkan 1.2!"),
        N_("Thousands of colors!"),
        N_("Try it!"),
        N_("Age of Wonders is better!"),
        N_("Try the mushroom stew!"),
        N_("Sensational!"),
        N_("Hot tamale, hot hot tamale!"),
        N_("Play him off, keyboard cat!"),
        N_("Guaranteed!"),
        N_("Macroscopic!"),
        N_("Bring it on!"),
        N_("Random splash!"),
        N_("Call your mother!"),
        N_("Monster infighting!"),
        N_("Loved by millions!"),
        N_("Ultimate edition!"),
        N_("Freaky!"),
        N_("You've got a brand new key!"),
        N_("Water proof!"),
        N_("Uninflammable!"),
        N_("Whoa, dude!"),
        N_("All inclusive!"),
        N_("Tell your friends!"),
        N_("NP is not in P!"),
        N_("Music by C418!"),
        N_("Livestreamed!"),
        N_("Haunted!"),
        N_("Polynomial!"),
        N_("Terrestrial!"),
        N_("All is full of love!"),
        N_("Full of stars!"),
        N_("Scientific!"),
        N_("Not as cool as Spock!"),
        N_("Collaborate and listen!"),
        N_("Never dig down!"),
        N_("Take frequent breaks!"),
        N_("Not linear!"),
        N_("Han shot first!"),
        N_("Nice to meet you!"),
        N_("Buckets of lava!"),
        N_("Ride the pig!"),
        N_("Larger than Earth!"),
        N_("sqrt(-1) love you!"),
        N_("Phobos anomaly!"),
        N_("Punching wood!"),
        N_("Falling off cliffs!"),
        N_("1% sugar!"),
        N_("150% hyperbole!"),
        N_("Synecdoche!"),
        N_("Let's danec!"),
        N_("Seecret Friday update!"),
        N_("Reference implementation!"),
        N_("Kiss the sky!"),
        N_("20 GOTO 10!"),
        N_("Verlet integration!"),
        N_("Peter Griffin!"),
        N_("Do not distribute!"),
        N_("Cogito ergo sum!"),
        N_("4815162342 lines of code!"),
        N_("A skeleton popped out!"),
        N_("The sum of its parts!"),
        N_("BTAF used to be good!"),
        N_("I miss ADOM!"),
        N_("umop-apisdn!"),
        N_("OICU812!"),
        N_("Bring me Ray Cokes!"),
        N_("Finger-licking!"),
        N_("Thematic!"),
        N_("Pneumatic!"),
        N_("Sublime!"),
        N_("Octagonal!"),
        N_("Une baguette!"),
        N_("Gargamel plays it!"),
        N_("Rita is the new top dog!"),
        N_("SWM forever!"),
        N_("Representing Edsbyn!"),
        N_("Matt Damon!"),
        N_("Supercalifragilisticexpialidocious!"),
        N_("Consummate V's!"),
        N_("Cow Tools!"),
        N_("Double buffered!"),
        N_("Fan fiction!"),
        N_("Flaxkikare!"),
        N_("Jason! Jason! Jason!"),
        N_("Hotter than the sun!"),
        N_("Internet enabled!"),
        N_("Autonomous!"),
        N_("Engage!"),
        N_("Fantasy!"),
        N_("DRR! DRR! DRR!"),
        N_("Kick it root down!"),
        N_("Regional resources!"),
        N_("Woo, facepunch!"),
        N_("Woo, somethingawful!"),
        N_("Woo, tigsource!"),
        N_("Woo, worldofminecraft!"),
        N_("Woo, reddit!"),
        N_("Woo, 2pp!"),
        N_("Google anlyticsed!"),
        N_("Now supports åäö!"),
        N_("Give us Gordon!"),
        N_("Tip your waiter!"),
        N_("Very fun!"),
        N_("12345 is a bad password!"),
        N_("Vote for net neutrality!"),
        N_("Lives in a pineapple under the sea!"),
        N_("MAP11 has two names!"),
        N_("Omnipotent!"),
        N_("Gasp!"),
        N_("...!"),
        N_("Bees, bees, bees, bees!"),
        N_("Jag känner en bot!"),
        N_("This text is hard to read if you play the game at the default resolution, but at 1080p it's fine!"),
        N_("Haha, LOL!"),
        N_("Hampsterdance!"),
        N_("Menger sponge!"),
        N_("idspispopd!"),
        N_("Eple (original edit)!"),
        N_("So fresh, so clean!"),
        N_("Slow acting portals!"),
        N_("Try the Nether!"),
        N_("Don't look directly at the bugs!"),
        N_("Oh, ok, Pigmen!"),
        N_("Finally with ladders!"),
        N_("Scary!"),
        N_("Play Minecraft, Watch Topgear, Get Pig!"),
        N_("Twittered about!"),
        N_("Jump up, jump up, and get down!"),
        N_("Joel is neat!"),
        N_("A riddle, wrapped in a mystery!"),
        N_("This parrot is no more! It has ceased to be!"),
        N_("Welcome to your Doom!"),
        N_("Stay a while, stay forever!"),
        N_("Stay a while and listen!"),
        N_("Treatment for your rash!"),
        N_("\"Autological\" is!"),
        N_("Information wants to be free!"),
        N_("\"Almost never\" is an interesting concept!"),
        N_("Lots of truthiness!"),
        N_("The creeper is a spy!"),
        N_("Turing complete!"),
        N_("It's groundbreaking!"),
        N_("Let our battle's begin!"),
        N_("The sky is the limit!"),
        N_("Jeb has amazing hair!"),
        N_("Ryan also has amazing hair!"),
        N_("Casual gaming!"),
        N_("Undefeated!"),
        N_("Kinda like Lemmings!"),
        N_("Follow the train, CJ!"),
        N_("Leveraging synergy!"),
        N_("This message will never appear on the splash screen, isn't that weird?"),
        N_("DungeonQuest is unfair!"),
        N_("90210!"),
        N_("Check out the far lands!"),
        N_("Tyrion would love it!"),
        N_("Also try VVVVVV!"),
        N_("Also try Super Meat Boy!"),
        N_("Also try Terraria!"),
        N_("Also try Mount And Blade!"),
        N_("Also try Project Zomboid!"),
        N_("Also try World of Goo!"),
        N_("Also try Limbo!"),
        N_("Also try Pixeljunk Shooter!"),
        N_("Also try Braid!"),
        N_("That's super!"),
        N_("Bread is pain!"),
        N_("Read more books!"),
        N_("Khaaaaaaaaan!"),
        N_("Less addictive than TV Tropes!"),
        N_("More addictive than lemonade!"),
        N_("Bigger than a bread box!"),
        N_("Millions of peaches!"),
        N_("Fnord!"),
        N_("This is my true form!"),
        N_("Don't bother with the clones!"),
        N_("Pumpkinhead!"),
        N_("Made by Jeb!"),
        N_("Has an ending!"),
        N_("Finally complete!"),
        N_("Feature packed!"),
        N_("Boots with the fur!"),
        N_("Stop, hammertime!"),
        N_("Testificates!"),
        N_("Conventional!"),
        N_("Homeomorphic to a 3-sphere!"),
        N_("Doesn't avoid double negatives!"),
        N_("Place ALL the blocks!"),
        N_("Does barrel rolls!"),
        N_("Meeting expectations!"),
        N_("PC gaming since 1873!"),
        N_("Ghoughpteighbteau tchoghs!"),
        N_("Déjà vu!"),
        N_("Déjà vu!"),
        N_("Got your nose!"),
        N_("Haley loves Elan!"),
        N_("Afraid of the big, black bat!"),
        N_("Doesn't use the U-word!"),
        N_("Child's play!"),
        N_("See you next Friday or so!"),
        N_("From the streets of Södermalm!"),
        N_("150 bpm for 400000 minutes!"),
        N_("Technologic!"),
        N_("Funk soul brother!"),
        N_("Pumpakungen!"),
        //N_("日本ハロー！"),
        //N_("한국 안녕하세요!"),
        N_("Helo Cymru!"),
        N_("Cześć Polsko!"),
        //N_("你好中国！"),
        N_("Γεια σου Ελλάδα!"),
        N_("My life for Aiur!"),
        N_("Lennart lennart = new Lennart();"),
        N_("I see your vocabulary has improved!"),
        N_("Who put it there?"),
        N_("You can't explain that!"),
        N_("if not ok then return end"),
        N_("Colormatic"),
        N_("FUNKY LOL"),
        N_("Big Pointy Teeth!"),
        N_("Bekarton guards the gate!"),
        N_("Mmmph, mmph!"),
        N_("Don't feed avocados to parrots!"),
        N_("Swords for everyone!"),
        N_("Plz reply to my tweet!"),
        N_(".party()!"),
        N_("Take her pillow!"),
        N_("Put that cookie down!"),
        N_("Pretty scary!"),
        N_("I have a suggestion."),
        N_("Now with extra hugs!"),
        N_("Java 16 + 1 + 4 * 2 = 25!"),
        N_("Woah."),
        N_("HURNERJSGER?"),
        N_("What's up, Doc?"),
        N_("Now contains 32 random daily cats!"),
        N_("That's Numberwang!"),
        N_("pls rt"),
        N_("Do you want to join my server?"),
        N_("Put a little fence around it!"),
        N_("Throw a blanket over it!"),
        N_("One day, somewhere in the future, my work will be quoted!"),
        N_("Now with additional stuff!"),
        N_("Extra things!"),
        N_("Yay, puppies for everyone!"),
        N_("So sweet, like a nice bon bon!"),
        N_("Very influential in its circle!"),
        N_("Now With Multiplayer!"),
        N_("Rise from your grave!"),
        N_("Warning! A huge battleship \"STEVE\" is approaching fast!"),
        N_("Blue warrior shot the food!"),
        N_("Run, coward! I hunger!"),
        N_("Flavor with no seasoning!"),
        N_("Strange, but not a stranger!"),
        N_("Tougher than diamonds, rich like cream!"),
        N_("It swings, it jives!"),
        N_("Cruising streets for gold!"),
        N_("Take an eggbeater and beat it against a skillet!"),
        N_("Make me a table, a funky table!"),
        N_("Take the elevator to the mezzanine!"),
        N_("Stop being reasonable, this is the Internet!"),
        N_("/give @a hugs 64"),
        N_("This is good for Realms."),
        N_("Any computer is a laptop if you're brave enough!"),
        N_("Do it all, everything!"),
        N_("Where there is not light, there can spider!"),
        N_("GNU Terry Pratchett"),
        N_("More Digital!"),
        N_("doot doot"),
        N_("Falling with style!"),
        N_("There's no stopping the Trollmaso"),
        N_("Throw yourself at the ground and miss"),
        N_("Rule #1: it's never my fault"),
        N_("Replaced molten cheese with blood?"),
        N_("Absolutely fixed relatively broken coordinates"),
        N_("Boats FTW"),
        N_("Javalicious edition"),
        N_("Should not be played while driving"),
        N_("You're going too fast!"),
        N_("Don't feed chocolate to parrots!"),
        N_("The true meaning of covfefe"),
        N_("An illusion! What are you hiding?"),
        N_("Something's not quite right..."),
        N_("Thank you for the fish!"),
        N_("All rumors are true!"),
        N_("Truly gone fishing!"),
        N_("Rainbow turtle?"),
        N_("Something funny!"),
        N_("I need more context."),
        N_("Ahhhhhh!"),
        N_("Don't worry, be happy!"),
        N_("Water bottle!"),
        N_("What's the question?"),
        N_("Plant a tree!"),
        N_("Go to the dentist!"),
        N_("What do you expect?"),
        N_("Look mum, I'm in a splash!"),
        N_("It came from space."),
        N_("Awesome game design right there!"),
        N_("Ph1lza had a good run!"),
        N_("15 years of Mining and Crafting!"),
        N_("Ping the human!"),
        N_("In case it isn't obvious, foxes aren't players."),
        N_("Buzzy Bees!"),
        N_("Minecraft Java Edition presents: Disgusting Bugs"),
        N_("Wash your hands!"),
        N_("Soap and water!"),
        N_("Support local businesses!"),
        N_("Stay home and play games!"),
        N_("Stay safe!"),
        N_("Stay strong!"),
        N_("Cough or sneeze into your elbow!"),
        N_("Don't touch your face!"),
        N_("Support elderly relatives and friends!"),
        N_("Prepare, but don't hoard!"),
        N_("Gamers unite – separately in your own homes!"),
        N_("Save the world – stay inside!"),
        N_("Shop for your elders!"),
        N_("Hang out with your friends online!"),
        N_("Honey, I grew the bees!"),
        N_("Find your claw!"),
        N_("Everybody do the Leif!"),
        N_("<3 Max & 99 & Ducky!"),
        N_("Bushy eyebrows!"),
        N_("Edit is a name!"),
        N_("From free range developers!"),
        N_("Music by Lena Raine!"),
        N_("Aww man!"),
        N_("#minecraftfarms"),
        N_("And my pickaxe!"),
        N_("Envision! Create! Share!"),
        N_("Fabulous graphics!"),
        N_("Also try Minecraft Dungeons!"),
        N_("Vanilla!"),
        N_("May contain traces of citrus!"),
        N_("Zoglin!?"),
        N_("Black lives matter!"),
        N_("Be anti-racist!"),
        N_("Learn about allyship!"),
        N_("Speak OUT against injustice and UP for equality!"),
        N_("Amplify and listen to BIPOC voices!"),
        N_("Educate your friends on anti-racism!"),
        N_("Support the BIPOC community and creators!"),
        N_("Stand up for equality in your community!"),
        N_("[this splash text is now available]"),
        N_("Contains simulated goats!"),
        N_("Home-made!"),
        N_("There's <<a cat on ,my keyboard!~"),
        N_("The cutest predator you'll ever meet!"),
        N_("Now you are thinking with pistons!"),
        N_("Get to the coppah!"),
        N_("Board game version also available!"),
        N_("Honey, I waxed the copper!"),
        N_("Plant-based light sources!"),
        N_("Made by \"real\" people!"),
        N_("Shriek like a Sculk Shrieker!"),
        N_("Who let the frogs out?"),
        N_("RIBBIT!"),
        N_("Croak team!"),
        N_("Nooooooooooooo!"),
        N_("Flower forest TM perfume"),
        N_("Hat Fridays!"),
        N_("Technoblade never dies!"),
        N_("You are valid!"),
        N_("I'm glad you're here!"),
        N_("You are welcome here!"),
        N_("Your gender is valid!"),
        N_("Contains infinite genders!"),
        N_("Made with lave!"),
        N_("This sand is sus"),
        N_("Remember to brush your... ...teeth"),
        N_("Has working bookshelves!"),
        N_("Sniff sniff..."),
        N_("Place hanging sign here"),
        N_("Joule is neat too!"),
        N_("Music by Aaron Cherof!"),
        N_("Music by Kumi Tanioka!"),
        N_("Music by Amos Roddy!"),
        N_("Flint and Steel!"),
        N_("Chicken Jockey!"),
        N_("One does not simply walk to the Far Lands"),
        N_("Music by Hyper Potions!"),
        N_("Music by fingerspit!"),
#endif
        N_("Leading the fight against thwomps since 2003"),
        N_("Over 1,000,000 fallouts... and counting"),
        N_("Fallout 995,996,997,998,999, ***NUMERIC OVERFLOW***"),
        N_("Not compatible with Minecraft"),
        N_("Super Not-So-Empty Ball"),
        N_("The monkeys ran away."),
    };

    title_splash_count = ARRAYSIZE(splash_texts);

    static int idx = -1;

    if (idx < 0)
        idx = rand_between(0, title_splash_count - 1);

    return splash_texts[idx];
}

/*
 * This function name will be redirected to pick_splash_text for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `pick_splash_text` to `pick_motd_text`.
 */
#define pick_motd_text pick_splash_text

static int show_splash_text(void)
{
    return 1;
}

/*
 * This function name will be redirected to show_splash_text for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `show_splash_text` to `show_motd_text`.
 */
#define show_motd_text show_splash_text

static const float SPLASH_DELAY = 2.4f;
static const float SPLASH_TIME = 2.4f;

/*
 * This variable name will be redirected to SPLASH_DELAY for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `SPLASH_DELAY` to `MOTD_DELAY`.
 */
#define MOTD_DELAY SPLASH_DELAY

/*
 * This variable name will be redirected to SPLASH_TIME for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `SPLASH_TIME` to `MOTD_TIME`.
 */
#define MOTD_TIME SPLASH_TIME

static int title_gui_wgcl_version_enabled;

int title_check_wgcl(void)
{
    if (title_lockscreen) return 0;

    title_gui_wgcl_version_enabled = 0;

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    /* HACK: Faster way! - Ersohn Styne */
    TITLE_DEMO_DIR_RESCAN(items);

    const int demo_count = array_len(items);

    demo_dir_free(items);
    items = NULL;

    const int wgcl_gui_done = EM_ASM_INT({
        var _wgclgame_mainmenu_created = false;
        try {
            wgclgame_hud_gamemenu_ringpad_replaycount            = $0;
            wgclgame_hud_gamemenu_ringpad_mainmenu_havepremium   = $1 >= 0;
            wgclgame_hud_gamemenu_ringpad_mainmenu_shopavailable = $1 >= 0 && $2 != 0;
            CoreLauncher_WGCLGame_MainMenu_Screenstate_InitMainMenu(wgclgame_hud_gamemenu_ringpad_mainmenu_havepremium, wgclgame_hud_gamemenu_ringpad_mainmenu_shopavailable, wgclgame_hud_gamemenu_ringpad_replaycount > 0);
            _wgclgame_mainmenu_created = true;
        } catch (e) {}

        return _wgclgame_mainmenu_created ? 1 : 0;
    }, demo_count, server_policy_get_d(SERVER_POLICY_EDITION), server_policy_get_d(SERVER_POLICY_SHOP_ENABLED));

    return (title_gui_wgcl_version_enabled = wgcl_gui_done);
#else
    /* No WGCL website available. */

    return 0;
#endif
}

static int title_gui_wgcl(void)
{
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    video_hide_cursor();
#endif
    return 0;
}

static void title_play_narrator_welcome(void)
{
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    /* FIXME: WGCL Narrator can do it! */

    EM_ASM({
        if (Neverball.gamecore_geolocation_checkisjapan() || navigator.language.startsWith("ja") || navigator.language.startsWith("jp") || gameoptions_debug_locale_japanese) {
            if ($0 == 1 || (tmp_online_session_data != undefined && tmp_online_session_data != null))
                 CoreLauncherOptions_GameOptions_PlayNarratorAudio("ja-JP/corelauncher_narrator_title_welcomeback.mp3");
            else CoreLauncherOptions_GameOptions_PlayNarratorAudio("ja-JP/corelauncher_narrator_title_welcome.mp3");
        }
    }, account_exists());
#endif
}

static int vbuttons_id;

#ifdef CONFIG_INCLUDES_ACCOUNT
static int title_check_shopavailable(void)
{
    const int shop_enabled        = server_policy_get_d(SERVER_POLICY_SHOP_ENABLED);
    const int shop_nolocalaccount = server_policy_get_d(SERVER_POLICY_EDITION) == 0 && !account_wgcl_name_read_only();

    return shop_enabled && !shop_nolocalaccount;
}
#endif

static int title_gui(void)
{
    int root_id, id, jd;

    vbuttons_id = 0;
    play_id     = 0;

    if (title_lockscreen) video_hide_cursor(); else video_show_cursor();

    /* Build the title GUI. */

    if ((root_id = gui_root()))
    {
        if ((id = gui_vstack(root_id)))
        {
#ifdef SWITCHBALL_TITLE_BTN_V2
            if (!title_lockscreen) gui_space(id);
#endif

            char os_env[MAXSTR], dev_env[MAXSTR];
#if NB_HAVE_PB_BOTH==1 && \
    (PENNYBALL_FAMILY_API != PENNYBALL_PC_FAMILY_API || !defined(TITLE_USE_DVD_BOX))
#ifndef __EMSCRIPTEN__
#if ENABLE_HMD
            sprintf(dev_env, _(editions_developer[EDITION_CURRENT]),
                    "OpenHMD", _("Developer Mode"));
            sprintf(os_env, _(editions_common[EDITION_CURRENT]), "OpenHMD");
#elif defined(COMMUNITY_EDITION)
            sprintf(dev_env, _("%s Edition / %s"), _("Community"),
                    _("Developer Mode"));
            sprintf(os_env, _("%s Edition"), _("Community"));
#else
            if (current_platform == PLATFORM_PC)
            {
#if defined(__linux__)
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_CINMAMON, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_CINMAMON);
#else
                sprintf(dev_env, _(editions_developer[EDITION_CURRENT]),
                        TITLE_PLATFORM_WINDOWS, _("Developer Mode"));
                sprintf(os_env, _(editions_common[EDITION_CURRENT]), TITLE_PLATFORM_WINDOWS);
#endif
            }
            else if (current_platform == PLATFORM_ENERGIZELAB)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                                 TITLE_PLATFORM_ENERGIZELAB, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"),
                                TITLE_PLATFORM_ENERGIZELAB);
            }
            else if (current_platform == PLATFORM_XBOX)
            {
#if PENNYBALL_FAMILY_API == PENNYBALL_XBOX_360_FAMILY_API
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_XBOX_360, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_XBOX_360);
#else
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_XBOX_ONE, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_XBOX_ONE);
#endif
            }
            else if (current_platform == PLATFORM_PS)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_PS, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_PS);
            }
            else if (current_platform == PLATFORM_STEAMDECK)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_STEAMDECK, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_STEAMDECK);
            }
            else if (current_platform == PLATFORM_SWITCH)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_SWITCH2, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_SWITCH2);
            }
            else if (current_platform == PLATFORM_WII)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_WII, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_WII);
            }
            else if (current_platform == PLATFORM_WIIU)
            {
                sprintf(dev_env, _("%s Edition / %s"),
                        TITLE_PLATFORM_WIIU, _("Developer Mode"));
                sprintf(os_env, _("%s Edition"), TITLE_PLATFORM_WIIU);
            }
#endif

#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
            if (config_cheat())
            {
                if ((jd = gui_vstack(id)))
                {
                    gui_set_font(jd, "ttf/DejaVuSans-Bold.ttf");

                    const int title_id = gui_title_header(jd, video.aspect_ratio < 1.0f ? "Neverball" :
                                                                                          "  Neverball  ",
                                                              video.aspect_ratio < 1.0f ? GUI_MED :
                                                                                          GUI_LRG,
                                                                                          0, 0);
                    gui_set_font(title_id, "ttf/DejaVuSans-Bold.ttf");
#if NB_STEAM_API==1
                    edition_id = gui_label(jd, _("Steam Valve Edition"),
                                               GUI_SML, GUI_COLOR_WHT);
#elif NB_EOS_SDK==1
                    edition_id = gui_label(jd, _("Epic Games Edition"),
                                               GUI_SML, GUI_COLOR_WHT);
#else
                    edition_id = gui_label(jd, os_env,
                                               GUI_SML, GUI_COLOR_WHT);
#endif
                    gui_set_rect(jd, GUI_ALL);
                    gui_set_slide(jd, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 1.6f, 0);
                }
            }
            else
#endif
#endif
            if ((jd = gui_vstack(id)))
            {
                gui_set_font(jd, "ttf/DejaVuSans-Bold.ttf");

                /* Use with edition below title */
                const int title_id = gui_title_header(jd, video.aspect_ratio < 1.0f ? "Neverball" :
                                                                                      "  Neverball  ",
                                                          video.aspect_ratio < 1.0f ? GUI_MED :
                                                                                      GUI_LRG,
                                                                                      0, 0);
                gui_set_font(title_id, "ttf/DejaVuSans-Bold.ttf");
#if NB_STEAM_API==1
                edition_id = gui_label(jd, _("Steam Valve Edition"), GUI_SML, GUI_COLOR_WHT);
#elif NB_EOS_SDK==1
                edition_id = gui_label(jd, _("Epic Games Edition"), GUI_SML, GUI_COLOR_WHT);
#elif defined(__EMSCRIPTEN__)
                const int is_opera_gx = EM_ASM_INT({
                    var ua = navigator.userAgent.toLowerCase();
                    var isOperaGX = ua.includes("opr") && ua.includes("chrome") && ua.includes("applewebkit") && ua.includes("mozilla") && !ua.includes("edg") && !ua.includes("firefox");

                    return isOperaGX ? 1 : 0;
                });

                const int is_nintendo_switch = EM_ASM_INT({
                    var ua = navigator.userAgent.toLowerCase();
                    var isNintendoSwitch    = ua.includes("nintendobrowser") && ua.includes("nintendo switch");
                    var isNintendoSwitchTwo = ua.includes("nintendobrowser") && ua.includes("nintendo switch 2");

                    return isNintendoSwitchTwo ? 2 : (isNintendoSwitch ? 1 : 0);
                });

                if (is_opera_gx)
                    edition_id = gui_label(jd, _("Opera GX Edition"), GUI_SML, GUI_COLOR_WHT);
                else if (is_nintendo_switch == 1)
                    edition_id = gui_label(jd, _("Nintendo Switch Edition"), GUI_SML, GUI_COLOR_WHT);
                else if (is_nintendo_switch == 2)
                    edition_id = gui_label(jd, _("Nintendo Switch 2 Edition"), GUI_SML, GUI_COLOR_WHT);
#else
                edition_id = gui_label(jd, os_env, GUI_SML, GUI_COLOR_WHT);
#endif
                gui_set_font(edition_id, "ttf/DejaVuSans-Bold.ttf");

                gui_set_rect(jd, GUI_ALL);
                gui_set_clip(jd);
                gui_set_fill(jd);
                gui_set_slide(jd, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 1.6f, 0);
            }

#if ENABLE_RFD==1
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(dev_env, sizeof (dev_env), _("RFD Edition / %s"),
                      _("Developer Mode"));
            sprintf_s(os_env, sizeof (os_env), _("Recipes for Disaster Edition"));
#else
            sprintf(dev_env, _("RFD Edition / %s"), _("Developer Mode"));
            sprintf(os_env, _("Recipes for Disaster Edition"));
#endif
#endif
#elif NB_HAVE_PB_BOTH==1
            if (server_policy_get_d(SERVER_POLICY_EDITION) == 10002)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Datacenter / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Datacenter Edition"));
#else
                sprintf(dev_env, _("Server Datacenter / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Datacenter Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 10001)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Standard / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Standard Edition"));
#else
                sprintf(dev_env, _("Server Standard / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Standard Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 10000)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Server Essential / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Server Essential Edition"));
#else
                sprintf(dev_env, _("Server Essential / %s"), _("Developer Mode"));
                sprintf(os_env, _("Server Essential Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 3)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Edu Edition / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Education Edition"));
#else
                sprintf(dev_env, _("Edu Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Education Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 2)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Enterprise Edition / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Enterprise Edition"));
#else
                sprintf(dev_env, _("Enterprise Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Enterprise Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 1)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Pro Edition / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Pro Edition"));
#else
                sprintf(dev_env, _("Pro Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Pro Edition"));
#endif
            }
            else if (server_policy_get_d(SERVER_POLICY_EDITION) == 0)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(dev_env, sizeof (dev_env), _("Home Edition / %s"),
                          _("Developer Mode"));
                sprintf_s(os_env, sizeof (os_env), _("Home Edition"));
#else
                sprintf(dev_env, _("Home Edition / %s"), _("Developer Mode"));
                sprintf(os_env, _("Home Edition"));
#endif
            }

#if ENABLE_RFD==1
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(dev_env, sizeof (dev_env), _("RFD Edition / %s"),
                      _("Developer Mode"));
            sprintf_s(os_env, sizeof (os_env), _("Recipes for Disaster Edition"));
#else
            sprintf(dev_env, _("RFD Edition / %s"), _("Developer Mode"));
            sprintf(os_env, _("Recipes for Disaster Edition"));
#endif
#endif

            if ((title_lockscreen_gamename_id = gui_vstack(id)))
            {
                gui_set_font(title_lockscreen_gamename_id, "ttf/DejaVuSans-Bold.ttf");

                const int title_id = gui_title_header(title_lockscreen_gamename_id,
                                                      video.aspect_ratio < 1.0f ? "Neverball" :
                                                                                  "  Neverball  ",
                                                      video.aspect_ratio < 1.0f ? GUI_MED :
                                                                                  GUI_LRG,
                                                                                  0, 0);
                gui_set_font(title_id, "ttf/DejaVuSans-Bold.ttf");

                if (video_get_hatsune_miku() && glext_get_hatsune_miku())
                    edition_id = gui_label(title_lockscreen_gamename_id,
                                           "Hatsune Miku PC Set Edition",
                                           GUI_SML, GUI_COLOR_WHT);
                else if (glext_get_hatsune_miku())
                    edition_id = gui_label(title_lockscreen_gamename_id,
                                           "Hatsune Miku Edition",
                                           GUI_SML, GUI_COLOR_WHT);
                else if (server_policy_get_d(SERVER_POLICY_EDITION) > -1)
                    edition_id = gui_label(title_lockscreen_gamename_id,
                                           config_cheat() ? dev_env : os_env,
                                           GUI_SML, GUI_COLOR_WHT);
#ifdef __EMSCRIPTEN__
                else
                {
                    const int is_opera_gx = EM_ASM_INT({
                        var ua = navigator.userAgent.toLowerCase();
                        var isOperaGX = ua.includes("opr") && ua.includes("chrome") && ua.includes("applewebkit") && ua.includes("mozilla") && !ua.includes("edg") && !ua.includes("firefox");

                        return isOperaGX ? 1 : 0;
                    });

                    const int is_nintendo_switch = EM_ASM_INT({
                        var ua = navigator.userAgent.toLowerCase();
                        var isNintendoSwitch    = ua.includes("nintendobrowser") && ua.includes("nintendo switch");
                        var isNintendoSwitchTwo = ua.includes("nintendobrowser") && ua.includes("nintendo switch 2");

                        return isNintendoSwitchTwo ? 2 : (isNintendoSwitch ? 1 : 0);
                    });

                    if (is_opera_gx)
                        edition_id = gui_label(title_lockscreen_gamename_id, _("Opera GX Edition"), GUI_SML, GUI_COLOR_WHT);
                    else if (is_nintendo_switch == 1)
                        edition_id = gui_label(title_lockscreen_gamename_id, _("Nintendo Switch Edition"), GUI_SML, GUI_COLOR_WHT);
                    else if (is_nintendo_switch == 2)
                        edition_id = gui_label(title_lockscreen_gamename_id, _("Nintendo Switch 2 Edition"), GUI_SML, GUI_COLOR_WHT);
                }
#endif
                gui_set_font(edition_id, "ttf/DejaVuSans-Bold.ttf");

                gui_set_rect(title_lockscreen_gamename_id, GUI_ALL);
                gui_set_clip(title_lockscreen_gamename_id);
                gui_set_fill(title_lockscreen_gamename_id);
                gui_set_slide(title_lockscreen_gamename_id, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 1.6f, 0);
            }
#else
            if (title_lockscreen_gamename_id = gui_title_header(id,
                                                                video.aspect_ratio < 1.0f ? "Neverball" :
                                                                                            "  Neverball  ",
                                                                video.aspect_ratio < 1.0f ? GUI_MED :
                                                                                            GUI_LRG, 0, 0))
            {
                gui_set_font(title_lockscreen_gamename_id, "ttf/DejaVuSans-Bold.ttf");
                gui_set_clip(title_lockscreen_gamename_id);
                gui_set_fill(title_lockscreen_gamename_id);
                gui_set_slide(title_lockscreen_gamename_id, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 1.6f, 0);
            }
#endif

#ifndef SWITCHBALL_TITLE_BTN_V2
            if (!title_lockscreen)
            {
                gui_space(id);

                if ((jd = gui_hstack(id)))
                {
                    int kd = 0;
                    int btn_size = video.aspect_ratio < 1.0f ? GUI_SML :
                                                               GUI_MED;

                    gui_filler(jd);

                    if ((kd = gui_varray(jd)))
                    {
                        vbuttons_id = kd;
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
                        if (config_cheat())
                            play_id = gui_start(kd, gt_prefix("menu^Cheat"),
                                                    btn_size, TITLE_PLAY, 0);
                        else
#endif
                            play_id = gui_start(kd, gt_prefix("menu^Play"),
                                                    btn_size, TITLE_PLAY, 0);

#ifdef CONFIG_INCLUDES_ACCOUNT
                        if (title_check_shopavailable())
                            gui_state(kd, gt_prefix("menu^Shop"),
                                          btn_size, TITLE_SHOP, 0);
#endif
                        if (builtin_demo_count != 0)
                            gui_state(kd, gt_prefix("menu^Replay"),
                                          btn_size, TITLE_DEMO, 0);

#if ENABLE_FETCH
                        if (config_online() && title_swap_help_and_addons)
                            gui_state(id, _("Addons"), btn_size, TITLE_PACKAGES, 0);
                        else
#endif
                            gui_state(id, gt_prefix("menu^Help"), btn_size, TITLE_HELP, 0);

                        gui_state(kd, gt_prefix("menu^Options"),
                                      btn_size, TITLE_CONF, 0);
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifndef __EMSCRIPTEN__
                        if (support_exit)
#endif
                            gui_state(kd, gt_prefix("menu^Exit"),
                                          btn_size, GUI_BACK, 0);
#endif

                        /* Hilight the start button. */

                        gui_set_hilite(play_id, 1);
                        gui_set_slide(kd, GUI_N | GUI_EASE_ELASTIC, 0.8f, 1.0f, 0.05f);
                    }

                    gui_filler(jd);
                }
            }

            gui_layout(id, 0, 0);
#else
            gui_layout(id, 0, title_lockscreen ? 0 : +1);
#endif
        }

        if (!title_lockscreen)
        {
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if ((id = gui_vstack(root_id)))
            {
                const int w = video.device_w;
                const int h = video.device_h;

                const int ww = MIN(w, h) / flerp(14, 16, 0.5f);
                const int hh = ww;

                if ((jd = gui_hstack(id)))
                {
#if NB_HAVE_PB_BOTH==1
                    const char title_social_image_paths[3][MAXSTR] = {
                        "gui/social/ic_gitea.jpg",
                        "gui/social/ic_github.jpg",
                        "gui/social/ic_discord.jpg",
                    };
#else
                    const char title_social_image_paths[2][MAXSTR] = {
                        "gui/social/ic_github.jpg",
                        "gui/social/ic_discord.jpg",
                    };
#endif

                    for (int i = (ARRAYSIZE(title_social_image_paths) - 1);
                         i >= 0; i--)
                    {
                        int btn_social = gui_image(jd, title_social_image_paths[i],
                                                       ww, hh);

                        gui_set_state(btn_social, TITLE_SOCIAL, i);
                        gui_clr_rect(btn_social);
                    }

                    gui_set_slide(jd, GUI_S | GUI_FLING | GUI_EASE_ELASTIC, 1.3f, 1.0f, 0.05f);
                }

                gui_space(id);
                gui_space(id);
                gui_layout(id, 0, -1);
            }
#endif

            if ((id = gui_vstack(root_id)))
            {
                const int w = video.device_w;
                const int h = video.device_h;

                const int ww = MIN(w, h) / flerp(14, 16, 0.5f);
                const int hh = ww;

                if ((jd = gui_hstack(id)))
                {
                    int kd = gui_image(jd, "gui/pennyputt-256.png", ww, hh);
                    gui_set_state(kd, TITLE_PUTT, 0);

                    gui_space(jd);
                    gui_set_slide(jd, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 1.3f, 1.0f, 0.05f);
                }

                gui_space(id);
                gui_layout(id, -1, -1);
            }

#ifdef SWITCHBALL_TITLE_BTN_V2
            if ((id = gui_varray(root_id)))
            {
                vbuttons_id = id;

                int btn_size = GUI_TCH;
                gui_space(id);

#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
                if (config_cheat())
                    play_id = gui_start(id, gt_prefix("menu^Cheat"),
                                            btn_size, TITLE_PLAY, 0);
                else
#endif
                    play_id = gui_start(id, gt_prefix("menu^Play"),
                                            btn_size, TITLE_PLAY, 0);

#ifdef CONFIG_INCLUDES_ACCOUNT
                if (title_check_shopavailable())
                    gui_state(id, gt_prefix("menu^Shop"),
                                  btn_size, TITLE_SHOP, 0);
#endif
                if (builtin_demo_count != 0)
                    gui_state(id, gt_prefix("menu^Replay"),
                                  btn_size, TITLE_DEMO, 0);

#if ENABLE_FETCH
                if (config_online() && title_swap_help_and_addons)
                    gui_state(id, _("Addons"), btn_size, TITLE_PACKAGES, 0);
                else
#endif
                    gui_state(id, gt_prefix("menu^Help"), btn_size, TITLE_HELP, 0);

                gui_state(id, gt_prefix("menu^Options"),
                              btn_size, TITLE_CONF, 0);
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifndef __EMSCRIPTEN__
                if (support_exit)
#endif
                    gui_state(id, gt_prefix("menu^Exit"),
                                  btn_size, GUI_BACK, 0);
#endif

                /* Highlight the start button. */

                gui_set_hilite(play_id, 1);
                gui_set_slide(id, GUI_N | GUI_EASE_ELASTIC, 0.8f, 1.0f, 0.05f);

                gui_layout(id, 0, 0);
            }
#endif

#if NB_HAVE_PB_BOTH==1
#if ENABLE_VERSION
            if ((id = gui_label(root_id, "Neverball " VERSION, GUI_TNY, GUI_COLOR_WHT2)))
            {
                gui_clr_rect(id);
                gui_set_slide(id, GUI_NW, 0.85f, 0.4f, 0);
                gui_layout(id, +1, +1);
            }
#endif

            if (show_motd_text())
            {
                if ((motd_id = gui_label(root_id, pick_motd_text(), GUI_TNY, gui_yel2, gui_grn2)))
                {
                    gui_set_fill(motd_id);
                    gui_clr_rect(motd_id);
                    gui_set_slide(motd_id, GUI_S, MOTD_DELAY, MOTD_TIME, 0);
                    gui_layout(motd_id, 0, -1);
                }
            }

#if ENABLE_FETCH && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
            if ((id = gui_vstack(root_id)))
            {
                const int w = video.device_w;
                const int h = video.device_h;

                if (config_online())
                {
                    if ((jd = gui_hstack(id)))
                    {
                        gui_space(jd);
                        if (title_swap_help_and_addons)
                            gui_state(jd, gt_prefix("menu^Help"), GUI_SML, TITLE_HELP, 0);
                        else
                            gui_state(jd, _("Addons"), GUI_SML, TITLE_PACKAGES, 0);
                    }

                    gui_space(id);
                    gui_set_slide(id, GUI_N | GUI_S | GUI_EASE_ELASTIC, 1.2f, 1.4f, 0);

                    gui_layout(id, +1, -1);
                }
            }
#endif
#else
#if ENABLE_VERSION
            if ((id = gui_label(root_id, "Neverball " VERSION, GUI_TNY, GUI_COLOR_WHT2)))
            {
                gui_clr_rect(id);
                gui_set_slide(id, GUI_NW, 0.85f, 0.4f, 0);
                gui_layout(id, +1, +1);
            }
#endif

            if (show_motd_text())
            {
                if ((motd_id = gui_label(root_id, pick_motd_text(), GUI_TNY, gui_yel2, gui_grn2)))
                {
                    gui_set_fill(motd_id);
                    gui_clr_rect(motd_id);
                    gui_set_slide(motd_id, GUI_S, MOTD_DELAY, MOTD_TIME, 0);
                    gui_layout(motd_id, 0, -1);
                }
            }

            if ((id = gui_vstack(root_id)))
            {
#if ENABLE_FETCH && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__)
                if (config_online())
                {
                    if ((jd = gui_hstack(id)))
                    {
                        gui_space(jd);
                        if (title_swap_help_and_addons)
                            gui_state(jd, gt_prefix("menu^Help"), GUI_SML, TITLE_HELP, 0);
                        else
                            gui_state(jd, _("Addons"), GUI_SML, TITLE_PACKAGES, 0);
                    }
                }
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
                if ((jd = gui_hstack(id)))
                {
                    gui_space(jd);
                    gui_state(jd, _("Unlock full game"),
                                  GUI_SML, TITLE_UNLOCK_FULL_GAME, 0);
                }
#endif
                gui_space(id);
                gui_set_slide(id, GUI_N | GUI_S | GUI_EASE_ELASTIC, 1.2f, 1.4f, 0);

                gui_layout(id, +1, -1);
            }
#endif
        }
        else
        {
            if ((title_lockscreen_press_id = gui_vstack(root_id)))
            {
                if (opt_touch && !console_gui_shown())
                    gui_label(title_lockscreen_press_id, _("Tap the screen to start"), GUI_SML, GUI_COLOR_WHT);
                else if ((jd = gui_hstack(title_lockscreen_press_id)))
                {
                    char presstostart_pc_attr[MAXSTR];
                    SAFECPY(presstostart_pc_attr, N_("Press to start"));
                    int text_height = gui_measure(_(presstostart_pc_attr), GUI_SML).h;

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
                    if (current_platform == PLATFORM_PC)
#endif
                    {
                        float upscaled = text_height * 1.2f;
                        gui_image(jd, "gui/lockscr/mouse.png", upscaled, upscaled);
                        gui_space(jd);
                    }

                    gui_label(jd, _(presstostart_pc_attr), GUI_SML, GUI_COLOR_WHT);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
                    if (current_platform != PLATFORM_PC || console_gui_shown())
                    {
                        gui_space(jd);
                        console_gui_create_start_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_START), 0);
                    }
#endif
                    gui_set_rect(jd, GUI_ALL);
                }

                gui_space(title_lockscreen_press_id);
                gui_set_slide(title_lockscreen_press_id, GUI_S | GUI_EASE_ELASTIC, 2.0f, 1.4f, 0);
                gui_layout(title_lockscreen_press_id, 0, -1);
            }
        }
    }

    return root_id;
}

static int filter_cmd(const union cmd *cmd)
{
    return (cmd ? cmd->type != CMD_SOUND : 1);
}

static int title_enter(struct state *st, struct state *prev, int intent)
{
#if NB_HAVE_PB_BOTH==1
    account_wgcl_autokick_state_ignore();
#endif

    game_client_toggle_sound(0);
    game_server_free(NULL);
    //game_proxy_filter(filter_cmd);

    if (title_load_lockscreen)
        title_load_lockscreen = 0;

    title_lockscreen = title_can_unlock;

    TITLE_DEMO_DIR_RESCAN(items);
    builtin_demo_count = array_len(items);
    demo_dir_free(items);
    items = NULL;

    /* Start the title screen music. */

    audio_music_fade_to(0.5f, switchball_useable() ? "bgm/title-switchball.ogg" :
                                                     BGM_TITLE_CONF_LANGUAGE, 1);

#if NB_HAVE_PB_BOTH==1
    audio_ambient_play(switchball_useable() ? "bgm_ambient/ambient_02.ogg" :
                                              "bgm_ambient/ambient_03.ogg");
#else
    audio_ambient_play(switchball_useable() ? "bgm_ambient/ambient_02.ogg" :
                                              "bgm_ambient/ambient_04.ogg");
#endif
    audio_ambient_fade_in(0.5f);

    //if (prev == &st_putt_title)
        //hud_init();

    const int title_gui_main = !title_lockscreen && title_check_wgcl() ? title_gui_wgcl() : title_gui();

    if (prev == &st_ball_title)
        return title_gui_main;

#ifdef CONFIG_INCLUDES_ACCOUNT
    if (title_lockscreen)
        account_wgcl_restart_attempt();
#endif

#ifndef __EMSCRIPTEN__
#if NB_HAVE_PB_BOTH==1
    support_exit = (current_platform != PLATFORM_PS &&
                    current_platform != PLATFORM_STEAMDECK &&
                    current_platform != PLATFORM_SWITCH) &&
                   (current_platform == PLATFORM_PC);
#endif
#if defined(__IOS__) || defined(__IPHONE__) || defined(__IPHONEOS__) || \
    defined(__IPAD__)
    support_exit = 0;
#endif
#endif

    progress_reinit(MODE_NONE);

    /* Initialize the build-in nor title level for display. */

    game_fade_color(0.0f, 0.0f, 0.0f);

    if (switchball_useable() && load_title_background())
        mode = TITLE_MODE_LEVEL;
    else if ((builtin_demo_count == 0 || config_get_d(CONFIG_MAINMENU_PANONLY)) && load_title_background())
        mode = TITLE_MODE_LEVEL;
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
    else if (title_check_balls_shown() &&
             progress_replay_full("gui/title/title-allcoins.nbr", 0, 0, 0, 0, 0, 0))
#else
    else if (progress_replay_full("gui/title/title-allcoins.nbr", 0, 0, 0, 0, 0, 0))
#endif
    {
        builtin_demo_used = 1;
        TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
    }
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
    else if (title_check_balls_shown() &&
             progress_replay_full("gui/title/title-l.nbr", 0, 0, 0, 0, 0, 0))
#else
    else if (progress_replay_full("gui/title/title-l.nbr", 0, 0, 0, 0, 0, 0))
#endif
    {
        builtin_demo_used = 1;
        TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
    }
    else if (load_title_background())
        mode = TITLE_MODE_LEVEL;
    else mode = TITLE_MODE_NONE;

    title_freeze_all      = 0;
    real_time             = 0.0f;
    title_intro_animation = intent != INTENT_BACK;

    if (!title_intro_animation)
        return transition_slide(title_gui_main, 1, intent);

    if (config_get_d(CONFIG_JOYSTICK_AUTOCALIB_AXIS))
        st_autocalibrate_stick();

    return title_gui_main;
}

static int title_leave(struct state *st, struct state *next, int id, int intent)
{
    title_gui_wgcl_version_enabled = 0;

    if (title_lockscreen && next == &st_ball_title)
    {
        if (config_get_d(CONFIG_SCREEN_ANIMATIONS))
        {
            gui_slide(id, GUI_REMOVE, 0, 0.16f, 0);

            gui_slide(title_lockscreen_gamename_id,
                      GUI_N | GUI_FLING | GUI_BACKWARD,
                      0, 0.16f, 0);
            gui_slide(title_lockscreen_press_id,
                      GUI_S | GUI_FLING | GUI_BACKWARD,
                      0, 0.16f, 0);

            transition_add(id);
            return id;
        }
        else
        {
            gui_delete(id);
            return 0;
        }
    }

    audio_ambient_fade_out(0.5f);
    demo_replay_stop(0);

    /* HACK: Faster way! - Ersohn Styne */

    game_proxy_filter(NULL);

    if (next == &st_conf)
    {
        game_client_free(NULL);
        game_server_free(NULL);
    }

    progress_exit();

    if (next == &st_null)
    {
        gui_delete(id);
        return 0;
    }

    return transition_slide(id, 0, intent);
}

static void title_paint(int id, float t)
{
    game_client_draw(0, t);

    gui_paint(id);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (!title_lockscreen && console_gui_shown())
        console_gui_title_paint();
#endif
}

static void title_timer(int id, float dt)
{
    geom_step(dt * (config_cheat() ? 4.0f : 1.0f));

    if (title_freeze_all)
    {
        gui_timer(id, dt);
        return;
    }

    static const char *demo = NULL;

    real_time += dt * (config_cheat() ? 4.0f : 1.0f);

    if (builtin_demo_count == 0) {
        while (real_time >= 160.0f) real_time -= 160.0f;

        const float home_pos_zoom_scl = 1.0f - (fsinf(V_PI * real_time / 80.0f) * 0.5f);

        const float home_pos[3] = {
            (switchball_useable() ? 0.0f : -1.0f) + (fsinf(V_PI * real_time / 20.0f) * (10.0f * home_pos_zoom_scl)),
            (fcosf(V_PI * real_time / 40.0f) * ( 6.0f * home_pos_zoom_scl)),
            (fcosf(V_PI * real_time / 20.0f) * (10.0f * home_pos_zoom_scl))
        };

        game_view_set_static_cam_view(1, home_pos);
    }

    switch (mode)
    {
        case TITLE_MODE_LEVEL: /* Pan across title level. */

            if (builtin_demo_count != 0) {
                if (real_time <= 20.0f || title_prequit)
                    game_client_fly(fcosf(V_PI * real_time / 20.0f));
                else if (!title_prequit) {
#if NB_HAVE_PB_BOTH==1
                    game_transitions_fade(+1.0f * (config_cheat() ? 4.0f : 1.0f));
                    game_fade((game_transitions_available() ? +0.5f : +1.0f) * (config_cheat() ? 4.0f : 1.0f));
#else
                    game_fade(+1.0f * (config_cheat() ? 4.0f : 1.0f));
#endif
                    real_time = 0.0f; mode = TITLE_MODE_LEVEL_FADE;
                }
            } else game_client_fly(0);
            break;

        case TITLE_MODE_LEVEL_FADE: /* Fade out.  Load demo level. */

#if NB_HAVE_PB_BOTH==1
            if ((game_transitions_available() ? game_transitions_fadeout_finished() : real_time > 1.0f) && !title_prequit && !st_global_animating())
#else
            if (real_time > 1.0f && !title_prequit && !st_global_animating())
#endif
            {
                /* HACK: Faster way! */

                TITLE_DEMO_DIR_RESCAN(items);

                if ((demo = pick_demo(items)))
                {
                    if (progress_replay_full(demo, 0, 0, 0, 0, 0, 0) && game_compat_map)
                        TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                    else if (progress_replay_full("gui/title/title-allcoins.nbr", 0, 0, 0, 0, 0, 0)) {
                        builtin_demo_used = 1;
                        TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                    }
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
                    else if (title_check_balls_shown() &&
                             !config_get_d(CONFIG_MAINMENU_PANONLY) &&
                             progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                             "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#else
                    else if (!config_get_d(CONFIG_MAINMENU_PANONLY) &&
                             progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                             "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#endif
                    {
                        builtin_demo_used = 1;
                        TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                    } else if (load_title_background())
                        mode = TITLE_MODE_LEVEL;
                }
                else if (progress_replay_full("gui/title/title-allcoins.nbr", 0, 0, 0, 0, 0, 0)) {
                    builtin_demo_used = 1;
                    TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                }
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
                else if (title_check_balls_shown() &&
                         !config_get_d(CONFIG_MAINMENU_PANONLY) &&
                         progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                         "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#else
                else if (!config_get_d(CONFIG_MAINMENU_PANONLY) &&
                         progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                         "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#endif
                {
                    game_fade(-1.0f);
                    builtin_demo_used = 1;
                    TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                } else if (load_title_background())
                    mode = TITLE_MODE_LEVEL;
                else mode = TITLE_MODE_NONE;

                /* HACK: Faster way! - Ersohn Styne */

                if (items) {
                    demo_dir_free(items);
                    items = NULL;
                }
            }
            break;

        case TITLE_MODE_DEMO: /* Run demo. */
            game_client_toggle_sound(0);
            if (!title_prequit && (!demo_replay_step(dt) || !game_compat_map))
            {
                if (builtin_demo_used == 1) {
                    builtin_demo_used = 2;

                    if (!builtin_demo_left_handed && !builtin_demo_allcoins) {
                        builtin_demo_allcoins = 1;
                    } else {
                        builtin_demo_allcoins = 0;
                        builtin_demo_left_handed = !builtin_demo_left_handed;
                    }
                }

                if (title_demo_shiftbeforefade <= 0.0f) {
                    demo_replay_stop(0);
#if NB_HAVE_PB_BOTH==1
                    game_transitions_fade(+1.0f * (config_cheat() ? 4.0f : 1.0f));
                    game_fade((game_transitions_available() ? +0.5f : +1.0f) * (config_cheat() ? 4.0f : 1.0f));
#else
                    game_fade(+1.0f * (config_cheat() ? 4.0f : 1.0f));
#endif
                    if (!title_prequit) {
                        real_time = 0.0f; mode = TITLE_MODE_DEMO_FADE;
                    }
                } else title_demo_shiftbeforefade -= dt;

                if (curr_status() == GAME_FALL) game_client_toggle_show_balls(0);
            } else if (!title_prequit) {
                demo_replay_speed(config_cheat() ? SPEED_FASTEST : SPEED_NORMAL);
                title_demo_shiftbeforefade = curr_status() == GAME_FALL ? 3.0f : 0.0f;
                game_client_blend(demo_replay_blend());
                game_camshake_update(dt * (config_cheat() ? 4 : 1));
            }

            break;

        case TITLE_MODE_DEMO_FADE: /* Fade out.  Load build-in demo level or load title level. */

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            if ((game_transitions_available() ? game_transitions_fadeout_finished() : real_time > 1.0f) && !title_prequit && !st_global_animating())
#else
            if (real_time > 1.0f && !title_prequit && !st_global_animating())
#endif
            {
                real_time = 0.0f;

                if (switchball_useable() && load_title_background())
                    mode = TITLE_MODE_LEVEL;
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
                else if (builtin_demo_used == 0 && title_check_balls_shown() &&
                         !config_get_d(CONFIG_MAINMENU_PANONLY) &&
                         progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                         "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#else
                else if (builtin_demo_used == 0 && !config_get_d(CONFIG_MAINMENU_PANONLY) &&
                         progress_replay_full(builtin_demo_left_handed ? "gui/title/title-l.nbr" :
                                                                         "gui/title/title-r.nbr", 0, 0, 0, 0, 0, 0))
#endif
                {
                    builtin_demo_used = 1;
                    TITLE_BG_DEMO_INIT(TITLE_MODE_DEMO, 1);
                } else if (load_title_background())
                    mode = TITLE_MODE_LEVEL;
                else mode = TITLE_MODE_NONE;

                if (builtin_demo_used == 2) builtin_demo_used = 0;
            }
            break;
    }

    gui_timer(id, dt);
    game_step_fade(dt);
}

static void title_point(int id, int x, int y, int dx, int dy)
{
    if (title_lockscreen || title_gui_wgcl_version_enabled) return;

    int jd;

    if ((jd = gui_point(id, x, y))) gui_pulse(jd, 1.2f);
}

static void title_stick(int id, int a, float v, int bump)
{
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    if (!title_lockscreen && title_gui_wgcl_version_enabled)
    {
        if (config_tst_d(CONFIG_JOYSTICK_AXIS_X0, a))
        {
            if (v < 0.2f)
                EM_ASM({
                    try {
                        CoreLauncher_WGCLGame_MainMenu_RingPad_RotateLeft();
                    } catch (e) {}
                });
            if (v > 0.2f)
                EM_ASM({
                    try {
                        CoreLauncher_WGCLGame_MainMenu_RingPad_RotateRight();
                    } catch (e) {}
                });
        }
    }
#endif

    if (!title_lockscreen && !title_gui_wgcl_version_enabled)
        gui_pulse(gui_stick(vbuttons_id ? vbuttons_id : id, a, v, bump), 1.2f);
}

static int title_click(int b, int d)
{
    if (time_state() < 0.05f ||
        (title_intro_animation && time_state() < 2.0f && config_get_d(CONFIG_SCREEN_ANIMATIONS))) return 1;

    if (title_lockscreen && title_can_unlock &&
        b == SDL_BUTTON_LEFT && d) {
        title_can_unlock = 0;

        title_play_narrator_welcome();
        return goto_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
    }
#if NB_HAVE_PB_BOTH!=1 && !defined(__EMSCRIPTEN__)
    else if (!title_lockscreen && config_tst_d(CONFIG_MOUSE_CANCEL_MENU, b))
        return st_keybd(KEY_EXIT, d);
#endif
    else if (!title_lockscreen && gui_click(b, d))
        return st_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 1);

    return 1;
}

static int title_keybd(int c, int d)
{
    if (time_state() < 0.05f ||
        (title_intro_animation && time_state() < 2.0f && config_get_d(CONFIG_SCREEN_ANIMATIONS))) return 1;

    if (title_lockscreen || title_gui_wgcl_version_enabled)
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    {
        if (d && c == KEY_EXIT) EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_PerformBackBtnClicked(); } catch (e) {} });
        return 1;
    }
#else
        return 1;
#endif

    if (d)
    {
        if (c == SDLK_TAB && config_online()) {
            title_swap_help_and_addons = !title_swap_help_and_addons;
            audio_play(title_swap_help_and_addons ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            return goto_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
        }
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH!=1
#ifndef __EMSCRIPTEN__
        if (c == KEY_EXIT && support_exit)
#else
        if (c == KEY_EXIT)
#endif
        {
            if (!title_gui_wgcl_version_enabled) title_prequit = 1;

            /* bye! */

            return title_gui_wgcl_version_enabled;
        }
#endif
#endif

#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
        if (c >= SDLK_a && c <= SDLK_z)
            return title_action(GUI_CHAR, c);
#endif
    }
    return 1;
}

static int title_buttn(int b, int d)
{
    if (time_state() < 0.05f ||
        (title_intro_animation && time_state() < 2.0f && config_get_d(CONFIG_SCREEN_ANIMATIONS))) return 1;

    if (title_gui_wgcl_version_enabled && d)
    {
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_Y, b)) {
            config_set_d(CONFIG_GAME, GAME_PUTT);
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
            EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_Destroy(); } catch (e) {} });
#endif
            return goto_state(&st_putt_title);
        }
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_PerformAction(wgclgame_hud_gamemenu_ringpad_menu_state, wgclgame_hud_gamemenu_ringpad_menubtn_index); } catch (e) {} });
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_PerformBackBtnClicked(); } catch (e) {} });

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_L1, b))
            EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_RotateLeft(); } catch (e) {} });
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_R1, b))
            EM_ASM({ try { CoreLauncher_WGCLGame_MainMenu_RingPad_RotateRight(); } catch (e) {} });
#endif
        return 1;
    }

    /* Lock screen menu */

    if (title_lockscreen) {
        if (d && config_tst_d(CONFIG_JOYSTICK_BUTTON_START, b) && title_can_unlock) {
            title_can_unlock = 0;

            title_play_narrator_welcome();
            return goto_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
        }

        return 1;
    }

    /* Main menu */

    else if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_Y, b)) {
            config_set_d(CONFIG_GAME, GAME_PUTT);
            return goto_state(&st_putt_title);
        }
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_X, b) && config_online()) {
            title_swap_help_and_addons = !title_swap_help_and_addons;
            audio_play(title_swap_help_and_addons ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            return goto_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));
        }
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return title_action(gui_token(active), gui_value(active));
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#if NB_HAVE_PB_BOTH!=1
#ifndef __EMSCRIPTEN__
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b) && support_exit)
#else
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
#endif
        {
            title_prequit = 1;

            /* bye! */

            return 0;
        }
#endif
#endif
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

struct state st_ball_title = {
    title_enter,
    title_leave,
    title_paint,  /* Default: shared_paint */
    title_timer,
    title_point,  /* Default: shared_point */
    title_stick,
    shared_angle,
    title_click,
    title_keybd,
    title_buttn
};
