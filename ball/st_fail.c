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

#ifndef NDEBUG
#include <assert.h>
#elif defined(_MSC_VER) && defined(_AFXDLL)
#include <afx.h>
/**
 * HACK: assert() for Microsoft Windows Apps in Release builds
 * will be replaced to VERIFY() - Ersohn Styne
 */
#define assert VERIFY
#else
#define assert(_x) (_x)
#endif

#if NB_HAVE_PB_BOTH==1
#include "solid_chkp.h"
#endif

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#if NB_HAVE_PB_BOTH==1
#include "account.h"
#include "account_wgcl.h"
#include "campaign.h" /* New: Campaign */
#endif

#ifdef MAPC_INCLUDES_CHKP
#include "checkpoints.h" /* New: Checkpoints */
#endif

#include "util.h"
#include "networking.h"
#include "progress.h"
#include "demo.h"
#include "audio.h"
#include "gui.h"
#include "hud.h"
#include "transition.h"
#include "config.h"
#ifdef CONFIG_INCLUDES_ACCOUNT
#include "powerup.h"
#include "mediation.h"
#endif
#include "video.h"
#include "key.h"
#include "geom.h"

#include "game_common.h"
#include "game_server.h"
#include "game_client.h"
#include "game_switchball.h"

#if NB_HAVE_PB_BOTH==1
#include "game_sha256.h"
#endif

#include "package_superwaifu.h"

#include "st_common.h"
#include "st_play.h"
#include "st_shop.h"
#include "st_save.h"
#include "st_fail.h"
#include "st_level.h"
#include "st_shared.h"

#pragma message(__FILE__ ": Reworked Minecraft Bedrock Edition!: 1.21.40 - Bundles and Bravery")

/*---------------------------------------------------------------------------*/

#define FAIL_ERROR_BUYBALLS_RAISEGEMS \
    _("You need to raise %d gems\n" \
      "to buy more balls!")

#define FAIL_ERROR_REPLAY    _("You can't save new replays anymore!")
#define FAIL_ERROR_RESPAWN_1 _("You can't respawn from checkpoints anymore!")
#define FAIL_ERROR_RESPAWN_2 _("You can't respawn in hardcore mode!")

#define FAIL_ERROR_REPLAY_COVID_HIGHRISK \
    _("Replays have locked down during high risks!")

#define FAIL_ERROR_SERVER_POLICY_SHOP         \
    _("Shop is disabled with server policy!")
#define FAIL_ERROR_SERVER_POLICY_SHOP_MANAGED \
    _("Managed product is disabled with server policy!")

#define FAIL_UPGRADE_EDITION_1 \
    _("Upgrade to Pro edition, to buy Mediation!")
#define FAIL_UPGRADE_EDITION_2 _("Upgrade to Pro edition, to buy more balls!")

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#define FAIL_TRANSFER_MEMBER_1 _("Join Pennyball Discord, to buy more balls!")
#else
#define FAIL_TRANSFER_MEMBER_1 _("Join Pennyball Discord via Desktop or Mobile, to buy more balls!")
#endif

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1

/* TODO: Place the following screenstate variables into the header file. */

struct state st_zen_warning;
struct state st_ask_more;

struct state st_dedicated_buyballsqueue;

#endif

/*---------------------------------------------------------------------------*/

enum
{
    /* Some enumerations were removed by Mojang in this future! */
    FAIL_SAME = GUI_LAST,
    FAIL_CHECKPOINT_RESPAWN,
    FAIL_CHECKPOINT_CANCEL,
    FAIL_ZEN_SWITCH,
    FAIL_ASK_MORE,
    FAIL_SAVE, /* We're just reverted back for you! */
    FAIL_OVER,
    FAIL_LOGIN_WGCL,
    FAIL_UPGRADE_EDITION,
    FAIL_TRANSFER_MEMBER
};

enum ask_more_options
{
    ASK_MORE_DISABLED = 0,
    ASK_MORE_TIME,
    ASK_MORE_BALLS
};

static int fail_intro_lock_now;
static int fail_intro_animation_phase;
static int fail_intro_incidents_triggered;

static float fail_intro_speedmultiplier;
static float fail_intro_animation_time;

static int ask_more_target;

static int resume;
static int resume_locked;

static int status;

static int respawnable;
static int balls_bought;

#if defined(__EMSCRIPTEN__) || _MSC_VER
static void detect_replay_filters(int exceeded);
#endif

static void WGCL_fail_call_incident(void)
{
    if (fail_intro_incidents_triggered == 0)
    {
        /*
         * Can be trigger incident for those, who playing.
         *
         * TODO: Only taken screenshot from the element <canvas>
         * for the best experience!
         */

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        game_disable_fade(1);

        video_clear();
        game_client_draw(POSE_LEVEL, 0);

        EM_ASM({ Neverball.gamecore_mapmarker_incident_takescreenshot(); });

        game_disable_fade(0);
#endif

        fail_intro_incidents_triggered = 1;
    }
}

static int fail_call_autoretry_level(int forcedby_inputactions)
{
    const int   autoretry_fasterreset = config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_FASTERRESET);
    const float restart_delay         = (autoretry_fasterreset ? 2.0f : 0.5f),
                restart_state_time    = time_state();

    /* Waiting... (time_state() < 2 or 4 seconds and not input buttons pressed) */

    if (restart_state_time < restart_delay && !forcedby_inputactions)
        return 1;

    int restart_done = 0;

    WGCL_fail_call_incident();

    if (progress_same_avail() && !progress_dead()) {
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
        powerup_stop();
#endif

        restart_done = progress_same();

        if (restart_done) {
            const int classicmode =
                curr_mode() != MODE_CHALLENGE  &&
                curr_mode() != MODE_BOOST_RUSH &&
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
                curr_mode() != MODE_HARDCORE   &&
#endif
                curr_mode() != MODE_DAILY;

            return classicmode ? goto_state(&st_play_ready) : goto_play_level();
        }
    }

    /* DIDN'T WORK! */

    return goto_exit();
}

static int fail_action(int tok, int val)
{
    if (time_state() < 2 && config_get_d(CONFIG_SCREEN_ANIMATIONS))
    {
        /*
         * HACK: Reworked Minecraft Bedrock Edition!:
         * Bedrock 1.21.40 - Bundles and Bravery
         *
         * Perform action is locked for 2 seconds.
         */

        audio_play(AUD_DISABLED, 1.f);

        return 1;
    }

    GENERIC_GAMEMENU_ACTION;

    fail_intro_animation_phase = 0;

    int save = config_get_d(CONFIG_ACCOUNT_SAVE);

    /* Some tokens were removed by Mojang in this future! */
    switch (tok)
    {
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        case FAIL_LOGIN_WGCL:
            WGCL_fail_call_incident();
            EM_ASM({ CoreLauncher_ShowLoginModalWindow(); });
            break;
#endif

        case GUI_BACK:
        case FAIL_OVER:
            WGCL_fail_call_incident();
            fail_intro_lock_now = 0;

            detect_replay_filters((status == GAME_FALL && save < 3) ||
                                  (status == GAME_TIME && save < 2));
            return goto_abandon();

        /* We're just reverted back for you! */
        case FAIL_SAVE:
            if (!config_cheat()) {
                resume_locked = 1;
                WGCL_fail_call_incident();
                fail_intro_lock_now = 0;

                progress_stop();
                return goto_save(&st_fail, &st_fail);
            } break;

#ifdef MAPC_INCLUDES_CHKP
        /* New: Checkpoints */
        case FAIL_CHECKPOINT_RESPAWN:
            WGCL_fail_call_incident();
            if (checkpoints_load() && progress_same_avail() && !progress_dead())
            {
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
                powerup_stop();
#endif
                return progress_same() ?
                       goto_play_level() : 1;
            }
            break;

        /* Need permanent restart the level? */
        case FAIL_CHECKPOINT_CANCEL:
            WGCL_fail_call_incident();
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
            powerup_stop();
#endif
            respawnable = 0;
            exit_state(&st_fail);
            break;
#endif

#if NB_HAVE_PB_BOTH==1
        case FAIL_ZEN_SWITCH:
            WGCL_fail_call_incident();
            fail_intro_lock_now = 0;
            return goto_state(&st_zen_warning);

        case FAIL_ASK_MORE:
            WGCL_fail_call_incident();
            fail_intro_lock_now = 0;
            ask_more_target = val;
            return goto_state(&st_ask_more);
            break;
#endif

        case FAIL_SAME:
            WGCL_fail_call_incident();
#ifdef MAPC_INCLUDES_CHKP
            if (progress_same_avail() && !progress_dead())
                checkpoints_stop();
#endif

            if (progress_same())
            {
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
                powerup_stop();
#endif
                return goto_play_level();
            }
            else
            {
                /* Can't do yet, play buzzer sound. */

                audio_play(AUD_DISABLED, 1.0f);
            }
            break;

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        case FAIL_UPGRADE_EDITION:
            WGCL_fail_call_incident();
#if defined(__EMSCRIPTEN__)
            EM_ASM({ window.open("https://forms.office.com/r/upfWqaVVtA", "_blank"); });
#elif _WIN32
            system("explorer https://forms.office.com/r/upfWqaVVtA");
#elif defined(__APPLE__)
            system("open https://forms.office.com/r/upfWqaVVtA");
#elif defined(__linux__)
            system("x-www-browser https://forms.office.com/r/upfWqaVVtA");
#endif
            break;

        case FAIL_TRANSFER_MEMBER:
            WGCL_fail_call_incident();
#if defined(__EMSCRIPTEN__)
            EM_ASM({ window.open("https://discord.gg/qnJR263Hm2/", "_blank"); });
#elif _WIN32
            system("explorer https://discord.gg/qnJR263Hm2/");
#elif defined(__APPLE__)
            system("open https://discord.gg/qnJR263Hm2/");
#elif defined(__linux__)
            system("x-www-browser https://discord.gg/qnJR263Hm2/");
#endif
        break;
#endif
    }

    return 1;
}

static void detect_replay_checkpoints(void)
{
    int save = config_get_d(CONFIG_ACCOUNT_SAVE);

#ifdef MAPC_INCLUDES_CHKP
    if (progress_extended() && !last_active)
#else
    if (progress_extended())
#endif
        detect_replay_filters((status == GAME_FALL && save < 3) ||
                              (status == GAME_TIME && save < 2));
}

static void detect_replay_filters(int exceeded)
{
    /* Delete replay permanently with filters (view replay guidelines) */

    if (exceeded) demo_play_stop(1);
}

/**
 * @brief Mojang's horizontal group button
 *
 * @param sync_done Whether has finished synced the player account from the server
 * @param respawnable Can be respawn from checkpoint
 * @param demo_saveable Will be allowed to save replay
 *
 * @note This function may be used as Mojang and may being intended by the Xbox Game Studios.
 */
static void fail_btns_horizontal_gui_mojang(int jd, const int sync_done,
                                            const int respawnable, const int demo_saveable)
{
    /*
     * HACK: Works like Minecraft Bedrock for all Platform devices
     * except Mac and Linux by following:
     * * Windows / Xbox
     * * Android
     * * iOS
     * * Nintendo Switch / Switch 2
     * * PlayStation 5 Digital Edition
     *
     * - Ersohn Styne
     */

    int kd = 0;

#ifdef MAPC_INCLUDES_CHKP
    if (respawnable)
    {
        /* Use only Mojang's UI instead, which have recently already known. */

        gui_state_icon(jd, GUI_CROSS, gui_red, _("Cancel"), GUI_SML, FAIL_CHECKPOINT_CANCEL, 0);

        /* vvv RESPAWN BUTTON vvv */

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead() && !sync_done)
            gui_start(jd, _("Login"), GUI_SML, FAIL_LOGIN_WGCL, 0);
        else
#endif
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead())
        {
            if (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED))
                gui_start_icon(jd, GUI_SHOPCART, gui_grn, _("Buy balls!"), GUI_SML, FAIL_ASK_MORE, ASK_MORE_BALLS);
            else if (server_policy_get_d(SERVER_POLICY_EDITION) < 0)
                gui_start_icon(jd, GUI_ARROW_UP, gui_grn, _("Upgrade edition!"), GUI_SML, FAIL_UPGRADE_EDITION, 0);
        } else
#endif
        gui_start_icon_full(jd, GUI_CIRCLE_ARROW, gui_vio, _("Respawn"), GUI_SML, FAIL_CHECKPOINT_RESPAWN, 0, progress_same_avail() && !progress_dead(), 0);

        /* ^^^ END RESPAWN BUTTON ^^^ */
    }
    else
#endif
    {
        /* Use with classic UI and Mojang's UI instead. */

        const char *quit_btn_text = (curr_mode() == MODE_STANDALONE || progress_dead() ?
                                     N_("Exit") : N_("Back To Menu"));

        gui_state_icon_full(jd, GUI_CROSS, gui_red, _(quit_btn_text), GUI_SML, FAIL_OVER, 0, 1, curr_mode() == MODE_STANDALONE || progress_dead());

        /* vvv RESTART BUTTON vvv */

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead() && !sync_done)
            gui_start(jd, _("Login"), GUI_SML, FAIL_LOGIN_WGCL, 0);
        else
#endif
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead())
        {
            if (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED))
                gui_start_icon(jd, GUI_SHOPCART, gui_grn, _("Buy balls!"), GUI_SML, FAIL_ASK_MORE, ASK_MORE_BALLS);
            else if (server_policy_get_d(SERVER_POLICY_EDITION) < 0)
                gui_start_icon(jd, GUI_ARROW_UP, gui_grn, _("Upgrade edition!"), GUI_SML, FAIL_UPGRADE_EDITION, 0);
        } else
#endif
        gui_start_icon_full(jd, GUI_CIRCLE_ARROW, gui_yel, _("Retry Level"), GUI_SML, FAIL_SAME, 0, progress_same_avail() && !progress_dead(), 0);

        /* ^^^ END RESTART BUTTON ^^^ */
    }

    if (demo_saveable && !config_cheat())
        gui_state_icon(jd, GUI_SAVETODISK, gui_yel, _("Save Replay"), GUI_SML, FAIL_SAVE, 0);

#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
    if (!respawnable && account_get_d(ACCOUNT_PRODUCT_MEDIATION) == 1 &&
        status == GAME_TIME && curr_mode() == MODE_NORMAL)
        gui_state(jd, _("Switch to Zen"), GUI_SML, FAIL_ZEN_SWITCH, 0);
#endif
}

/**
 * @brief Mojang's vertical group button
 *
 * @param sync_done Whether has finished synced the player account from the server
 * @param respawnable Can be respawn from checkpoint
 * @param demo_saveable Will be allowed to save replay
 *
 * @note This function may be used as Mojang and may being intended by the Xbox Game Studios.
 */
static void fail_btns_vertical_gui_mojang(int jd, const int sync_done,
                                          const int respawnable, const int demo_saveable)
{
    /*
     * HACK: Works like Minecraft Bedrock for all Platform devices
     * except Mac and Linux by following:
     * * Windows / Xbox
     * * Android
     * * iOS
     * * Nintendo Switch / Switch 2
     * * PlayStation 5 Digital Edition
     *
     * - Ersohn Styne
     */

    int kd = 0;

#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
    if (!respawnable && account_get_d(ACCOUNT_PRODUCT_MEDIATION) == 1 &&
        status == GAME_TIME && curr_mode() == MODE_NORMAL)
        gui_state(jd, _("Switch to Zen"), GUI_SML, FAIL_ZEN_SWITCH, 0);
#endif

    if (demo_saveable && !config_cheat())
        gui_state_icon(jd, GUI_SAVETODISK, gui_yel, _("Save Replay"), GUI_SML, FAIL_SAVE, 0);

#ifdef MAPC_INCLUDES_CHKP
    if (respawnable)
    {
        /* Use only Mojang's UI instead, which have recently already known. */

        /* vvv RESPAWN BUTTON vvv */

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead() && !sync_done)
            gui_start(jd, _("Login"), GUI_SML, FAIL_LOGIN_WGCL, 0);
        else
#endif
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead())
        {
            if (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED))
                gui_start_icon(jd, GUI_SHOPCART, gui_grn, _("Buy balls!"), GUI_SML, FAIL_ASK_MORE, ASK_MORE_BALLS);
            else if (server_policy_get_d(SERVER_POLICY_EDITION) < 0)
                gui_start_icon(jd, GUI_ARROW_UP, gui_grn, _("Upgrade edition!"), GUI_SML, FAIL_UPGRADE_EDITION, 0);
        } else
#endif
        gui_start_icon_full(jd, GUI_CIRCLE_ARROW, gui_vio, _("Respawn"), GUI_SML, FAIL_CHECKPOINT_RESPAWN, 0, progress_same_avail() && !progress_dead(), 0);

        /* ^^^ END RESPAWN BUTTON ^^^ */

        gui_state_icon(jd, GUI_CROSS, gui_red, _("Cancel"), GUI_SML, FAIL_CHECKPOINT_CANCEL, 0);
    }
    else
#endif
    {
        /* Use with classic UI and Mojang's UI instead. */

        const char *quit_btn_text = (curr_mode() == MODE_STANDALONE || progress_dead() ?
                                     N_("Exit") : N_("Back To Menu"));

        /* vvv RESTART BUTTON vvv */

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead() && !sync_done)
            gui_start(jd, _("Login"), GUI_SML, FAIL_LOGIN_WGCL, 0);
        else
#endif
#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT) && !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        if (progress_dead())
        {
            if (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED))
                gui_start_icon(jd, GUI_SHOPCART, gui_grn, _("Buy balls!"), GUI_SML, FAIL_ASK_MORE, ASK_MORE_BALLS);
            else if (server_policy_get_d(SERVER_POLICY_EDITION) < 0)
                gui_start_icon(jd, GUI_ARROW_UP, gui_grn, _("Upgrade edition!"), GUI_SML, FAIL_UPGRADE_EDITION, 0);
        } else
#endif
        gui_state_icon_full(jd, GUI_CIRCLE_ARROW, gui_yel, _("Retry Level"), GUI_SML, FAIL_SAME, 0, progress_same_avail() && !progress_dead(), 0);

        /* ^^^ END RESTART BUTTON ^^^ */

        gui_state_icon(jd, GUI_CROSS, gui_red, _(quit_btn_text), GUI_SML, FAIL_OVER, 0);
    }
}

static int fail_gui_wgcl(void)
{
    if (config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_AUTORETRY) &&
        game_common_superwaifu_game_installed()) return 0;

#if NB_HAVE_PB_BOTH==1
    if (server_policy_get_d(SERVER_POLICY_EDITION) <= 0) return 0;
#endif

#ifdef CONFIG_INCLUDES_ACCOUNT
    const int demo_savemode = config_get_d(CONFIG_ACCOUNT_SAVE);
#else
    const int demo_savemode = 2;
#endif

#ifdef MAPC_INCLUDES_CHKP
    const int wgcl_respawnable = respawnable && progress_same_avail() && !progress_dead();
#else
    const int wgcl_respawnable = 0;
#endif
    const int wgcl_restartable = progress_same_avail() && !progress_dead();
    const int wgcl_saveable    = demo_saved() && ((demo_savemode == 3 && status == GAME_FALL) || (demo_savemode >= 2 && status == GAME_TIME));

    if (!wgcl_saveable) demo_play_stop(1);

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    EM_ASM({
        const wgcl_saveable_n = $0 == 0;

        if (!CoreLauncherGameplay_ST_FAIL_ElemState)
            CoreLauncherGameplay_ST_FAIL_StaticInt_SaveLocked = wgcl_saveable_n;
    }, wgcl_saveable);

    return EM_ASM_INT({
        try {
            const status      = $0;
            const respawnable = $1 != 0;
            const restartable = $2 != 0;
            const saveable    = $3 != 0;

            if (!CoreLauncherGameplay_ST_FAIL_ElemState)
                CoreLauncherGameplay_ST_FAIL_Init(status, respawnable, restartable, saveable, false);

            return 1;
        } catch (e) {}

        return 0;
    }, status, wgcl_respawnable, wgcl_restartable, wgcl_saveable);
#else
    return 0;
#endif
}

static int prev_xp_penalty;

static int fail_gui(void)
{
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    const int wgcl_account_sync_done = EM_ASM_INT({
        return tmp_online_session_data != undefined &&
               tmp_online_session_data != null;
    });
#else
    const int wgcl_account_sync_done = 0;
#endif

    int fid = 0, id = 0, jd = 0, kd = 0, ld = 0, nosaveid = 0;
    int root_id;

    const char *label = "";

    if (status == GAME_FALL)
        label = _("Fall-out!");
    else if (status == GAME_TIME)
        label = _("Time's Up!");

    if (fail_intro_animation_phase == 1)
    {
        if ((id = gui_vstack(0)))
        {
            char xppenalty_attr[MAXSTR];

            if ((jd = gui_title_header(id, label, GUI_LRG, gui_gry, gui_red)))
                gui_pulse(jd, 1.2f);

            if (curr_xp_penalty() < 0)
            {
                if (prev_xp_penalty == 0 ||
                    prev_xp_penalty >= curr_xp_penalty() + 100)
                    audio_play(AUD_UI_SHATTER, 1.0f);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(xppenalty_attr, sizeof (xppenalty_attr),
#else
                sprintf(xppenalty_attr,
#endif
                        "%s: %d", _("XP Penalty"), curr_xp_penalty());

                gui_label(id, xppenalty_attr, GUI_SML, GUI_COLOR_RED);
            }

            gui_set_rect(id, GUI_ALL);
            gui_set_slide(id, GUI_E | GUI_FLING | GUI_EASE_BACK, 0, 0.5f, 0);
            gui_layout(id, 0, 0);
        }
    }

    prev_xp_penalty = curr_xp_penalty();

    if (id != 0) return id;

    /* Prevent show coins included! */

    game_client_toggle_show_balls(0);

    int try_shatter_snd = 0;

    root_id = !console_gui_shown() ? gui_root() : 0;

    //if ((root_id = gui_root()))
    {
        if ((id = gui_vstack(root_id)))
        {
#ifdef CONFIG_INCLUDES_ACCOUNT
            const int demo_savemode = config_get_d(CONFIG_ACCOUNT_SAVE);
#else
            const int demo_savemode = 2;
#endif
            const int demo_saveable = ((demo_savemode == 3 && status == GAME_FALL) || (demo_savemode >= 2 && status == GAME_TIME));

            if ((jd = gui_vstack(id)))
            {
#if NB_HAVE_PB_BOTH==1
                if (balls_bought == 0)
#endif
                {
                    fid = gui_title_header(jd, label, GUI_LRG, gui_gry, gui_red);

#if NB_HAVE_PB_BOTH==1
                    if (status == GAME_FALL && demo_savemode < 3)
                    {
                        try_shatter_snd = 1;
#ifdef COVID_HIGH_RISK
                        /* Unsaved replay files dissapear during covid high risks! */
                        demo_play_stop(1);
                        nosaveid = gui_multi(jd, FAIL_ERROR_REPLAY_COVID_HIGHRISK,
                                                 GUI_SML, GUI_COLOR_RED);
#else
                        detect_replay_checkpoints();
                        nosaveid = gui_multi(jd, FAIL_ERROR_REPLAY,
                                                 GUI_SML, GUI_COLOR_RED);
#endif
                        gui_pulse(nosaveid, 1.2f);

                    }
                    else if (status == GAME_TIME && demo_savemode < 2)
                    {
                        detect_replay_checkpoints();
                        try_shatter_snd = 1;
                        nosaveid = gui_multi(jd, FAIL_ERROR_REPLAY,
                                                 GUI_SML, GUI_COLOR_RED);
                        gui_pulse(nosaveid, 1.2f);
                    }
                    else
                    {
                        try_shatter_snd = 1;
                        nosaveid = gui_multi(jd, _("You can save new replays only once!"), GUI_SML, GUI_COLOR_RED);
                        gui_pulse(nosaveid, 1.2f);
                    }

                    /*
                     * Multiple things into single? Yes, smoother experience!
                     */

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
                    if (curr_mode() == MODE_HARDCORE)
                    {
                        try_shatter_snd = 1;
                        gui_multi(jd, FAIL_ERROR_RESPAWN_2,
                                      GUI_SML, GUI_COLOR_RED);
                    }
                    else
#endif
#ifdef MAPC_INCLUDES_CHKP
                    if (last_active)
                    {
                        if (((checkpoints_last_time_limit() - checkpoints_last_time_elapsed()) > 60.0f || checkpoints_last_time_limit() == 0.0f) &&
                            progress_same_avail() && !progress_dead())
                        {
                            audio_play(AUD_RESPAWN, 1.0f);
                            gui_multi(jd, _("Respawn is still available during active!"),
                                          GUI_SML, GUI_COLOR_GRN);
                        }
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
                        else if (progress_dead() && !wgcl_account_sync_done)
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, _("Please login to buy more balls!"),
                                          GUI_SML, GUI_COLOR_RED);
                        }
#endif
                        else
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, FAIL_ERROR_RESPAWN_1,
                                          GUI_SML, GUI_COLOR_RED);
                        }
                    }
                    else
#endif
                    if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED))
                    {
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
                        if (progress_dead() && !wgcl_account_sync_done)
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, _("Please login to buy more balls!"),
                                          GUI_SML, GUI_COLOR_RED);
                        } else
#endif
                        if (progress_dead() &&
                            server_policy_get_d(SERVER_POLICY_EDITION) == -1)
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, FAIL_UPGRADE_EDITION_2,
                                          GUI_SML, GUI_COLOR_RED);
                        }
                        else if ((curr_mode() == MODE_NORMAL && progress_extended()) &&
                                 server_policy_get_d(SERVER_POLICY_EDITION) == -1)
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, FAIL_UPGRADE_EDITION_1,
                                          GUI_SML, GUI_COLOR_RED);
                        }
                        else if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) == 0)
                        {
                            try_shatter_snd = 1;
                            gui_multi(jd, FAIL_ERROR_SERVER_POLICY_SHOP_MANAGED,
                                          GUI_SML, GUI_COLOR_RED);
                        }
                    }
                    else if (((curr_mode() == MODE_NORMAL && progress_extended()) ||
                              progress_dead()) &&
                             !server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                             server_policy_get_d(SERVER_POLICY_EDITION) > -1)
                    {
                        try_shatter_snd = 1;
                        gui_multi(jd, FAIL_ERROR_SERVER_POLICY_SHOP,
                                      GUI_SML, GUI_COLOR_RED);
                    }
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
                    else if (progress_dead() && !wgcl_account_sync_done)
                    {
                        try_shatter_snd = 1;
                        gui_multi(jd, _("Please login to buy more balls!"),
                                      GUI_SML, GUI_COLOR_RED);
                    }
#endif
                    else if (progress_dead() &&
                             server_policy_get_d(SERVER_POLICY_EDITION) < 0)
                    {
                        try_shatter_snd = 1;
                        gui_multi(jd, FAIL_UPGRADE_EDITION_2, GUI_SML, GUI_COLOR_RED);
                    }
#else
                    if (progress_dead())
                    {
                        try_shatter_snd = 1;
                        gui_multi(jd, FAIL_TRANSFER_MEMBER_1, GUI_SML, GUI_COLOR_RED);
                    }
#endif
                }
#if NB_HAVE_PB_BOTH==1
                else gui_title_header(jd, _("Purchased!"), GUI_LRG, gui_blu, gui_grn);
#endif

                gui_set_rect(jd, GUI_ALL);

                if (!resume_locked && fail_intro_animation_phase == 2)
                    gui_set_slide(jd, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 0.8f, 0);
            }

#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_ACCOUNT)
            if (progress_same_avail() && !progress_dead() && !respawnable) {
                int buymore = 0;

                if (account_get_d(ACCOUNT_PRODUCT_MEDIATION) == 0 &&
                    status == GAME_TIME && curr_mode() == MODE_NORMAL &&
                    (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                     server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                     server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED)))
                {
                    gui_space(id);
                    buymore = gui_state(id, _("Ask for more time!"),
                                            GUI_SML, FAIL_ASK_MORE, ASK_MORE_TIME);
                }
                else if (curr_mode() == MODE_NORMAL &&
#ifdef LEVELGROUPS_INCLUDES_ZEN
                         curr_mode() != MODE_ZEN &&
#endif
                         status == GAME_TIME && !progress_extended() &&
                        (server_policy_get_d(SERVER_POLICY_EDITION) > -1 &&
                         server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                         server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED)))
                {
                    gui_space(id);
                    buymore = gui_state(id, _("Buy Mediation!"),
                                            GUI_SML, FAIL_ASK_MORE, ASK_MORE_TIME);
                }

                if (!resume_locked && fail_intro_animation_phase == 2)
                    gui_set_slide(buymore, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0, 0.8f, 0);
            }
#endif

            gui_space(id);

            if ((jd = (float) ((float) video.device_w / (float) video.device_h < (4.0f / 3.0f)) ? gui_vstack(id) : gui_harray(id)))
            {
                /*
                 * Some buttons were removed by Mojang in this future version!
                 * (e.g. death_screen.json in Minecraft Windows, Android, iOS,
                 * Xbox, Playstation, Nintendo Switch, etc.)
                 */

                if ((float) ((float) video.device_w / (float) video.device_h < (4.0f / 3.0f)))
                    fail_btns_vertical_gui_mojang(jd, wgcl_account_sync_done, respawnable, demo_saved() && ((demo_savemode == 3 && status == GAME_FALL) || (demo_savemode >= 2 && status == GAME_TIME)));
                else
                    fail_btns_horizontal_gui_mojang(jd, wgcl_account_sync_done, respawnable, demo_saved() && ((demo_savemode == 3 && status == GAME_FALL) || (demo_savemode >= 2 && status == GAME_TIME)));

                if (!resume_locked && fail_intro_animation_phase == 2)
                    gui_set_slide(jd, GUI_S | GUI_FLING | GUI_EASE_ELASTIC, 0.6, 0.8f, 0.05f);
            }

            gui_pulse(fid, 1.2f);
            gui_layout(id, 0, 0);
        }

#ifndef __EMSCRIPTEN__
        if (root_id && (id = gui_vstack(root_id)))
        {
            gui_space(id);

            if ((jd = gui_hstack(id)))
            {
                int back_btn_id = gui_back_button(jd);
                gui_space(jd);

                if (!resume_locked && fail_intro_animation_phase == 2)
                    gui_set_slide(back_btn_id, GUI_N | GUI_FLING | GUI_EASE_ELASTIC, 0.0f, 0.8f, 0.05f);
            }

            gui_layout(id, -1, +1);
        }
#endif
    }

    if (try_shatter_snd)
    {
        if (curr_mode() != MODE_CHALLENGE  &&
            curr_mode() != MODE_BOOST_RUSH &&
            curr_mode() != MODE_DAILY)
            audio_music_fade_out(0.0f);

        audio_play(AUD_UI_SHATTER, 1.0f);
    }

    return root_id ? root_id : id;
}

static int fail_enter(struct state *st, struct state *prev, int intent)
{
    /* HACK: Auto-Retry and Faster Reset. */

    const int advancedconfig_autoretry   = config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_AUTORETRY) &&
                                           game_common_superwaifu_game_installed(),
              advancedconfig_fasterreset = config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_FASTERRESET) &&
                                           game_common_superwaifu_game_installed();

    if (curr_mode() != MODE_CHALLENGE  &&
        curr_mode() != MODE_BOOST_RUSH &&
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
        curr_mode() != MODE_HARDCORE   &&
#endif
        curr_mode() != MODE_DAILY)
        audio_music_fade_out(advancedconfig_autoretry && advancedconfig_fasterreset ? 0.5f : 2.0f);

    video_clr_grab();

    /* Check if we came from a known previous state. */

    const int stat_allow_intro = prev == &st_play_loop;

    fail_intro_animation_phase =  stat_allow_intro && prev != &st_fail ? 1 :
                                 !stat_allow_intro && prev == &st_fail ? 2 : 0;

    resume = !stat_allow_intro || prev == &st_abandon;

    if (resume_locked)
        resume_locked = !stat_allow_intro || prev == &st_abandon;

#ifndef NDEBUG
    if (stat_allow_intro)
        assert(stat_allow_intro && prev != &st_fail &&
               fail_intro_animation_phase == 1 && !resume);
#endif

    /* Note the current status if we got here from elsewhere. */

    if (!resume)
    {
        fail_intro_animation_time      = 0;
        fail_intro_incidents_triggered = fail_intro_animation_phase == 1;

#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
        powerup_stop();
#endif
#ifdef MAPC_INCLUDES_CHKP
        respawnable = last_active;
#endif
        status = curr_status();
        balls_bought = 0;
    }

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    if (!advancedconfig_autoretry && fail_gui_wgcl()) return 0; else
#endif
    {
        if (fail_intro_animation_phase != 0)
            return fail_gui();

        return transition_slide(fail_gui(), 1, intent);
    }
}

static int fail_leave(struct state *st, struct state *next, int id, int intent)
{
    if (!resume_locked)
        resume_locked = next != &st_fail;

    WGCL_fail_call_incident();

    if (next == &st_null) {
#ifdef CONFIG_INCLUDES_ACCOUNT
        const int demo_savemode = config_get_d(CONFIG_ACCOUNT_SAVE);
#else
        const int demo_savemode = 2;
#endif
        if (config_cheat() ||
            (demo_saved() && ((demo_savemode == 3 && status == GAME_FALL) || (demo_savemode >= 2 && status == GAME_TIME))))
            demo_play_stop(1);
    }

    if (next == &st_null ||
        (next == &st_fail && resume_locked)) {
        gui_delete(id);
        return 0;
    }

    if (next == &st_null ||
        (next == &st_fail && resume_locked))
    {
        gui_delete(id);
        return 0;
    }

    return transition_slide(id, 0, intent);
}

static void fail_paint(int id, float t)
{
    game_client_draw(0, t);

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    if (WGCL_ST_FAIL_CheckOverlayElement()) return;
#endif

    gui_paint(id);
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (console_gui_shown()) {
        if (fail_intro_animation_phase != 1)
            console_gui_death_paint();
        else console_gui_putt_stop_paint(); /* HACK: Taken from Putt! */
    }
#endif
    if (hud_visibility() || config_get_d(CONFIG_SCREEN_ANIMATIONS))
    {
        hud_paint();
        hud_lvlname_paint();
    }
}

static void fail_timer(int id, float dt)
{
    const int advancedconfig_autoretry = config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_AUTORETRY) &&
                                         game_common_superwaifu_game_installed();
    const float fail_time_state = time_state();

    if (fail_intro_animation_phase == 1)
    {
        fail_intro_speedmultiplier = flerp(fail_intro_speedmultiplier, MIN(0.05f + (fail_time_state * 2), 1.0f), dt * 10);
        fail_intro_animation_time += dt * fail_intro_speedmultiplier;

        fail_intro_lock_now = 1;

        if (advancedconfig_autoretry) fail_call_autoretry_level(0);
        else if (fail_time_state >= 2.0f)
        {
            fail_intro_animation_phase = 2;
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
            if (!WGCL_ST_FAIL_CheckOverlayElement())
#endif
            {
                goto_state(&st_fail); return;
            }
        }
    }
    else fail_intro_speedmultiplier = 1.0f;

    if (fail_time_state >= 2.0f)
        WGCL_fail_call_incident();

    if ((status == GAME_FALL && !resume && fail_intro_lock_now && game_switchball_haveticks()) ||
        (!resume_locked && fail_intro_animation_phase == 2))
    {
        /*
         * HACK: Reworked Minecraft Bedrock Edition!:
         * Bedrock 1.21.40 - Bundles and Bravery
         */

        game_camshake_update(dt * fail_intro_speedmultiplier);
        geom_step(dt * fail_intro_speedmultiplier);
        game_server_step(dt * fail_intro_speedmultiplier);

        int record_modes    = curr_mode() != MODE_NONE;
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
        int record_campaign = !campaign_hardcore_norecordings();
#else
        int record_campaign = 1;
#endif

        game_client_sync(!resume
                      && fail_intro_animation_time < 1.0f
                      && record_modes
                      && record_campaign
                      && fail_intro_animation_phase == 1 ? demo_fp : NULL);
        game_client_blend(game_server_blend());
    }

    gui_timer(id, dt);
    hud_timer(dt);
}

static int fail_click(int b, int d)
{
    if (fail_intro_animation_phase == 1)
        return (b == SDL_BUTTON_LEFT && d) ?
               st_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 1) : 1;

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    if (WGCL_ST_FAIL_CheckOverlayElement()) return 1;
#endif

    return gui_click(b, d) ?
           st_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 1) : 1;
}

static int fail_keybd(int c, int d)
{
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    if (WGCL_ST_FAIL_CheckOverlayElement()) return 1;
#endif

    if (d)
    {
        /*
         * This is revealed in death_screen.json.
         * This methods can't use this: fail_action(GUI_BACK, 0);
         */
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return 1;

        if (config_tst_d(CONFIG_KEY_RESTART, c)
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
         && current_platform == PLATFORM_PC
#endif
            )
        {
            if (progress_same())
            {
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
                powerup_stop();
#endif
                return goto_play_level();
            }
            else
            {
                /* Can't do yet, play buzzer sound. */

                audio_play(AUD_DISABLED, 1.0f);
            }
        }
    }
    return 1;
}

static int fail_buttn(int b, int d)
{
    /*
     * HACK: Auto-Retry only.
     */

    const int advancedconfig_autoretry = config_get_d(CONFIG_ADVANCEDGAMING_GAMEPLAY_AUTORETRY) &&
                                         game_common_superwaifu_game_installed();

    if (d)
    {
        if (fail_intro_animation_phase == 1 &&
            config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
        {
            if (advancedconfig_autoretry)
                return fail_call_autoretry_level(1);

            fail_intro_animation_phase = 2;
            return goto_state(&st_fail);
        }

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        if (!WGCL_ST_FAIL_CheckOverlayElement())
#endif
        {
            int active = gui_active();

            if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
                return fail_action(gui_token(active), gui_value(active));
        }
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1

enum
{
    ZEN_SWITCH_ACCEPT = GUI_LAST
};

static int zen_warning_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case GUI_BACK:
            return exit_state(&st_fail);

        case ZEN_SWITCH_ACCEPT:
#ifdef LEVELGROUPS_INCLUDES_ZEN
            mediation_init();
            progress_reinit(MODE_ZEN);
            if (progress_same())
            {
#if NB_HAVE_PB_BOTH==1 && \
    defined(CONFIG_INCLUDES_ACCOUNT) && defined(ENABLE_POWERUP)
                powerup_stop();
#endif
                checkpoints_stop();
                return goto_play_level();
            }
            else return exit_state(&st_fail);
#endif
            break;
    }

    return 1;
}

static int zen_warning_enter(struct state *st, struct state *prev, int intent)
{
    audio_play(AUD_WARNING, 1.0f);

    int id, jd;

    if ((id = gui_vstack(0)))
    {
        gui_title_header(id, _("Warning!"), GUI_MED, GUI_COLOR_RED);
        gui_space(id);
        gui_multi(id, _("If you switch to Zen Mode,\n"
                        "all Achievements will disabled!\n"
                        "Are you sure want to DO that?"),
                      GUI_SML, GUI_COLOR_WHT);
        gui_space(id);

        if ((jd = gui_harray(id)))
        {
            gui_start(jd, _("Cancel"), GUI_SML, GUI_BACK, 0);
            gui_state(jd, _("Switch"), GUI_SML, ZEN_SWITCH_ACCEPT, 0);
        }
    }

    gui_layout(id, 0, 0);

    return transition_slide(id, 1, intent);
}

static int zen_warning_keybd(int c, int d)
{
    if (d)
    {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return zen_warning_action(GUI_BACK, 0);
    }
    return 1;
}

static int zen_warning_buttn(int b, int d)
{
    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return zen_warning_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return zen_warning_action(GUI_BACK, 0);
    }
    return 1;
}

#endif

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1

#define ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT 25

enum
{
    ASK_MORE_GET_COINS = GUI_LAST,
    ASK_MORE_GET_GEMS,
    ASK_MORE_RAISE_GEMS,
    ASK_MORE_ACCEPT,
    ASK_MORE_BUY
};

int ask_more_purchased(struct state *ok_state);

static int ask_more_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case GUI_BACK:
            ask_more_target = ASK_MORE_DISABLED;
            return exit_state(&st_fail);

        case ASK_MORE_GET_COINS:
            return goto_shop_iap(0, &st_fail, ask_more_purchased, 0, val, 0, 0);

#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1
        case ASK_MORE_GET_GEMS:
#ifdef __EMSCRIPTEN__
            EM_ASM({ Neverball.showIAP_Gems(); }); return 1
#else
            return goto_shop_iap(0, &st_fail, ask_more_purchased, 0, val, 1, 0);
#endif
#endif

        case ASK_MORE_RAISE_GEMS:
            return goto_raise_gems(&st_fail, ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT);

        case ASK_MORE_ACCEPT:
            video_set_grab(1);

            if (curr_mode() != MODE_CHALLENGE && curr_mode() != MODE_BOOST_RUSH && curr_mode() != MODE_DAILY)
                audio_music_fade_in(0.5f);

            game_extend_time(val);

            ask_more_target = ASK_MORE_DISABLED;

            return exit_state(&st_play_loop);

        case ASK_MORE_BUY:
#ifdef CONFIG_INCLUDES_ACCOUNT
#ifdef LEVELGROUPS_INCLUDES_ZEN
            if (account_get_d(ACCOUNT_DATA_WALLET_COINS) >= 120 &&
                ask_more_target == ASK_MORE_TIME)
            {
                audio_play("snd/buyproduct.ogg", 1.0f);
                account_wgcl_do_add(-120, 0, 0, 0, 0, 0);
                account_set_d(ACCOUNT_PRODUCT_MEDIATION, 1);
                account_wgcl_save();

                progress_exit();
                mediation_init();
                progress_init(MODE_ZEN);
                if (progress_same())
                {
                    checkpoints_stop();
                    return goto_play_level();
                }
                else return exit_state(&st_fail);
            }
            else if (account_get_d(ACCOUNT_DATA_WALLET_GEMS) >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT &&
                    ask_more_target == ASK_MORE_TIME)
            {
                audio_play("snd/buyproduct.ogg", 1.0f);
                account_wgcl_do_add(130, -50, 0, 0, 0, 0);
                account_set_d(ACCOUNT_PRODUCT_MEDIATION, 1);
                account_wgcl_save();

                progress_exit();
                mediation_init();
                progress_init(MODE_ZEN);
                if (progress_same())
                {
                    checkpoints_stop();
                    ask_more_target = ASK_MORE_DISABLED;
                    return goto_play_level();
                }
                else return exit_state(&st_fail);
            }
#endif
            else if (account_get_d(ACCOUNT_DATA_WALLET_GEMS) >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT &&
                 ask_more_target == ASK_MORE_BALLS)
            {
                audio_play("snd/buyproduct.ogg", 1.0f);

                account_wgcl_do_add(0, -ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT, 0, 0, 0, 0);
                account_wgcl_save();

                progress_buy_balls(1);

                balls_bought = 1;

                if (last_active && status == GAME_FALL)
                    return exit_state(&st_fail);
                else if (progress_same())
                    return goto_play_level();
                else return exit_state(&st_fail);
            }
#endif
            break;
    }

    return 1;
}

static int ask_more_enter(struct state *st, struct state *prev, int intent)
{
#ifdef CONFIG_INCLUDES_ACCOUNT
    int coinwallet = account_get_d(ACCOUNT_DATA_WALLET_COINS);
    int gemswallet = account_get_d(ACCOUNT_DATA_WALLET_GEMS);
#else
    int coinwallet = 0;
    int gemswallet = 0;
#endif

    int topbar;
    int id, jd;

    if ((id = gui_vstack(0)))
    {
#ifdef CONFIG_INCLUDES_ACCOUNT
        if ((topbar = gui_hstack(id)))
        {
            gui_filler(topbar);

            if (curr_mode() == MODE_NORMAL)
            {
                char coinsattr[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(coinsattr, sizeof (coinsattr),
#else
                sprintf(coinsattr,
#endif
                        "%s: %i", _("Coins"), coinwallet);
                gui_label(topbar, coinsattr, GUI_SML, gui_wht, gui_yel);
            }

            if (progress_dead())
            {
                char gemsattr[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(gemsattr, sizeof (gemsattr),
#else
                sprintf(gemsattr,
#endif
                        "%s: %i", _("Gems"), gemswallet);
                gui_label(topbar, gemsattr, GUI_SML, gui_wht, gui_cya);
            }

            gui_filler(topbar);
        }

        gui_space(id);
#endif

        int allow_raisegems = ask_more_target == ASK_MORE_BALLS;

        if (ask_more_target == ASK_MORE_BALLS)
        {
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1
            if (gemswallet >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT ||
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP))
#else
            if (gemswallet >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT)
#endif
                gui_title_header(id, _("Buy balls?"), GUI_MED, gui_gry, gui_red);
            else if (allow_raisegems)
                gui_title_header(id, _("Raise gems!"), GUI_MED, gui_gry, gui_red);
            else gui_title_header(id, _("Sorry!"), GUI_MED, gui_gry, gui_red);
        }
        else
        {
            if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) &&
                server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP) &&
                !progress_extended())
                gui_title_header(id, _("Ask for more time?"),
                                     GUI_MED, gui_gry, gui_red);
            else if (coinwallet >= 120 ||
                     (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                      server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) &&
                      server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP)))
                gui_title_header(id, _("Buy Mediation?"),
                                     GUI_MED, gui_gry, gui_red);
            else
                gui_title_header(id, _("Sorry!"),
                                     GUI_MED, gui_gry, gui_red);
        }

        gui_space(id);

        if (ask_more_target == ASK_MORE_BALLS)
        {
            if (gemswallet >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT)
            {
                if (last_active)
                    gui_multi(id, _("You want to buy more balls\n"
                                    "and respawn from checkpoint?\n \n"
                                    "You need 25 gems from your wallet!"),
                                  GUI_SML, GUI_COLOR_WHT);
                else gui_multi(id, _("You want to buy more balls\n"
                                     "and restart the level\n \n"
                                     "You need 25 gems from your wallet!"),
                                   GUI_SML, GUI_COLOR_WHT);
            }
            else if (allow_raisegems
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1
                || server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP)
#endif
                )
            {
                char gemsattr[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(gemsattr, sizeof (gemsattr),
#else
                sprintf(gemsattr,
#endif
                        FAIL_ERROR_BUYBALLS_RAISEGEMS, gemswallet);

                gui_multi(id, gemsattr, GUI_SML, GUI_COLOR_WHT);
            }
            else gui_multi(id, _("You don't have enough gems\n"
                                 "to buy more balls!"),
                               GUI_SML, GUI_COLOR_WHT);
        }
        else
        {
            if (curr_mode() == MODE_NORMAL && coinwallet >= 120 &&
                !progress_extended() &&
                (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                 server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) &&
                 server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP)))
                gui_multi(id, _("If you want to extend more time, then\n"
                                "please buy the mediation for 120 coins.\n"
                                "Once you've bought, you will not be able\n"
                                "to unlock achievements."),
                              GUI_SML, GUI_COLOR_WHT);
            else if (curr_mode() == MODE_NORMAL && coinwallet >= 120 &&
                     progress_extended() &&
                     (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                      server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) &&
                      server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP)))
                gui_multi(id, _("Buy the mediation for 120 coins or 50 Gems?\n"
                                "You will not be able to unlock achievements."),
                              GUI_SML, GUI_COLOR_WHT);
            else if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                     server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_MANAGED) &&
                     server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP))
                gui_multi(id, _("You need at least 120 coins to buy Mediation,\n"
                                "but you can purchase from coin shop."),
                              GUI_SML, GUI_COLOR_WHT);
            else if (!progress_extended())
                gui_multi(id, _("Are you sure want to extend\n"
                                "more time to finish the level?"),
                              GUI_SML, GUI_COLOR_WHT);
            else gui_multi(id, _("You don't have enough coins\n"
                                 "to buy Mediation!"),
                               GUI_SML, GUI_COLOR_WHT);
        }

        gui_space(id);

        if (ask_more_target == ASK_MORE_BALLS)
        {
            if ((jd = gui_harray(id)))
            {
                if (gemswallet >= ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT)
                {
                    gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                    gui_state(jd, _("Buy now!"), GUI_SML, ASK_MORE_BUY, 0);
                }
                else if (allow_raisegems ||
                         (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                          server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP)))
                {
                    gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                    gui_state(jd, _("Raise gems"),
                                  GUI_SML, ASK_MORE_RAISE_GEMS, 0);

                    if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                        server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP))
                        gui_state(jd, _("Get gems!"),
                                      GUI_SML, ASK_MORE_GET_GEMS, ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT);
                }
                else gui_start(jd, _("OK"), GUI_SML, GUI_BACK, 0);
            }
        }
        else
        {
            if ((jd = gui_harray(id)))
            {
                int extendvalue = 10;
                char approveattr[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(approveattr, sizeof (approveattr),
#else
                sprintf(approveattr,
#endif
                        _("Extend (+%ds)"), extendvalue);

                if (curr_mode() == MODE_NORMAL)
                {
                    if (coinwallet >= 120)
                    {
                        gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                        if (!progress_extended())
                            gui_state(jd, approveattr,
                                          GUI_SML, ASK_MORE_ACCEPT, extendvalue);
                        gui_state(jd, _("Purchase"), GUI_SML, ASK_MORE_BUY, 0);
                    }
                    if (gemswallet >= 50)
                    {
                        gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                        if (!progress_extended())
                            gui_state(jd, approveattr,
                                          GUI_SML, ASK_MORE_ACCEPT, extendvalue);
                        gui_state(jd, _("Purchase"), GUI_SML, ASK_MORE_BUY, 0);

                        if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                            server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP))
                            gui_state(jd, _("Get coins!"),
                                          GUI_SML, ASK_MORE_GET_COINS, 120);
                    }
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1
                    else if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                             server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP))
#else
                    else if (server_policy_get_d(SERVER_POLICY_SHOP_ENABLED) &&
                             server_policy_get_d(SERVER_POLICY_SHOP_ENABLED_IAP) &&
                             !progress_extended())
#endif
                    {
                        gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                        if (!progress_extended())
                            gui_state(jd, approveattr,
                                          GUI_SML, ASK_MORE_ACCEPT, extendvalue);
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1
                        gui_state(jd, _("Get gems!"),
                                      GUI_SML, ASK_MORE_GET_GEMS, 50);
#endif
                    }
                    else
                        gui_start(jd, _("OK"), GUI_SML, GUI_BACK, 0);
                }
                else if (!progress_extended())
                {
                    gui_start(jd, _("No, thanks!"), GUI_SML, GUI_BACK, 0);
                    gui_state(jd, approveattr, GUI_SML, ASK_MORE_ACCEPT, extendvalue);
                }
                else gui_start(jd, _("OK"), GUI_SML, GUI_BACK, 0);
            }
        }
    }

    gui_layout(id, 0, 0);
    return transition_slide(id, 1, intent);
}

static int ask_more_keybd(int c, int d)
{
    if (d)
    {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return ask_more_action(GUI_BACK, 0);
    }
    return 1;
}

static int ask_more_buttn(int b, int d)
{
    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return ask_more_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return ask_more_action(GUI_BACK, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

struct state st_raise_gems;

static struct state *st_returnable;

static float score_count_anim_time;
static int   score_count_anim_index;
static int   score_count_anim_locked;

static int raisegems_dst_amount = ST_FAIL_CHALLENGE_GEMS_COST_DEFAULT;
static int raisegems_working = 0;
static int gui_count_ids[4], num_amounts_curr[4], num_amounts_dst[4];

enum
{
    RAISEGEMS_START = GUI_LAST,
    RAISEGEMS_IAP,
    RAISEGEMS_BANKRUPTCY
};

int goto_raise_gems(struct state *returnable, int mingems)
{
    st_returnable = returnable;
    raisegems_dst_amount = mingems;

    return goto_state(&st_raise_gems);
}

static int raise_gems_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    int gems_final_resale = 0;

    switch (tok)
    {
        case GUI_BACK:
            raisegems_working = 0;
            return exit_state(st_returnable);
            break;

        case RAISEGEMS_START:
            if (progress_raise_gems(1, raisegems_dst_amount,
                                       &num_amounts_dst[0],
                                       &num_amounts_dst[1],
                                       &num_amounts_dst[2],
                                       &num_amounts_dst[3]))
            {
                raisegems_working = 1;
                goto_state(curr_state());
            }
            break;

        case RAISEGEMS_IAP:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifdef __EMSCRIPTEN__
            EM_ASM({ Neverball.showIAP_Gems(); }); return 1;
#else
            return goto_shop_iap(&st_raise_gems, st_returnable, 0, 0, val, 1, 0);
#endif
#endif
            break;

        case RAISEGEMS_BANKRUPTCY:
            gems_final_resale = progress_raise_gems(0, raisegems_dst_amount,
                                                       &num_amounts_dst[0],
                                                       &num_amounts_dst[1],
                                                       &num_amounts_dst[2],
                                                       &num_amounts_dst[3]);
            account_wgcl_do_set(num_amounts_dst[0],
                                gems_final_resale - raisegems_dst_amount,
                                account_get_d(ACCOUNT_CONSUMEABLE_EXTRALIVES),
                                num_amounts_dst[1],
                                num_amounts_dst[2],
                                num_amounts_dst[3]);
            return goto_exit(); break;
    }

    return 1;
}

static int raise_gems_working_gui(void)
{
    int id, jd, kd;

    if ((id = gui_vstack(0)))
    {
        /* Build the top bar. */

        if ((jd = gui_harray(id)))
        {
            gui_count_ids[0] = gui_count(jd, ACCOUNT_WALLET_MAX_COINS,
                                             GUI_MED);
            gui_label(jd, _("Coins"), GUI_SML, GUI_COLOR_WHT);
        }

        gui_set_rect(jd, GUI_ALL);
        gui_space(id);

        /* Build the powerup panel. */

        if ((jd = gui_vstack(id)))
        {
            if ((kd = gui_harray(jd)))
            {
                gui_count_ids[1] = gui_count(kd, 1000, GUI_MED);
                gui_label(kd, _("Earninator"), GUI_SML, GUI_COLOR_WHT);
            }

            if ((kd = gui_harray(jd)))
            {
                gui_count_ids[2] = gui_count(kd, 1000, GUI_MED);
                gui_label(kd, _("Floatifier"), GUI_SML, GUI_COLOR_WHT);
            }

            if ((kd = gui_harray(jd)))
            {
                gui_count_ids[3] = gui_count(kd, 1000, GUI_MED);
                gui_label(kd, _("Speedifier"), GUI_SML, GUI_COLOR_WHT);
            }
        }
        gui_set_rect(jd, GUI_ALL);
    }

    for (int i = 0; i < 4; i++)
        gui_set_count(gui_count_ids[i], num_amounts_curr[i]);

    gui_layout(id, 0, 0);
    return id;
}

static int raise_gems_prepare_gui(void)
{
    int id, jd, kd;
    int estimated_prices[4] = { 0, 0, 0, 0 };

    static int show_estimate_amount = 0;

    num_amounts_curr[0] = account_get_d(ACCOUNT_DATA_WALLET_COINS);
    num_amounts_curr[1] = account_get_d(ACCOUNT_CONSUMEABLE_EARNINATOR);
    num_amounts_curr[2] = account_get_d(ACCOUNT_CONSUMEABLE_FLOATIFIER);
    num_amounts_curr[3] = account_get_d(ACCOUNT_CONSUMEABLE_SPEEDIFIER);

    int raisegems_eta = progress_raise_gems(0, raisegems_dst_amount,
                                               &num_amounts_dst[0],
                                               &num_amounts_dst[1],
                                               &num_amounts_dst[2],
                                               &num_amounts_dst[3]);

    int allow_raise =
        raisegems_eta + account_get_d(ACCOUNT_DATA_WALLET_GEMS) >= raisegems_dst_amount;

    int pay_debt_ready = account_get_d(ACCOUNT_DATA_WALLET_GEMS) >= raisegems_dst_amount;

    const char details_names[4][16] =
    {
        N_("Coins"),
        N_("Earninator"),
        N_("Floatifier"),
        N_("Speedifier"),
    };

    const GLubyte *details_colors[4] =
    {
        gui_yel,
        gui_red,
        gui_blu,
        gui_grn
    };

    if ((id = gui_vstack(0))) {
        char infoattr_full[MAXSTR], infoattr0[MAXSTR];

        const char *bankrupt_str0 = _("Your debt of %d gems exceeds your net-worth.");
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) && ENABLE_IAP==1 && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        const char *bankrupt_str1 = _("You may attempt to increasing through skillful payers.");
        const char *bankrupt_str2 = _("You may declare bankruptcy or you may attempt to\n"
                                      "avoid bankruptcy through skillful payers.");
#else
        const char *bankrupt_str1 = "";
        const char *bankrupt_str2 = _("You may declare bankruptcy.");
#endif

        const char *paydebt_ready_str = _("You now have enough cash\n"
                                          "to pay your debt of %d gems.\n"
                                          "Go back to continue playing!");

        if (allow_raise)
        {
            if (pay_debt_ready)
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(infoattr_full, sizeof(infoattr_full),
#else
                sprintf(infoattr_full,
#endif
                        paydebt_ready_str, raisegems_dst_amount);
            else SAFECPY(infoattr_full, _("If you sell some items, then you can raise gems."));
        }
        else
        {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(infoattr0, sizeof (infoattr0),
#else
            sprintf(infoattr0,
#endif
                    bankrupt_str0, raisegems_dst_amount);

            SAFECPY(infoattr_full, infoattr0);

            if (curr_mode() == MODE_CHALLENGE  ||
                curr_mode() == MODE_BOOST_RUSH ||
                curr_mode() == MODE_DAILY)
            {
                SAFECAT(infoattr_full, "\n");
                SAFECAT(infoattr_full, bankrupt_str2);
            }
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) && ENABLE_IAP==1 && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            else
            {
                SAFECAT(infoattr_full, "\n");
                SAFECAT(infoattr_full, bankrupt_str1);
            }
#endif
        }

        if (!pay_debt_ready && ((float) video.device_w / (float) video.device_h) > (4.0f / 3.0f))
        {
            gui_multi(id, infoattr_full, GUI_SML,
                      allow_raise ? gui_wht : gui_red,
                      allow_raise ? gui_cya : gui_red);
            gui_space(id);
        }

        if ((jd = gui_hstack(id)))
        {
            gui_filler(jd);

            if (!pay_debt_ready)
                if ((kd = gui_vstack(jd)))
                {
                    for (int i = 0; i < 4; i++)
                    {
                        if (num_amounts_curr[i] - num_amounts_dst[i] < 0 ||
                            num_amounts_dst[i] < 0)
                        {
                            estimated_prices[i] = 0;
                            continue;
                        }

                        estimated_prices[i] = i == 0 ?
                                              ROUND(num_amounts_dst[i] / 10) :
                                              ROUND(num_amounts_dst[i] * 38);

                        if (num_amounts_dst[i] > 0)
                        {
                            char paramattr[MAXSTR];
                            const char *converse_text = i == 0 ?
                                                        N_("Gems") :
                                                        N_("Coins");

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                            sprintf_s(paramattr, sizeof (paramattr),
#else
                            sprintf(paramattr,
#endif
                                    "%d %s " GUI_TRIANGLE_RIGHT " %d %s",
                                    (num_amounts_dst[i]), _(details_names[i]),
                                    estimated_prices[i], _(converse_text));

                            gui_label(kd, paramattr,
                                          GUI_SML, gui_wht, details_colors[i]);

                            show_estimate_amount += 1;
                        }
                        else estimated_prices[i] = 0;
                    }

                    if (show_estimate_amount == 0)
                        gui_label(kd, _("No estimated amount"),
                                      GUI_SML, GUI_COLOR_RED);

                    gui_filler(kd);

                    if (num_amounts_dst[0] < 0)
                    {
                        char coinaddattr[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                        sprintf_s(coinaddattr, sizeof (coinaddattr),
#else
                        sprintf(coinaddattr,
#endif
                                _("You'll get %d coins"),
                                num_amounts_dst[0] * -1);
                        gui_label(kd, coinaddattr,
                                      GUI_SML, gui_wht, gui_yel);
                    }

                    char elemattr[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(elemattr, sizeof (elemattr),
#else
                    sprintf(elemattr,
#endif
                            _("ETA: %d Gems"),
                            raisegems_eta);
                    gui_label(kd, elemattr,
                                  GUI_SML, gui_wht, gui_cya);
                }

            if (((float) video.device_w / (float) video.device_h) > (4.0f / 3.0f) || pay_debt_ready)
            {
                if (!pay_debt_ready) gui_space(jd);

                gui_image(jd, pay_debt_ready ? "gui/advisers/payment_ready.png" :
                              allow_raise    ? "gui/advisers/raising_gems.png"
                                             : "gui/advisers/payment_due.png",
                              7 * video.device_h / 16, 7 * video.device_h / 16);
            }

            gui_filler(jd);
        }

        if (pay_debt_ready)
        {
            gui_space(id);
            gui_multi(id, infoattr_full, GUI_SML, gui_wht, gui_cya);
        }

        gui_space(id);

        if ((jd = ((float) video.device_w / (float) video.device_h) > (4.0f / 3.0f) ? gui_harray(id) : gui_vstack(id)))
        {
            int tmp_startbtn_id = gui_start(jd, _("Let's do this!"),
                                                GUI_SML, RAISEGEMS_START, 0);

            if (pay_debt_ready && tmp_startbtn_id)
            {
                gui_set_label(tmp_startbtn_id, _("Back"));
                gui_set_state(tmp_startbtn_id, GUI_BACK, 0);
            }
            else if (!allow_raise && tmp_startbtn_id)
            {
#if (NB_STEAM_API==1 || NB_EOS_SDK==1) || ENABLE_IAP==1 && \
    !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
                gui_set_label(tmp_startbtn_id, _("Get gems!"));
                gui_set_state(tmp_startbtn_id, RAISEGEMS_IAP,
                                               raisegems_dst_amount);
#else
                gui_set_state(tmp_startbtn_id, GUI_NONE, 0);
                gui_set_color(tmp_startbtn_id, GUI_COLOR_GRY);
#endif
            }

            if ((curr_mode() == MODE_CHALLENGE  ||
                 curr_mode() == MODE_BOOST_RUSH ||
                 curr_mode() == MODE_DAILY) &&
                !allow_raise && !pay_debt_ready)
                gui_state(jd, _("Bankruptcy"),
                              GUI_SML, RAISEGEMS_BANKRUPTCY, 0);

            if (!pay_debt_ready)
                gui_state(jd, _("Cancel"), GUI_SML, GUI_BACK, 0);
        }
    }

    gui_layout(id, 0, 0);
    return id;
}

static int raise_gems_enter(struct state *st, struct state *prev, int intent)
{
    score_count_anim_time  = 0.2f;
    score_count_anim_index = 0;

    return transition_slide(raisegems_working ? raise_gems_working_gui() :
                                                raise_gems_prepare_gui(),
                            1, intent);
}

static void raise_gems_timer(int id, float dt)
{
    static float t = 0.0f;
    static float time_state_tofinish = 3.0f;

    if (time_state() > 1.0f)
        t += dt;

    while (time_state() > 1.0f &&
           t > 0.05f && raisegems_working && !st_global_animating())
    {
        for (int i = 0; i < 4; i++)
        {
            if (num_amounts_dst[i] > 0)
            {
                num_amounts_curr[i]--;
                num_amounts_dst[i]--;

                gui_set_count(gui_count_ids[i], num_amounts_curr[i]);
                gui_pulse(gui_count_ids[i], 1.1f);

                time_state_tofinish = time_state() + 3.0f;
            }
            else if (num_amounts_dst[i] < 0)
            {
                num_amounts_curr[i]++;
                num_amounts_dst[i]++;

                gui_set_count(gui_count_ids[i], num_amounts_curr[i]);
                gui_pulse(gui_count_ids[i], 1.1f);

                time_state_tofinish = time_state() + 3.0f;
            }
        }

#if NB_HAVE_PB_BOTH==1
        if (time_state_tofinish - 3 >= time_state() - 0.05f)
        {
            score_count_anim_time += 0.05f;

            if (score_count_anim_locked && score_count_anim_time > 0.2f)
                score_count_anim_locked = 0;

            while (score_count_anim_time > 0.2f)
            {
                score_count_anim_time -= 0.2f;

                if (score_count_anim_index == 0 && !score_count_anim_locked)
                {
                    audio_play("snd/rank_countdown_1.ogg", 1.0f);
                    score_count_anim_locked = 1;
                    score_count_anim_index = 1;
                }
                if (score_count_anim_index == 1 && !score_count_anim_locked)
                {
                    audio_play("snd/rank_countdown_2.ogg", 1.0f);
                    score_count_anim_locked = 1;
                    score_count_anim_index = 0;
                }
            }
        }
#endif

        t -= 0.05f;
    }

    gui_timer(id, dt);

    if (time_state() > time_state_tofinish &&
        raisegems_working && !st_global_animating())
    {
        raisegems_working = 0;
        exit_state(curr_state());
    }
}

static int raise_gems_keybd(int c, int d)
{
    if (d && !raisegems_working)
    {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return raise_gems_action(GUI_BACK, 0);
    }
    return 1;
}

static int raise_gems_buttn(int b, int d)
{
    if (d && !raisegems_working)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return raise_gems_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return raise_gems_action(GUI_BACK, 0);
    }
    return 1;
}

#endif

/*---------------------------------------------------------------------------*/

int ask_more_purchased(struct state *ok_state)
{
#ifdef CONFIG_INCLUDES_ACCOUNT
    if (ask_more_target == ASK_MORE_BALLS)
    {
        int gemswallet = account_get_d(ACCOUNT_DATA_WALLET_GEMS);

        if (gemswallet >= raisegems_dst_amount)
        {
            balls_bought++;
            account_wgcl_do_add(0, -raisegems_dst_amount, 1, 0, 0, 0);
            progress_buy_balls(1);
        }

        account_wgcl_save();
#ifdef MAPC_INCLUDES_CHKP
        if (last_active && status == GAME_FALL)
            return exit_state(&st_fail);
        else
#endif
        if (progress_same())
            return goto_play_level();
        else return exit_state(&st_fail);
    }
    else if (ask_more_target == ASK_MORE_TIME)
    {
        account_wgcl_do_add(-120, 0, 0, 0, 0, 0);
        account_wgcl_save();

        return exit_state(&st_zen_warning);
    }

    return exit_state(st_returnable);
#else
    /* IMPOSSIBRU! */

    return exit_state(&st_fail);
#endif
}

/*---------------------------------------------------------------------------*/

struct state st_fail = {
    fail_enter,
    fail_leave,
    fail_paint,
    fail_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    fail_keybd,
    fail_buttn
};

#if NB_HAVE_PB_BOTH==1

struct state st_zen_warning = {
    zen_warning_enter,
    shared_leave,
    shared_paint,
    shared_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    zen_warning_keybd,
    zen_warning_buttn
};

struct state st_ask_more = {
    ask_more_enter,
    shared_leave,
    shared_paint,
    shared_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    ask_more_keybd,
    ask_more_buttn
};

struct state st_raise_gems = {
    raise_gems_enter,
    shared_leave,
    shared_paint,
    raise_gems_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    raise_gems_keybd,
    raise_gems_buttn
};

#endif
