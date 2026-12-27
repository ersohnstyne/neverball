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

#include <string.h>

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#include "gui.h"
#include "transition.h"
//#include "hud.h"
//#include "set.h"
#include "binary.h"
//#include "demo.h"
//#include "progress.h"
//#include "audio.h"
//#include "config.h"
#include "util.h"
#include "common.h"
#include "demo_dir.h"
//#include "video.h"
//#include "geom.h"
//#include "vec3.h"
#include "text.h"
#include "log.h"

//#if NB_HAVE_PB_BOTH==1
//#include "game_sha256.h"
//#endif

//#include "game_common.h"
//#include "game_client.h"
//#include "game_server.h"
//#include "game_proxy.h"

#include "st_play_sync.h"

#include "st_demo.h"
#include "st_title.h"
#include "st_shared.h"
#include "st_conf.h"
#include "../putt/st_all.h"

#if (_WIN32 && _MSC_VER) && NB_HAVE_PB_BOTH==1
#include "st_operator.h"
#endif

#if defined(__WII__)
/* We're using SDL 1.2 on Wii, which has SDLKey instead of SDL_Keycode. */
typedef SDLKey SDL_Keycode;
#endif

/*---------------------------------------------------------------------------*/

<<<<<<< HEAD
static int switchball_useable(void)
{
    const SDL_Keycode k_auto = config_get_d(CONFIG_KEY_CAMERA_TOGGLE);
    const SDL_Keycode k_cam1 = config_get_d(CONFIG_KEY_CAMERA_1);
    const SDL_Keycode k_cam2 = config_get_d(CONFIG_KEY_CAMERA_2);
    const SDL_Keycode k_cam3 = config_get_d(CONFIG_KEY_CAMERA_3);
    const SDL_Keycode k_caml = config_get_d(CONFIG_KEY_CAMERA_L);
    const SDL_Keycode k_camr = config_get_d(CONFIG_KEY_CAMERA_R);
=======
#define DEMO_STEP 10
#define DEMO_DATE_FORMAT _("%b %d %Y, %I:%M:%S %p")
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73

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

/* For manual fast forwards and scaning locations */
static int filter_cmd(const union cmd *cmd)
{
    return (cmd ? cmd->type != CMD_SOUND : 1);
}

/*---------------------------------------------------------------------------*/

struct state st_demo_restricted;
struct state st_demo_end;
struct state st_demo_del;
struct state st_demo_compat;
struct state st_demo_look;

/*---------------------------------------------------------------------------*/

#define DEMO_STEP 10
#define DEMO_DATE_FORMAT _("%b %d %Y, %I:%M:%S %p")

static Array demo_items;
/*
 * This variable name will be redirected to demo_items for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `demo_items` to `items`.
 */
#define items demo_items

static int is_opened = 0;

static int first = 0;
static int total = 0;
static int last  = 0;
static int availibility = 0;

static int selected    = 0;
static int last_viewed = 0;

static int order_by_id = 0;

static int allow_exact_versions = 0;

/*---------------------------------------------------------------------------*/

static int st_demo_version_read(fs_file fp, struct demo *d)
{
    const int demo_file_magic   = get_index(fp);
    const int demo_file_version = get_index(fp);

    if (demo_file_magic == DEMO_MAGIC) return 0;

    if (demo_file_version > DEMO_VERSION)
    {
        demo_requires_update = 1;
        return 0;
    }

    return 1;
}

/*---------------------------------------------------------------------------*/

static int stat_limit_busy = 0;
static int stat_max = 0;

static int time_max_minutes = 0;
static int time_limit_minutes = 10;

static char *reported_player_name;
static char *reported_status;

static int get_max_game_stat()
{
    return stat_max;
}

static void set_max_game_stat(int curr_stat)
{
    stat_max = curr_stat;
}

static int get_limit_game_stat()
{
    return config_get_d(CONFIG_ACCOUNT_LOAD);
}

static void set_replay_report(char *target_player_name, const char *target_status)
{
    reported_player_name = target_player_name;

    if (reported_status)
    {
        free(reported_status);
        reported_status = NULL;
    }

    reported_status = strdup(target_status);
}

/*---------------------------------------------------------------------------*/

static void demo_shared_fade(float alpha)
{
    hud_set_alpha(alpha);
}

/*---------------------------------------------------------------------------*/

enum
{
    DEMO_PLAY = GUI_LAST,
    DEMO_SELECT,
    DEMO_ORDER_BY,
    DEMO_UPGRADE_LIMIT,
    DEMO_DELETE
};

#if _WIN32 && _MSC_VER
static int win32_demo_is_video_file(const char *filename)
{
    return /* Audio Visual Interleave */
        str_ends_with(filename, ".avi") ||

        /* MP4 Video file */
        str_ends_with(filename, ".mp4")  ||
        str_ends_with(filename, ".m4v")  ||
        str_ends_with(filename, ".mp4v") ||
        str_ends_with(filename, ".3g2")  ||
        str_ends_with(filename, ".3gp2") ||
        str_ends_with(filename, ".3gp")  ||
        str_ends_with(filename, ".3gpp") ||

        /* QuickTime Movie file */
        str_ends_with(filename, ".mov") ||

        /* WEBM */
        str_ends_with(filename, ".webm");
}
#endif

static void demo_select(int i);

static int demo_manual_hotreload = 0;

static int demo_action(int tok, int val)
{
    GAMEPAD_GAMEMENU_ACTION_SCROLL(GUI_PREV, GUI_NEXT, DEMO_STEP);

    switch (tok)
    {
        case GUI_BACK:
            return exit_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));

        case GUI_PREV:
            first = MAX(first - DEMO_STEP, 0);

            return exit_state(&st_demo);
            break;

<<<<<<< HEAD
        case GUI_NEXT:
            first = MIN(first + DEMO_STEP, total - 1);
=======
    case DEMO_SELECT:
        demo_select(val);
        break;

    case DEMO_ORDER_BY:
        config_tgl_d(CONFIG_REPLAY_ORDER_BY);
        demo_dir_sort(items, config_get_d(CONFIG_REPLAY_ORDER_BY));
        first = 0;
        goto_state(&st_demo);
        break;
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73

            return goto_state(&st_demo);
            break;

        case DEMO_UPGRADE_LIMIT:
            if (val)
            {
#ifndef DEMO_QUARANTINED_MODE
                config_set_d(CONFIG_ACCOUNT_LOAD, 3);
                config_save();
#endif
            }
            else
            {
                config_set_d(CONFIG_ACCOUNT_LOAD, 2);
                config_save();
            }
            break;

        case DEMO_SELECT:
            demo_select(val);
            break;

        case DEMO_ORDER_BY:
            config_tgl_d(CONFIG_REPLAY_ORDER_BY);
            demo_dir_sort(demo_items, config_get_d(CONFIG_REPLAY_ORDER_BY));
            first = 0;
            demo_manual_hotreload = 1;
            return goto_state(&st_demo);
            break;

        case DEMO_PLAY:
        {
            if (val != selected)
                return 1;

            struct demo *df;

            if (!DEMO_CHECK_GET(df, demo_items, selected < total ? selected : 0))
#if (_WIN32 && _MSC_VER)
            {
                if (selected >= total) return 1;

                /* Windows 11 Exclusive! */

                const char *demo_path = DIR_ITEM_GET(demo_items, selected)->path;

                char out_cmd_buf[MAXSTR];
                sprintf_s(out_cmd_buf, sizeof (out_cmd_buf), "explorer %s\\Replays\\%s", fs_get_write_dir(), base_name(demo_path));

                if (win32_demo_is_video_file(demo_path))
                    system(out_cmd_buf);

                return 1;
            }
#else
                return 1;
#endif

            stat_limit_busy = 1;

            switch (df->status)
            {
                case GAME_GOAL: set_max_game_stat(1); break;
                case GAME_FALL: set_max_game_stat(3); break;
                default:        set_max_game_stat(2);
            }

            time_max_minutes = df->timer / 6000;

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
            time_limit_minutes = df->mode == MODE_CAMPAIGN ? 60 : 10;
#else
            time_limit_minutes = 10;
#endif

            stat_limit_busy = 0;

            /* Make sure, that the status limit is underneath it. */
#if (_WIN32 && _MSC_VER) && NB_HAVE_PB_BOTH==1
            if (!config_cheat() &&
                (get_max_game_stat() > get_limit_game_stat() ||
                time_max_minutes > time_limit_minutes))
#else
            if (get_max_game_stat() > get_limit_game_stat() ||
                time_max_minutes > time_limit_minutes)
#endif
            {
                /* Max status exceeds limits! Set reported replay. */
                set_replay_report(df->player, status_to_str(df->status));

                /* Stop execution. */
                return goto_state(&st_demo_restricted);
            }

            const char *demo_path = DIR_ITEM_GET(demo_items, selected)->path;

            if (df)
            {
#if (_WIN32 && _MSC_VER) && NB_HAVE_PB_BOTH==1
                if (config_cheat()) {
                    const time_t date_curr_time = time(0);

                    struct tm date_expected = {0};
                    localtime_s(&date_expected, &df->date);

                    struct tm date_curr = {0};
                    localtime_s(&date_curr, &date_curr_time);

                    if (date_curr.tm_year != date_expected.tm_year ||
                        date_curr.tm_mon  != date_expected.tm_mon)
                    {
                        if (date_curr.tm_year != date_expected.tm_year)
                            log_errorf("%s: Replay file in emergency management center (WGCL Operator) is invalid with the current year!: Current: %d; Expected: %d\n", demo_path, date_curr.tm_year + 1, date_expected.tm_year + 1);
                        else if (date_curr.tm_mon != date_expected.tm_mon)
                            log_errorf("%s: Replay file in emergency management center (WGCL Operator) is invalid with the current month!: Current: %d; Expected: %d\n", demo_path, date_curr.tm_mon + 1, date_expected.tm_mon + 1);

                        return 1;
                    }

                    if (df->status != GAME_GOAL &&
                        df->status != GAME_TIME &&
                        df->status != GAME_FALL) return 1;
                }
#endif

                fs_file fp;

                if ((fp = fs_open_read(demo_path)))
                {
                    SAFECPY(df->path, demo_path);
                    SAFECPY(df->name, base_name_sans(demo_path,
                                                     str_ends_with(demo_path, ".nbrx") ? ".nbrx" : ".nbr"));

                    st_demo_version_read(fp, df);

                    fs_close(fp);
                    fp = NULL;
                }

                if (demo_requires_update)
                {
                    /* Stop execution. */
                    return goto_state(&st_demo_restricted);
                }

#if (_WIN32 && _MSC_VER) && NB_HAVE_PB_BOTH==1
                if (config_cheat()) {
                    const int demo_curr_balls = df->balls <= 0;

                    const int demo_curr_challenge =
                        (df->status == GAME_TIME || df->status == GAME_FALL) &&
                        (df->mode != MODE_NORMAL && df->mode != MODE_STANDALONE
#ifdef LEVELGROUPS_INCLUDES_ZEN
                      && df->mode != MODE_ZEN
#endif
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
                      && df->mode != MODE_CAMPAIGN
#endif
                         );

                    demo_operator_init(demo_curr_challenge, demo_curr_balls);

                    if (progress_replay(demo_path)) {
                        last_viewed = selected;
                        return goto_operator_search();
                    }
                }
#endif
            }

            if (progress_replay(demo_path))
            {
                last_viewed = selected;
                allow_exact_versions = 1;
                return demo_play_goto(0);
            }
            break;
        }
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static struct thumb
{
    int item;
    int row_id;
<<<<<<< HEAD
#if NB_HAVE_PB_BOTH==1
    int dot_id;
#endif
=======
    // int dot_id;
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
    int name_id;
    int time_id;
} thumbs[DEMO_STEP];

static int shot_id;
static int name_id;
static int time_id;
static int coin_id;
static int date_id;
static int status_id;
static int player_id;
static int view_id;

static int gui_demo_list(int id)
{
    int jd, kd;
    int j;

    if ((jd = gui_vstack(id)))
    {
        for (j = first; j < first + DEMO_STEP; j++)
        {
            struct thumb *row = &thumbs[j % DEMO_STEP];

            row->item = j;

            if (j < total)
            {
                if ((kd = gui_hstack(jd)))
                {
<<<<<<< HEAD
#if NB_HAVE_PB_BOTH==1
                    row->dot_id = gui_label(kd, GUI_CROSS, GUI_SM2,
                                            gui_red, gui_red);
#endif
=======
                    // row->dot_id = gui_label(kd, GUI_CROSS, GUI_SM2,
                    //                         gui_red, gui_red);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73

                    row->time_id = gui_clock(kd, 35000, GUI_SM2);

                    gui_set_color(row->time_id, gui_wht, gui_wht);

                    row->name_id = gui_label(kd, "00000000000000000",
                                             GUI_SML, gui_wht, gui_wht);

                    if (row->name_id)
                    {
                        gui_set_trunc(row->name_id, TRUNC_TAIL);
                        gui_set_align(row->name_id, ALIGN_LEFT);
                        gui_set_fill(row->name_id);
                    }

                    gui_set_rect(kd, GUI_ALL);
                    gui_set_state(kd, DEMO_SELECT, j);

                    row->row_id = kd;
                }
            }
            else
            {
                gui_label(jd, " ", GUI_SML, 0, 0);

                row->row_id  = 0;
<<<<<<< HEAD
#if NB_HAVE_PB_BOTH==1
                row->dot_id  = 0;
#endif
=======
                // row->dot_id  = 0;
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
                row->name_id = 0;
                row->time_id = 0;
            }
        }

        gui_filler(jd);

        gui_set_fill(jd);
    }

    return jd;
}

static int gui_demo_details(int id)
{
    const int w = video.device_w;
    const int h = video.device_h;
    const int ww = MIN(w, h) * 2 / 6;
    const int hh = ww / 4 * 3;

    const char *status;
    int jd, kd, ld, md, nd;
    int s;

    /* Find the longest status string. */

    for (status = "", s = GAME_NONE; s < GAME_MAX + 1; s++)
        if (text_length(status_to_str(s)) > text_length(status))
            status = status_to_str(s);

    if ((jd = gui_vstack(id)))
    {
        shot_id = gui_image(jd, " ", ww, hh);

        gui_space(jd);

        if ((kd = gui_vstack(jd)))
        {
            if ((name_id = gui_label(kd, " ", GUI_SM2, gui_yel, gui_wht)))
            {
                gui_set_trunc(name_id, TRUNC_TAIL);
                gui_set_align(name_id, ALIGN_LEFT);
            }

            if ((date_id = gui_label(kd, date_to_str(time(NULL), DEMO_DATE_FORMAT),
<<<<<<< HEAD
                                     GUI_SM2, gui_wht, gui_wht)))
=======
                                     GUI_TNY, gui_wht, gui_wht)))
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
            {
                gui_set_trunc(date_id, TRUNC_TAIL);
                gui_set_align(date_id, ALIGN_LEFT);
            }

            if ((ld = gui_hstack(kd)))
            {
                if ((md = gui_hstack(ld)))
                {
<<<<<<< HEAD
                    coin_id = gui_label(md, "XXXXXX", GUI_SM2, GUI_COLOR_DEFAULT);
=======
                    coin_id = gui_count(md, 123, GUI_SM2);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73

                    nd = gui_label(md, _("Coins"), GUI_SM2, 0, 0);
                    gui_set_fill(nd);

                    gui_set_color(coin_id, gui_wht, gui_wht);
                    gui_set_align(coin_id, ALIGN_RIGHT);
                }

                gui_filler(ld);

                if ((md = gui_hstack(ld)))
                {
                    time_id = gui_clock(md, 35000, GUI_SM2);

                    nd = gui_label(md, _("Time"), GUI_SM2, 0, 0);
                    gui_set_fill(nd);

                    gui_set_color(time_id, gui_wht, gui_wht);
                }
            }

            if ((ld = gui_hstack(kd)))
            {
                if ((status_id = gui_label(ld, status, GUI_SM2, gui_red, gui_red)))
                {
                    gui_set_align(status_id, ALIGN_RIGHT);
                    gui_set_fill(status_id);
                }

                gui_space(ld);

                if ((md = gui_label(ld, _("Status"), GUI_SM2, 0, 0)))
                    gui_set_align(md, ALIGN_LEFT);
            }

            if ((ld = gui_hstack(kd)))
            {
                if ((player_id = gui_label(ld, " ", GUI_SM2, gui_wht, gui_wht)))
                {
                    gui_set_trunc(player_id, TRUNC_TAIL);
                    gui_set_align(player_id, ALIGN_RIGHT);
                    gui_set_fill(player_id);
                }

                gui_space(ld);

                if ((md = gui_label(ld, _("Player"), GUI_SM2, 0, 0)))
                    gui_set_align(md, ALIGN_LEFT);
            }

            gui_set_rect(kd, GUI_ALL);
        }

        gui_space(jd);

        if ((kd = gui_hstack(jd)))
        {
            view_id = gui_start_icon(kd, GUI_TRIANGLE_RIGHT, gui_grn, _("View"),
                                     GUI_SML, DEMO_PLAY, 0);
            gui_filler(kd);
        }

        gui_filler(jd);
    }

    return jd;
}

static void gui_demo_list_update(void)
{
    struct dir_item *item;
    struct demo *demo;
    int i;

    for (i = 0; i < ARRAYSIZE(thumbs); i++)
    {
        if (!thumbs[i].row_id)
            continue;

        item = DIR_ITEM_GET(items, thumbs[i].item);
        demo = item->data;

        gui_set_label(thumbs[i].name_id, demo ? demo->name : base_name(item->path));

        if (demo)
        {
<<<<<<< HEAD
            switch (demo->status)
            {
                case GAME_GOAL: set_max_game_stat(1); break;
                case GAME_FALL: set_max_game_stat(3); break;
                default:        set_max_game_stat(2);
            }

            const int stat_high_limit = get_max_game_stat() > get_limit_game_stat();

            gui_set_color(thumbs[i].name_id, stat_high_limit ? gui_red : gui_wht,
                                             stat_high_limit ? gui_red : gui_wht);

#if NB_HAVE_PB_BOTH==1
            const GLubyte *c = (demo->status == GAME_GOAL) ? gui_grn : gui_red;
            const char *dot = (demo->status == GAME_GOAL) ? GUI_CHECKMARK : GUI_CROSS;
#endif

            gui_set_clock(thumbs[i].time_id, demo->timer);
#if NB_HAVE_PB_BOTH==1
            gui_set_color(thumbs[i].dot_id, c, c);
            gui_set_label(thumbs[i].dot_id, dot);
#endif
        }
        else gui_set_clock(thumbs[i].time_id, -1);
=======
            // const GLubyte *c = (demo->status == GAME_GOAL) ? gui_grn : gui_red;
            // const char *dot = (demo->status == GAME_GOAL) ? GUI_CHECKMARK : GUI_CROSS;

            gui_set_clock(thumbs[i].time_id, demo->timer);
            // gui_set_color(thumbs[i].dot_id, c, c);
            // gui_set_label(thumbs[i].dot_id, dot);
        }
        else
        {
            gui_set_clock(thumbs[i].time_id, -1);
        }
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
    }
}

static void gui_demo_details_update(int i)
{
    const struct demo *d;

    if (!total)
        return; /* No use (because replays is empty) */

    /* They must be selected into the replay */

    if (!DEMO_CHECK_GET(d, demo_items, i < total ? i : 0))
    {
#if (_WIN32 && _MSC_VER)
        /* Windows 11 Exclusive! */

        const char *demo_path = DIR_ITEM_GET(demo_items, i)->path;
        if (win32_demo_is_video_file(demo_path))
        {
            gui_set_image(shot_id, "gui/filters/externalvideo.jpg");
            gui_set_label(name_id, base_name(demo_path));
            gui_set_color(name_id, gui_cya, gui_wht);
            gui_set_label(date_id, "--.--.---- --:--:--");
            gui_set_label(player_id, "");
            gui_set_label(status_id, "External");
        }
        else
#endif
        {
            gui_set_image(shot_id, "gui/filters/invalid.jpg");
            gui_set_label(name_id, _("INVALID REPLAY DATA"));
            gui_set_color(name_id, GUI_COLOR_RED);
            gui_set_label(date_id, "--.--.---- --:--:--");
            gui_set_label(player_id, "");
            gui_set_label(status_id, status_to_str(GAME_MAX));
        }

        gui_set_label(coin_id, "-----");
        gui_set_clock(time_id, -1);

        return;
    }

    stat_limit_busy = 1;

<<<<<<< HEAD
    switch (d->status)
    {
        case GAME_GOAL: set_max_game_stat(1); break;
        case GAME_FALL: set_max_game_stat(3); break;
        default:        set_max_game_stat(2);
    }

    time_max_minutes = d->timer / 6000;

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (d->mode == MODE_CAMPAIGN)
        time_limit_minutes = 60;
    else
#endif
        time_limit_minutes = 10;

    const int stat_high_limit = get_max_game_stat() > get_limit_game_stat(),
              time_high_limit = time_max_minutes    > time_limit_minutes;

    char coin_id_str[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(coin_id_str, sizeof (coin_id_str),
#else
    sprintf(coin_id_str,
#endif
            "%d", d->coins);

    stat_limit_busy = 0;

    if (stat_high_limit)
    {
        switch (get_limit_game_stat())
        {
            case 1: gui_set_image(shot_id, "gui/filters/single_filters.jpg"); break;
            case 2: gui_set_image(shot_id, "gui/filters/keep_filters.jpg");   break;
        }

        gui_set_color(name_id, gui_gry, gui_red);
        gui_set_color(time_id, gui_gry, gui_red);
        gui_set_color(coin_id, gui_gry, gui_red);
        gui_set_color(date_id, gui_gry, gui_red);
        gui_set_color(status_id, gui_gry, gui_red);
        gui_set_color(player_id, gui_gry, gui_red);
    }
    else
    {
        gui_set_image(shot_id, d->shot);
        gui_set_color(name_id, GUI_COLOR_DEFAULT);
        gui_set_color(time_id, GUI_COLOR_DEFAULT);
        gui_set_color(coin_id, GUI_COLOR_DEFAULT);
        gui_set_color(date_id, GUI_COLOR_DEFAULT);
        gui_set_color(status_id, GUI_COLOR_DEFAULT);
        gui_set_color(player_id, GUI_COLOR_DEFAULT);
    } 

    gui_set_label(name_id, d->name);
    gui_set_color(name_id, GUI_COLOR_DEFAULT);
    gui_set_label(date_id, date_to_str(d->date, DEMO_DATE_FORMAT));
=======
    if (!d)
    {
        gui_set_image(shot_id, NULL);
        gui_set_label(name_id, _("INVALID REPLAY DATA"));
        gui_set_color(name_id, gui_red, gui_red);
        gui_set_label(date_id, "");
        gui_set_label(player_id, "");
        gui_set_label(status_id, "");
        gui_set_count(coin_id, -1);
        gui_set_clock(time_id, -1);
        return;
    }

    gui_set_image(shot_id,   d->shot);
    gui_set_label(name_id, d->name);
    gui_set_color(name_id, gui_yel, gui_wht);
    gui_set_label(date_id,   date_to_str(d->date, DEMO_DATE_FORMAT));
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
    gui_set_label(player_id, d->player);

    const GLubyte *c = d->status == GAME_GOAL ? gui_grn : gui_red;
    gui_set_color(status_id, c, c);

    if (d->mode != MODE_NORMAL && d->mode != MODE_STANDALONE
#ifdef LEVELGROUPS_INCLUDES_ZEN
     && d->mode != MODE_ZEN
#endif
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
     && d->mode != MODE_CAMPAIGN
#endif
        ) {
        if (d->balls <= 0 &&
            (d->status == GAME_TIME || d->status == GAME_FALL)) {
            gui_set_color(name_id, gui_red, gui_blk);
            gui_set_color(time_id, gui_red, gui_blk);
            gui_set_color(coin_id, gui_red, gui_blk);
            gui_set_color(date_id, gui_red, gui_blk);
            gui_set_color(status_id, gui_red, gui_blk);
            gui_set_color(player_id, gui_red, gui_blk);
            gui_set_label(status_id, _("Bankrupt"));
        }
    }

    /* Make sure, that the level status limit is underneath it. */

    else if (stat_high_limit || time_high_limit)
    {
        /* Max level status exceeds limits! */

        gui_set_color(name_id,   gui_gry, gui_red);
        gui_set_color(date_id,   gui_gry, gui_red);
        gui_set_color(player_id, gui_gry, gui_red);
    }
    else
    {
        gui_set_color(name_id,   GUI_COLOR_DEFAULT);
        gui_set_color(date_id,   GUI_COLOR_DEFAULT);
        gui_set_color(player_id, GUI_COLOR_DEFAULT);
    }

    gui_set_label(status_id, status_to_str(d->status));
    gui_set_label(coin_id, d->status == GAME_GOAL ?
                           coin_id_str : "-----");
    gui_set_clock(time_id, d->status != GAME_TIME ?
                           d->timer : -1);
}

static void demo_select(int demo)
{
    if (selected >= first && selected <= last && thumbs[selected % DEMO_STEP].row_id)
        gui_set_hilite(thumbs[selected % DEMO_STEP].row_id, 0);

    selected = demo;

    if (selected >= first && selected <= last && thumbs[selected % DEMO_STEP].row_id)
        gui_set_hilite(thumbs[selected % DEMO_STEP].row_id, 1);

    gui_demo_details_update(demo);
}

/*---------------------------------------------------------------------------*/

int standalone;

static int demo_restricted_gui(void)
{
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
    int id, jd, kd, ld, md;
#else
    int id, jd, kd, ld;
#endif

    if ((id = gui_vstack(0)))
    {
        if ((jd = gui_vstack(id)))
        {
            char infoattr[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(infoattr, sizeof (infoattr),
#else
            sprintf(infoattr,
#endif
                    "%s: %s > %s", _("Player"),
                    reported_player_name, reported_status);

            if (demo_requires_update)
                kd = gui_label(jd, _("Update required!"),
                                      GUI_MED, gui_red, gui_blk);
            else if (time_max_minutes > time_limit_minutes)
                kd = gui_label(jd, _("Too long!"),
                                      GUI_MED, gui_red, gui_blk);
            else
                kd = gui_label(jd, _("Replay restricted!"),
                                      GUI_MED, gui_red, gui_blk);
            gui_pulse(kd, 1.2f);

            if (!standalone && !demo_requires_update)
            {
                ld = gui_label(jd, infoattr, GUI_SML, GUI_COLOR_RED);
                gui_pulse(ld, 1.2f);

#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
                if (config_cheat())
                {
                    md = gui_label(jd, get_limit_game_stat() == 1 ?
                                       _("Only Finish") : _("Keep on board"),
                                       GUI_SML, GUI_COLOR_RED);
                    gui_pulse(md, 1.2f);
                }
#endif
            }
            gui_set_rect(jd, GUI_ALL);
        }

        gui_space(id);

        if (demo_requires_update)
            gui_multi(id, _("Please update your game, before\n"
                            "watch the replay level!"),
                          GUI_SML, GUI_COLOR_WHT);
        else if (time_max_minutes > time_limit_minutes)
        {
            if (time_limit_minutes >= 60)
                gui_multi(id, _("You can't watch more than 60 minutes\n"
                                "in a single level in campaign!"),
                              GUI_SML, GUI_COLOR_WHT);
            else
                gui_multi(id, _("You can't watch more than 10 minutes\n"
                                "in a single level per set!"),
                              GUI_SML, GUI_COLOR_WHT);
        }
        else
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
            gui_multi(id, _("You can't open selected replay, because\n"
                            "it was restricted by the WGCL's system settings!"),
                          GUI_SML, GUI_COLOR_WHT);
#elif NB_HAVE_PB_BOTH==1
            gui_multi(id, _("You can't open selected replay, because\n"
                            "it was restricted by the account settings!"),
                          GUI_SML, GUI_COLOR_WHT);
#else
            gui_multi(id, _("You can't open selected replay, because\n"
                            "it was restricted by the in-game settings!"),
                          GUI_SML, GUI_COLOR_WHT);
#endif

        demo_requires_update = 0;
        gui_layout(id, 0, 0);
    }

    return id;
}

static int demo_restricted_enter(struct state *st, struct state *prev, int intent)
{
    audio_music_fade_out(0.0f);
    audio_play(AUD_UI_SHATTER, 1.0f);
    return transition_slide(demo_restricted_gui(), 1, intent);
}

static int demo_restricted_leave(struct state *st, struct state *next, int id, int intent)
{
    if (next == &st_null)
    {
        demo_dir_free(demo_items);
        demo_items = NULL;
    }

    if (reported_status)
    {
        free(reported_status);
        reported_status = NULL;
    }

    return transition_slide(id, 0, intent);
}

static void demo_restricted_timer(int id, float dt)
{
    if (is_opened) game_step_fade(dt);

    gui_timer(id, dt);
}

static int demo_restricted_keybd(int c, int d)
{
    if (d)
    {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return is_opened ? goto_state(&st_demo_end) : exit_state(&st_demo);
    }
    return 1;
}

static int demo_restricted_buttn(int b, int d)
{
    if (d && (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b) ||
              config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b)))
        return is_opened ? goto_state(&st_demo_end) : exit_state(&st_demo);

    return 1;
}

/*---------------------------------------------------------------------------*/

static int demo_hotreload = 0;

#if ENABLE_MOON_TASKLOADER!=0
static int demo_is_scanning_with_moon_taskloader = 0;

static int demo_scan_moon_taskloader(void *data, void *execute_data)
{
    if (demo_hotreload)
    {
        if (demo_items)
        {
            demo_dir_free(demo_items);
            demo_items = NULL;
        }

        demo_items = demo_dir_scan();
        total = array_len(demo_items);

        demo_hotreload = 0;
    }

    return 1;
}

static void demo_scan_done_moon_taskloader(void *data, void *done_data)
{
    demo_is_scanning_with_moon_taskloader = 0;

    goto_state(curr_state());
}
#endif

static int demo_gui(void)
{
    int id, jd, kd;

    shot_id   = 0;
    name_id   = 0;
    time_id   = 0;
    coin_id   = 0;
    date_id   = 0;
    status_id = 0;
    player_id = 0;
    view_id   = 0;

#if ENABLE_MOON_TASKLOADER!=0
    if (demo_is_scanning_with_moon_taskloader)
    {
        if ((id = gui_vstack(0)))
        {
            gui_title_header(id, _("Loading..."), GUI_MED, GUI_COLOR_DEFAULT);
            gui_space(id);
            gui_multi(id, _("Scanning NBR replay files..."), GUI_SML, GUI_COLOR_WHT);

            gui_layout(id, 0, 0);

            return id;
        }
        else return 0;
    }
#endif

    if (total && availibility)
    {
        if ((id = gui_vstack(0)))
        {
            if ((jd = gui_hstack(id)))
            {
<<<<<<< HEAD
                if (total != availibility)
                {
                    char availibility_header_monitor[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(availibility_header_monitor, sizeof (availibility_header_monitor),
#else
                    sprintf(availibility_header_monitor,
#endif
                            _("Unlocked: %d/%d"), availibility, total);

                    int header_id = gui_label(jd, availibility_header_monitor,
                                                  GUI_SML, 0, 0);

                    float availibility_percent = ((float) availibility / (float) total);

                    if (availibility_percent >= 0.75f)
                        gui_set_color(header_id, gui_wht, gui_cya);
                    else if (availibility_percent >= 0.5f)
                        gui_set_color(header_id, gui_wht, gui_grn);
                    else if (availibility_percent >= 0.25f)
                        gui_set_color(header_id, gui_wht, gui_yel);
                    else
                        gui_set_color(header_id, gui_gry, gui_red);
                }
                else gui_label(jd, _("Select Replay"), GUI_SML, 0, 0);

=======
                gui_label(jd, _("Select Replay"), GUI_SML, 0, 0);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
                gui_filler(jd);
                gui_space(jd);

                order_by_id = gui_state(jd, _("A-Z"), GUI_TNY, DEMO_ORDER_BY, 1);

                if (config_get_d(CONFIG_REPLAY_ORDER_BY) == 1)
                    gui_toggle(order_by_id);

                gui_space(jd);

                gui_navig(jd, total, first, DEMO_STEP);
            }

            if ((jd = gui_vstack(id)))
            {
                gui_space(jd);

                if ((kd = gui_hstack(jd)))
                {
                    gui_demo_details(kd);

                    gui_space(kd);

                    gui_demo_list(kd);
                }
            }

            gui_layout(id, 0, 0);

            gui_demo_list_update();
<<<<<<< HEAD

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            if (current_platform != PLATFORM_PC || console_gui_shown())
#endif
                demo_select(first);
=======
            demo_select(first);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
        }
    }
    else if (total && !availibility)
    {
        if ((id = gui_vstack(0)))
        {
            gui_title_header(id, _("All replays locked!"),
                                 GUI_MED, gui_red, gui_blk);
            gui_space(id);
            gui_multi(id, _("Open the file manager to delete\n"
                            "or backup your replays."),
                          GUI_SML, GUI_COLOR_WHT);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            if (current_platform == PLATFORM_PC && !console_gui_shown())
#endif
            {
                gui_space(id);
                gui_back_button(id);
            }

            gui_layout(id, 0, 0);
        }
    }
    else if (!total && !availibility)
    {
        if ((id = gui_vstack(0)))
        {
            gui_title_header(id, _("No Replays"), GUI_MED, GUI_COLOR_DEFAULT);
            gui_space(id);
            gui_multi(id, _("Your Replays will appear here\n"
                            "once you've recorded."),
                          GUI_SML, GUI_COLOR_WHT);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            if (current_platform == PLATFORM_PC && !console_gui_shown())
#endif
            {
                gui_space(id);
                gui_back_button(id);
            }

            gui_layout(id, 0, 0);
        }
    }
    else return exit_state(config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL));

    int active = gui_active();

    if (gui_token(active) == DEMO_SELECT)
        gui_demo_details_update(gui_value(active));

    int active = gui_active();

    if (gui_token(active) == DEMO_SELECT)
        gui_demo_details_update(gui_value(active));

    return id;
}

static int demo_enter(struct state *st, struct state *prev, int intent)
{
    game_server_free(NULL);

#if (_WIN32 && _MSC_VER) && NB_HAVE_PB_BOTH==1
    demo_operator_quit();
#endif

    is_opened = 0; availibility = 0;
    game_proxy_filter(NULL);

    demo_hotreload = (prev != &st_demo && prev != &st_demo_del) ||
                     demo_manual_hotreload;

    demo_manual_hotreload = 0;

    if (demo_hotreload)
    {
#if ENABLE_MOON_TASKLOADER!=0
        demo_is_scanning_with_moon_taskloader = 1;

        struct moon_taskloader_callback callback = {0};
        callback.execute = demo_scan_moon_taskloader;
        callback.done    = demo_scan_done_moon_taskloader;

        moon_taskloader_load(NULL, callback);
#else
        if (demo_items)
        {
            demo_dir_free(demo_items);
            demo_items = NULL;
        }

        demo_items = demo_dir_scan();
        total = array_len(demo_items);
#endif
    }

#if ENABLE_MOON_TASKLOADER!=0
    if (demo_is_scanning_with_moon_taskloader)
        return transition_slide(demo_gui(), 1, intent);
#endif

    first       = first < total ? first : 0;
    last        = MIN(first + DEMO_STEP - 1, total - 1);
    last_viewed = CLAMP(first, last_viewed, last);

    if (demo_items && total)
    {
        Array quarantined_demo_items = demo_dir_scan();
        demo_dir_load(quarantined_demo_items, 0, total - 1);

        int quarantined_index = 0;

        while (quarantined_index < total)
        {
            struct demo *d;

            if (DEMO_CHECK_GET(d, quarantined_demo_items, quarantined_index))
            {
                stat_limit_busy = 1;

                switch (d->status)
                {
                    case GAME_GOAL: set_max_game_stat(1); break;
                    case GAME_FALL: set_max_game_stat(3); break;
                    default:        set_max_game_stat(2);
                }

                stat_limit_busy = 0;

                if (get_max_game_stat() <= get_limit_game_stat())
                    availibility += 1;
            }
#if (_WIN32 && _MSC_VER)
            else {
                /* Windows 11 Exclusive! */

                const char *demo_path = DIR_ITEM_GET(quarantined_demo_items, quarantined_index)->path;
                if (win32_demo_is_video_file(demo_path))
                    availibility += 1;
            }
#endif

            quarantined_index++;
        }

        demo_dir_free(quarantined_demo_items);
        quarantined_demo_items = NULL;
    }

    if (total)
        demo_dir_load(demo_items, first, last);

    if (prev != &st_demo || demo_hotreload)
    {
#if 0 /* FIXME: Must have more narrator sounds! */
        if (total && availibility == 0)
            audio_narrator_play("snd/lockdown_all.ogg");
        else if (total != availibility)
            audio_narrator_play("snd/lockdown_least.ogg");
#endif
    }

#if NB_HAVE_PB_BOTH==1
    audio_music_fade_to(0.0f, switchball_useable() ? "bgm/title-switchball.ogg" :
                                                     BGM_TITLE_CONF_LANGUAGE, 1);
#else
    audio_music_fade_to(0.0f, "gui/bgm/inter.ogg", 1);
#endif

    if (demo_hotreload)
    {
        demo_hotreload = 0;
#if ENABLE_MOON_TASKLOADER!=0
        return demo_gui();
#else
        return prev == &st_demo ? demo_gui() : transition_slide(demo_gui(), 1, intent);
#endif
    }

    if (prev == &st_demo)
        return transition_page(demo_gui(), 1, intent);

    return transition_slide(demo_gui(), 1, intent);
}

static int demo_leave(struct state *st, struct state *next, int id, int intent)
{
    if (next == &st_null)
        demo_replay_stop(0);

    if (next == (struct state *) (config_ball() ? &st_ball_title : (config_putt() ? &st_putt_title : NULL)) ||
        next == &st_null)
    {
        demo_dir_free(demo_items);
        demo_items = NULL;
    }

    if (demo_manual_hotreload)
    {
        gui_delete(id);
        return 0;
    }

    if (next == &st_demo)
        return transition_page(id, 0, intent);

    return transition_slide(id, 0, intent);
}

static void demo_paint(int id, float t)
{
    game_client_draw(0, t);

    gui_paint(id);
#if ENABLE_MOON_TASKLOADER!=0
    if (!demo_is_scanning_with_moon_taskloader)
#endif
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (console_gui_shown())
            console_gui_list_paint();
#endif
    ;
}

static int demo_buttn(int b, int d);
static int demo_click(int b, int d)
{
    if (config_tst_d(CONFIG_MOUSE_CANCEL_MENU, b))
        return demo_action(GUI_BACK, 0);

    return gui_click(b, d) ?
           demo_buttn(config_get_d(CONFIG_JOYSTICK_BUTTON_A), 1) : 1;
}

static void demo_point(int id, int x, int y, int dx, int dy)
{
    int jd;

    if ((jd = gui_point(id, x, y)))
    {
#if ENABLE_MOON_TASKLOADER!=0
        if (demo_is_scanning_with_moon_taskloader)
            return;
#endif

        const int token = gui_token(jd);
        const int value = gui_value(jd);

        if (token == DEMO_SELECT)
            gui_demo_details_update(value);
        else
            gui_demo_details_update(selected);

        gui_pulse(jd, 1.2f);
    }
}

static void demo_stick(int id, int a, float v, int bump)
{
#if ENABLE_MOON_TASKLOADER!=0
    if (demo_is_scanning_with_moon_taskloader)
        return;
#endif

    int jd;

    if ((jd = gui_stick(id, a, v, bump)))
    {
        const int token = gui_token(jd);
        const int value = gui_value(jd);

        if (token == DEMO_SELECT)
            gui_demo_details_update(value);
        else
            gui_demo_details_update(selected);

        gui_pulse(jd, 1.2f);
    }
}

static void demo_point(int id, int x, int y, int dx, int dy)
{
    int jd;

    if ((jd = gui_point(id, x, y)))
    {
        const int token = gui_token(jd);
        const int value = gui_value(jd);

        if (token == DEMO_SELECT)
            gui_demo_details_update(value);
        else
            gui_demo_details_update(selected);

        gui_pulse(jd, 1.2f);
    }
}

static void demo_stick(int id, int a, float v, int bump)
{
    int jd;

    if ((jd = gui_stick(id, a, v, bump)))
    {
        const int token = gui_token(jd);
        const int value = gui_value(jd);

        if (token == DEMO_SELECT)
            gui_demo_details_update(value);
        else
            gui_demo_details_update(selected);

        gui_pulse(jd, 1.2f);
    }
}

static int demo_keybd(int c, int d)
{
#if ENABLE_MOON_TASKLOADER!=0
    if (demo_is_scanning_with_moon_taskloader)
        return 1;
#endif

    if (d)
    {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (c == KEY_EXIT && current_platform == PLATFORM_PC)
#else
        if (c == KEY_EXIT)
#endif
            return demo_action(GUI_BACK, 0);
        if (c == KEY_LOOKAROUND)
        {
            demo_manual_hotreload = 1;
            return goto_state(&st_demo);
        }
    }
    return 1;
}

static int demo_buttn(int b, int d)
{
#if ENABLE_MOON_TASKLOADER!=0
    if (demo_is_scanning_with_moon_taskloader)
        return 1;
#endif

    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
        {
            if (total)
            {
                int token = gui_token(active);
                int value = gui_value(active);

                return demo_action(token == DEMO_SELECT && value == selected ? DEMO_PLAY :
                                                                               token,
                                   value);
            }
            else return demo_action(GUI_BACK, 0);
        }

        if (total)
        {
            if (config_tst_d(CONFIG_JOYSTICK_BUTTON_L1, b) && first > 0)
                return demo_action(GUI_PREV, 0);
            if (config_tst_d(CONFIG_JOYSTICK_BUTTON_R1, b) &&
                first + DEMO_STEP < total)
                return demo_action(GUI_NEXT, 0);
        }

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return demo_action(GUI_BACK, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

#define DEMO_SET_SPEED(s)         \
    do {                          \
        demo_speed_dirty = 1;     \
        speed = s;                \
        demo_replay_speed(speed); \
        hud_speed_pulse(speed);   \
    } while (0)

#define DEMO_CHANGE_SPEED(s, d)             \
    do {                                    \
        if (d > 0) speed = SPEED_UP(speed); \
        if (d < 0) speed = SPEED_DN(speed); \
        demo_speed_dirty = 1;               \
        demo_replay_speed(speed);           \
        hud_speed_pulse(speed);             \
    } while (0)

#define DEMO_UPDATE_SPEED(s, scl)                               \
    do switch (speed) {                                         \
        case SPEED_SLOWESTESTEST: scl = (1.0f / 128.0f); break; \
        case SPEED_SLOWESTESTER:  scl = (1.0f / 64.0f);  break; \
        case SPEED_SLOWESTEST:    scl = (1.0f / 32.0f);  break; \
        case SPEED_SLOWESTER:     scl = (1.0f / 16.0f);  break; \
        case SPEED_SLOWEST:       scl = (1.0f / 8.0f);   break; \
        case SPEED_SLOWER:        scl = (1.0f / 4.0f);   break; \
        case SPEED_SLOW:          scl = (1.0f / 2.0f);   break; \
        case SPEED_FAST:          scl = 2.0f;            break; \
        case SPEED_FASTER:        scl = 4.0f;            break; \
        case SPEED_FASTEST:       scl = 8.0f;            break; \
        case SPEED_FASTESTER:     scl = 16.0f;           break; \
        case SPEED_FASTESTEST:    scl = 32.0f;           break; \
        case SPEED_FASTESTESTER:  scl = 64.0f;           break; \
        case SPEED_FASTESTESTEST: scl = 128.0f;          break; \
        default: scl = 1.0f;                                    \
    } while (0)

static int demo_paused;
static int demo_level_done;
static int check_compat;
static int speed;
static int transition;

static int speed_manual;

static float prelude;

static float smoothfix_slowdown_time;

static int demo_speed_dirty;

/* Timers needed */
static int demo_timer_curr;
static int demo_timer_last;
static int demo_timer_upward = 0;
static int demo_timer_down = -1;
static int demo_timer_warning;

/* Keyboard inputs */
static int faster;

static int filter_cmd_goal(const union cmd *cmd)
{
    return (cmd ? cmd->type != CMD_SOUND &&
                  cmd->type != CMD_TIMER    : 1);
}

int demo_pause_goto(int paused)
{
    demo_paused = paused && curr_status() == GAME_NONE;

    return goto_state(&st_demo_end);
}

int demo_play_goto(int s)
{
    standalone   = s;
    check_compat = 1;
    is_opened    = 1;

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    const int has_campaign = curr_mode()  != MODE_CAMPAIGN ||
                             game_compat_campaign;

    return goto_state(game_compat_map && has_campaign ? &st_demo_play :
                                                        &st_demo_compat);
#else
    return goto_state(game_compat_map ? &st_demo_play :
                                        &st_demo_compat);
#endif
}

static int demo_play_gui(void)
{
    int id;

    if ((id = gui_title_header(0, _("Replay"), GUI_LRG, gui_blu, gui_grn)))
    {
        gui_layout(id, 0, 0);
        gui_pulse(id, 1.2f);
    }

    return id;
}

static int demo_play_enter(struct state *st, struct state *prev, int intent)
{
    smoothfix_slowdown_time = 0;
    game_client_toggle_sound(1);
    video_hide_cursor();

    hud_update(0, 0.0f);

    audio_ambient_play("bgm_ambient/ambient_03.ogg");
    audio_ambient_fade_in(0.5f);

    if (demo_paused ||
        prev == &st_demo_play ||
        prev == &st_demo_look)
    {
        demo_paused = 0;
        prelude = 0;
        audio_music_fade_in(0.5f);
        hud_show(0.0f);
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
        EM_ASM({ Neverball.WGCLshowGameHUD(); });
        if (WGCL_GAMEMODE_IS_CHALLENGE) EM_ASM({ Neverball.WGCLshowChallengeHUD(); });
#endif

        return 0;
    }

    /*
     * Post-1.5.1 replays include view data in the first update, this
     * line is currently left in for compatibility with older replays.
     */
    //game_client_fly(0.0f);

    hud_show(0.9f);

    demo_timer_last = 0;
    demo_timer_down = -1;

    if (get_max_game_stat() > get_limit_game_stat())
    {
        goto_state(&st_demo_restricted);
        return 0;
    }

    demo_timer_warning = 0;
    prelude = 1.0f;

    speed_manual = 0;

    speed = SPEED_NORMAL;
    demo_replay_speed(speed);
    transition = 0;

    int id = demo_play_gui();
    gui_slide(id, GUI_E | GUI_FLING | GUI_EASE_BACK, 0, 0.5f, 0);
    return id;
}

static int demo_play_leave(struct state *st, struct state *next, int id, int intent)
{
    if (next == &st_null)
    {
        demo_replay_stop(0);

        demo_dir_free(demo_items);
        demo_items = NULL;
    }

    prelude = 0.0f;

    video_show_cursor();

    hud_hide();
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    EM_ASM({ Neverball.WGCLhideGameHUD(); });
#endif

    gui_delete(id);
    return 0;
}

static void demo_play_paint(int id, float t)
{
    game_client_draw(0, t);

    if (!speed_manual &&
        (hud_visibility() || config_get_d(CONFIG_SCREEN_ANIMATIONS)))
        hud_paint();

    if (config_get_d(CONFIG_SCREEN_ANIMATIONS))
        gui_set_alpha(id, CLAMP(0, 1.5f - time_state(), 1), GUI_ANIMATION_NONE);

    if (!st_global_animating() && id &&
        (time_state() < prelude || config_get_d(CONFIG_SCREEN_ANIMATIONS)))
        gui_paint(id);
}

static void demo_play_timer(int id, float dt)
{
    const int s = curr_demo_status();

    switch (s) {
        case GAME_FALL: set_max_game_stat(3); break;
        case GAME_NONE:
        case GAME_TIME: set_max_game_stat(2); break;
        case GAME_GOAL: set_max_game_stat(1); break;
    }

    if (get_max_game_stat() > get_limit_game_stat()) {
        /* Nope! */
        goto_state(&st_demo_restricted);
        return;
    }

    ST_PLAY_SYNC_SMOOTH_FIX_TIMER(smoothfix_slowdown_time);

    float timescale = 1.0f;
    DEMO_UPDATE_SPEED(speed, timescale);

    if (!game_client_get_jump_b() && !st_global_animating() && !demo_speed_dirty)
        geom_step(speed_manual ? dt * 2 :
                                 (speed == SPEED_NONE ? 0 : dt * timescale));

    game_step_fade(dt);
    hud_update_camera_direction(curr_viewangle());
    gui_timer(id, dt);

    if (!speed_manual || config_get_d(CONFIG_SCREEN_ANIMATIONS))
        hud_timer(dt);

    if (time_state() >= 1.0f && !transition)
    {
        gui_slide(id, GUI_W | GUI_FLING | GUI_EASE_BACK | GUI_BACKWARD, 0, 0.6f, 0);
        transition = 1;
    }

    /* Pause briefly before starting playback. */

    if (time_state() < prelude || st_global_animating()) {
        demo_timer_upward = time_state() < prelude ?  0 : demo_timer_curr == 0;
        demo_timer_down   = time_state() < prelude ? -1 : demo_timer_curr > 0;
        return;
    } else if (time_state() >= prelude && !st_global_animating()) {
        demo_timer_curr = curr_clock();
        demo_timer_down = demo_timer_last > demo_timer_curr        &&
                          demo_timer_last - demo_timer_curr <  200 &&
                          demo_timer_last - demo_timer_curr > -200;
    }

    if (curr_warningbelowmap() ||
        (demo_timer_curr < 1000 && demo_timer_down && !demo_timer_upward))
        audio_music_intensedanger_fade_in(0.5f);
    else audio_music_intensedanger_fade_out(0.5f);

#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    EM_ASM({ Neverball.WGCLshowGameHUD(); });
    if (WGCL_GAMEMODE_IS_CHALLENGE) EM_ASM({ Neverball.WGCLshowChallengeHUD(); });
#endif

    if (demo_timer_down && !demo_timer_upward && curr_status() == GAME_NONE &&
        (demo_timer_curr <= 1000 && (demo_timer_last / 10) > (demo_timer_curr / 10)))
    {
        int speed_old = speed;

#ifndef NDEBUG
        /*if (demo_timer_curr < 1000 && !demo_timer_warning)
        {
            demo_timer_warning = 1;
            audio_music_fade_to(.1f, "bgm/time-warning.ogg", 1);
        }*/
#endif

        if      (demo_timer_curr < 1    && speed > SPEED_SLOWESTESTEST)
            DEMO_SET_SPEED(SPEED_SLOWESTESTEST);
        else if (demo_timer_curr < 12   && speed > SPEED_SLOWESTESTER)
            DEMO_SET_SPEED(SPEED_SLOWESTESTER);
        else if (demo_timer_curr < 25   && speed > SPEED_SLOWESTEST)
            DEMO_SET_SPEED(SPEED_SLOWESTEST);
        else if (demo_timer_curr < 50   && speed > SPEED_SLOWESTER)
            DEMO_SET_SPEED(SPEED_SLOWESTER);
        else if (demo_timer_curr < 100  && speed > SPEED_SLOWEST)
            DEMO_SET_SPEED(SPEED_SLOWEST);
        else if (demo_timer_curr < 200  && speed > SPEED_SLOWER)
            DEMO_SET_SPEED(SPEED_SLOWER);
        else if (demo_timer_curr < 500  && speed > SPEED_SLOW)
            DEMO_SET_SPEED(SPEED_SLOW);
        else if (demo_timer_curr < 1000 && speed > SPEED_NORMAL)
        {
            speed_manual = 0;
            DEMO_SET_SPEED(SPEED_NORMAL);
        }

        if (speed_old > speed) audio_play(AUD_DISABLED, 1.0f);
    }

    if (demo_speed_dirty) {
        demo_speed_dirty = 0;
        return;
    }

    if (speed != SPEED_NONE)
        game_camshake_update(dt * timescale);

    if (!demo_replay_step(dt) && !st_global_animating())
        demo_pause_goto(0);
    else if (!st_global_animating())
    {
        if (demo_timer_warning && curr_status() != GAME_NONE)
            audio_music_fade_out(0.1f);

        progress_step(dt);
        game_client_blend(demo_replay_blend());
    }

    if (speed != SPEED_NONE)
        demo_timer_last = demo_timer_curr;
}

static void demo_play_stick(int id, int a, float v, int bump)
{
    if (!bump || speed_manual)
        return;

    if (config_tst_d(CONFIG_JOYSTICK_AXIS_Y0, a))
    {
        if (v + axis_offset_target[1] < 0) DEMO_CHANGE_SPEED(speed,  1);
        if (v + axis_offset_target[1] > 0) DEMO_CHANGE_SPEED(speed, -1);
    }
}

static void demo_play_wheel(int x, int y)
{
    if (y > 0 && !speed_manual) DEMO_CHANGE_SPEED(speed,  1);
    if (y < 0 && !speed_manual) DEMO_CHANGE_SPEED(speed, -1);
}

static int demo_play_click(int b, int d)
{
    if (d && time_state() > prelude)
    {
        if (config_tst_d(CONFIG_MOUSE_CAMERA_R, b))
        {
            demo_replay_manual_speed(2.0f); speed_manual = 1;
            //game_proxy_filter(filter_cmd);
            audio_music_fade_out(0.2f);
        }
#ifndef __EMSCRIPTEN__
        else if (b == SDL_BUTTON_LEFT || config_tst_d(CONFIG_MOUSE_CANCEL_MENU, b))
#else
        else if (b == SDL_BUTTON_LEFT)
#endif
            return demo_pause_goto(1);
    }
    else if (time_state() > prelude)
    {
        if (config_tst_d(CONFIG_MOUSE_CAMERA_R, b))
        {
            demo_replay_speed(speed);
            speed_manual = 0;
        }

        game_proxy_filter(NULL);
        audio_music_fade_in(0.5f);
    }

    return 1;
}

static int demo_play_keybd(int c, int d)
{
    if (d)
    {
        if (KEY_IS_PAUSE(c) && !speed_manual)
            return demo_pause_goto(1);

        if ((c == KEY_POSE || c == KEY_TOGGLESHOWHUD) && !speed_manual)
            toggle_hud_visibility(!hud_visibility());

        if (c == SDLK_8 && !faster) DEMO_SET_SPEED(SPEED_SLOWESTESTEST);
        if (c == SDLK_7 && !faster) DEMO_SET_SPEED(SPEED_SLOWESTESTER);
        if (c == SDLK_6 && !faster) DEMO_SET_SPEED(SPEED_SLOWESTEST);
        if (c == SDLK_5 && !faster) DEMO_SET_SPEED(SPEED_SLOWESTER);
        if (c == SDLK_4 && !faster) DEMO_SET_SPEED(SPEED_SLOWEST);
        if (c == SDLK_3 && !faster) DEMO_SET_SPEED(SPEED_SLOWER);
        if (c == SDLK_2 && !faster) DEMO_SET_SPEED(SPEED_SLOW);
        if (c == SDLK_1)            DEMO_SET_SPEED(SPEED_NORMAL);
        if (c == SDLK_2 && faster)  DEMO_SET_SPEED(SPEED_FAST);
        if (c == SDLK_3 && faster)  DEMO_SET_SPEED(SPEED_FASTER);
        if (c == SDLK_4 && faster)  DEMO_SET_SPEED(SPEED_FASTEST);
        if (c == SDLK_5 && faster)  DEMO_SET_SPEED(SPEED_FASTESTER);
        if (c == SDLK_6 && faster)  DEMO_SET_SPEED(SPEED_FASTESTEST);
        if (c == SDLK_7 && faster)  DEMO_SET_SPEED(SPEED_FASTESTESTER);
        if (c == SDLK_8 && faster)  DEMO_SET_SPEED(SPEED_FASTESTESTEST);
        if (c == SDLK_LSHIFT)       faster = 1;

        if (c == KEY_LOOKAROUND)
            return goto_state(&st_demo_look);
    }
    else if (c == SDLK_LSHIFT) faster = 0;
    return 1;
}

static int demo_play_buttn(int b, int d)
{
    if (d)
    {
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b) ||
            config_tst_d(CONFIG_JOYSTICK_BUTTON_START, b))
            return demo_pause_goto(1);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

enum
{
    DEMO_CONF = GUI_LAST,
    DEMO_DEL,
    DEMO_QUIT,
    DEMO_REPLAY,
    DEMO_CONTINUE
};

/*
 * This enum name will be redirected to GUI_BACK for modern WGCL source project.
 * To continue with legacy source project Neverball,
 * please change from `GUI_BACK` to `DEMO_KEEP`.
 */
#define DEMO_KEEP GUI_BACK

static int demo_end_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case DEMO_QUIT:
            demo_paused = 0;

        case GUI_BACK:
            if (!demo_paused)
            {
                is_opened = 0;
                demo_replay_stop(0);
            }

            audio_music_stop();
            return exit_state(demo_paused ? &st_demo_play :
                                           (!standalone ? &st_demo : 0));

        case DEMO_CONF:
            return goto_conf(&st_demo_end, 1, 1);

        case DEMO_DEL:
            demo_paused = 0;
            return goto_state(&st_demo_del);

        case DEMO_REPLAY:
            if (demo_paused)
                demo_paused = 0;

            demo_replay_stop(0);

            if (progress_replay(curr_demo()))
                return exit_state(&st_demo_play);

        case DEMO_CONTINUE:
            return exit_state(&st_demo_play);
    }
    return 1;
}

static void demo_end_btns_horizontal_gui(int jd, int continue_allowed)
{
    int kd;

    if (demo_paused || !console_gui_shown())
        gui_state_icon(jd, GUI_CROSS, gui_red, _("Exit"), GUI_SML, DEMO_QUIT, 0);

#if defined(_WIN32) && defined(_MSC_VER) && !defined(__EMSCRIPTEN__)
    /* Microsoft and Windows Games can do it! */
#else
    if (!standalone)
        gui_state(jd, _("Delete"), GUI_SML, DEMO_DEL, 0);
#endif

    if ((kd = gui_state_icon_full(jd, GUI_CIRCLE_ARROW, gui_yel, _("Repeat"), GUI_SML, continue_allowed ? DEMO_REPLAY : GUI_NONE, 0, continue_allowed, 0)))

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (demo_paused && current_platform == PLATFORM_PC && !console_gui_shown())
#else
    if (demo_paused)
#endif
    {
        if ((kd = gui_state_icon_full(jd, GUI_TRIANGLE_RIGHT, gui_grn, _("Continue"), GUI_SML, continue_allowed ? DEMO_CONTINUE : GUI_NONE, 0, continue_allowed, 0)))
            if (!continue_allowed)
                gui_set_color(kd, GUI_COLOR_GRY);
    }
}

static void demo_end_btns_vertical_gui(int jd, int continue_allowed)
{
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (demo_paused && current_platform == PLATFORM_PC && !console_gui_shown())
#else
    if (demo_paused)
#endif
        gui_state_icon_full(jd, GUI_TRIANGLE_RIGHT, gui_grn, _("Continue"), GUI_SML, continue_allowed ? DEMO_CONTINUE : GUI_NONE, 0, continue_allowed, 0);

    gui_state_icon_full(jd, GUI_CIRCLE_ARROW, gui_yel, _("Repeat"), GUI_SML, continue_allowed ? DEMO_REPLAY : GUI_NONE, 0, continue_allowed, 0);

#if defined(_WIN32) && defined(_MSC_VER) && !defined(__EMSCRIPTEN__)
    /* Microsoft and Windows Games can do it! */
#else
    if (!standalone)
        gui_state(jd, _("Delete"), GUI_SML, DEMO_DEL, 0);
#endif

    if (demo_paused || !console_gui_shown())
        gui_state_icon(jd, GUI_CROSS, gui_red, _("Exit"), GUI_SML, DEMO_QUIT, 0);
}

static int demo_end_gui(void)
{
    int id, jd, kd;

    if ((id = gui_vstack(0)))
    {
        gui_state_icon(id, GUI_GEAR, 0, _("Options"), GUI_SML, DEMO_CONF, 0);

        gui_space(id);

        kd = gui_title_header(id, demo_paused ? _("Replay Paused") : _("Replay Ends"),
                                  GUI_LRG, gui_gry, gui_red);

        gui_space(id);

        /* Only that is limit underneath it */
        const int continue_allowed = (get_max_game_stat() <= get_limit_game_stat() &&
                                      allow_exact_versions);

        if ((jd = (float) ((float) video.device_w / (float) video.device_h < (4.0f / 3.0f)) ? gui_vstack(id) : gui_harray(id)))
        {
            if ((float) ((float) video.device_w / (float) video.device_h < (4.0f / 3.0f)))
                demo_end_btns_vertical_gui(jd, continue_allowed);
            else
                demo_end_btns_horizontal_gui(jd, continue_allowed);
        }

        gui_pulse (kd, 1.2f);
        gui_layout(id, 0, 0);
    }

    return id;
}

static int demo_end_enter(struct state *st, struct state *prev, int intent)
{
    speed_manual = 0;
    faster       = 0;

    if (!demo_paused)
        game_proxy_filter(NULL);

    audio_ambient_fade_out(0.5f);
    audio_music_fade_out(demo_paused ? 0.2f : 2.0f);

    if (demo_paused && prev == &st_demo_play)
        audio_play("snd/2.2/game_pause.ogg", 1.0f);

    hud_hide();
#if NB_HAVE_PB_BOTH==1 && defined(__EMSCRIPTEN__)
    EM_ASM({ Neverball.WGCLhideGameHUD(); });
#endif

    return transition_slide(demo_end_gui(), 1, intent);
}

static void demo_end_paint(int id, float t)
{
    game_client_draw(0, t);
    gui_paint(id);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
    if (console_gui_shown())
    {
        if (demo_paused)
            console_gui_paused_paint();
        else
            console_gui_replay_eof_paint();
    }
#endif
    if (hud_visibility() || config_get_d(CONFIG_SCREEN_ANIMATIONS))
        hud_paint();
}

static void demo_end_timer(int id, float dt)
{
    game_step_fade(dt);
    gui_timer(id, dt);
    hud_timer(dt);

    if (!config_get_d(CONFIG_SCREEN_ANIMATIONS))
        hud_update(0, 0.0f);
}

static int demo_end_keybd(int c, int d)
{
    /* Only that is limit underneath it */
    const int continue_allowed = (get_max_game_stat() <= get_limit_game_stat() &&
                                  allow_exact_versions);

    if (d && KEY_IS_PAUSE(c))
    {
        if (demo_paused)
            return demo_end_action(continue_allowed ? GUI_BACK : GUI_NONE, 0);
        else if (c == KEY_EXIT)
            return demo_end_action(standalone ? DEMO_QUIT : GUI_BACK, 0);
    }

    return 1;
}

static int demo_end_buttn(int b, int d)
{
    if (d)
    {
        /* Only that is limit underneath it */
        const int continue_allowed = (get_max_game_stat() <= get_limit_game_stat() &&
                                      allow_exact_versions);

        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return demo_end_action(gui_token(active), gui_value(active));

        if (demo_paused)
        {
            if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b) ||
                config_tst_d(CONFIG_JOYSTICK_BUTTON_START, b))
                return demo_end_action(continue_allowed ?
                                       GUI_BACK : GUI_NONE, 0);
        }
        else if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return demo_end_action(GUI_BACK, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static int demo_del_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    if (st_global_animating() || tok == GUI_NONE)
        return 1;

    demo_replay_stop(tok == DEMO_DEL);
    audio_music_stop();
    return exit_state(&st_demo);
}

static int demo_del_gui(void)
{
    int id, jd, kd;

    if ((id = gui_vstack(0)))
    {
        kd = gui_title_header(id, _("Delete Replay?"), GUI_MED, GUI_COLOR_RED);
        gui_pulse(kd, 1.2f);
        gui_space(id);

        if ((jd = gui_vstack(id)))
        {
            if (!allow_exact_versions && get_max_game_stat() > get_limit_game_stat())
                gui_multi(jd,
                          _("The current replay with mismatched or\n"
                            "unknown level version including exceeded\n"
                            "level status limit will being deleted\n"
                            "from the user data."),
                          GUI_SML, GUI_COLOR_WHT);
            else if (!allow_exact_versions)
                gui_multi(jd,
                          _("The current replay with mismatched or\n"
                            "unknown level version will being deleted\n"
                            "from the user data."),
                          GUI_SML, GUI_COLOR_WHT);
            else if (get_max_game_stat() > get_limit_game_stat())
                gui_multi(jd,
                          _("The current replay with exceeded\n"
                            "level status limit will being deleted\n"
                            "from the user data."),
                          GUI_SML, GUI_COLOR_WHT);

            char warning_text[MAXSTR];
            SAFECPY(warning_text, _("Once deleted this replay,\n"
                                    "this action cannot be undone."));

            gui_multi(jd,
                      warning_text,
                      GUI_SML,
                      !allow_exact_versions || get_max_game_stat() > get_limit_game_stat() ? gui_red : gui_wht,
                      !allow_exact_versions || get_max_game_stat() > get_limit_game_stat() ? gui_red : gui_wht);

            gui_set_rect(jd, GUI_ALL);
        }

        gui_space(id);

        if ((jd = gui_harray(id)))
        {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            //if (current_platform == PLATFORM_PC) {
#endif
                if (get_max_game_stat() <= get_limit_game_stat() && allow_exact_versions)
                {
                    gui_start(jd, _("Keep"), GUI_SML, DEMO_QUIT, 0);
                    gui_state(jd, _("Delete"), GUI_SML, DEMO_DEL, 0);
                }
                else
                {
                    gui_label(jd, _("Keep"), GUI_SML, GUI_COLOR_GRY);
                    gui_start(jd, _("Delete"), GUI_SML, DEMO_DEL, 0);
                }
/*#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
            } else {
                if ((kd = gui_hstack(jd))) {
                    gui_filler(kd);
                    const int btn_keep_id = gui_label(kd, _("Keep"), GUI_SML, GUI_COLOR_WHT);
                    gui_space(kd);
                    console_gui_create_b_button(kd, config_get_d(CONFIG_JOYSTICK_BUTTON_B), 0);
                    gui_filler(kd);
                    gui_set_rect(kd, GUI_ALL);

                    if (get_max_game_stat() > get_limit_game_stat() || !allow_exact_versions)
                        gui_set_color(btn_keep_id, GUI_COLOR_GRY);
                }
                if ((kd = gui_hstack(jd))) {
                    gui_filler(kd);
                    gui_label(kd, _("Delete"), GUI_SML, GUI_COLOR_WHT);
                    gui_space(kd);
                    console_gui_create_a_button(kd, config_get_d(CONFIG_JOYSTICK_BUTTON_A), 0);
                    gui_filler(kd);
                    gui_set_rect(kd, GUI_ALL);
                }
            }
#endif*/
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int demo_del_enter(struct state *st, struct state *prev, int intent)
{
    audio_ambient_fade_out(0.5f);
    audio_music_fade_out(demo_paused ? 0.2f : 1.0f);
    audio_play(AUD_WARNING, 1.0f);
    return transition_slide(demo_del_gui(), 1, intent);
}

static int demo_del_keybd(int c, int d)
{
    if (d && c == KEY_EXIT) {
        if (!allow_exact_versions || get_max_game_stat() > get_limit_game_stat())
            audio_play(AUD_DISABLED, 1.0f);
        else return demo_del_action(DEMO_QUIT, 0);
    }

    return 1;
}

static int demo_del_buttn(int b, int d)
{
    if (d) {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return demo_del_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b)) {
            if (!allow_exact_versions || get_max_game_stat() > get_limit_game_stat())
                audio_play(AUD_DISABLED, 1.0f);
            else return demo_del_action(DEMO_QUIT, 0);
        }
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static int demo_compat_gui(void)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        gui_title_header(id, _("Warning!"), GUI_MED, GUI_COLOR_RED);
        gui_space(id);

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
        if (curr_mode() == MODE_CAMPAIGN && !game_compat_campaign && game_compat_map)
            gui_multi(id, _("The current replay was recorded with a\n"
                            "limited time of this level on campaign.\n"),
                      GUI_SML, GUI_COLOR_WHT);
        else if (curr_mode() == MODE_CAMPAIGN && !game_compat_campaign)
            gui_multi(id, _("The current replay was recorded with a\n"
                            "limited time and different (or unknown) version\n"
                            "of this level on campaign.\n"
                            "Be prepared to encounter visual errors.\n"),
                      GUI_SML, GUI_COLOR_WHT);
        else
#endif
             gui_multi(id, _("The current replay was recorded with a\n"
                             "different (or unknown) version of this level.\n"
                             "Be prepared to encounter visual errors.\n"),
                       GUI_SML, GUI_COLOR_WHT);

        gui_layout(id, 0, 0);
    }

    return id;
}

static int demo_compat_enter(struct state *st, struct state *prev, int intent)
{
    audio_play(AUD_WARNING, 1.0f);

    check_compat         = 0;
    allow_exact_versions = game_compat_map;

    return transition_slide(demo_compat_gui(), 1, intent);
}

static void demo_compat_timer(int id, float dt)
{
    game_step_fade(dt);
    gui_timer(id, dt);
}

static int demo_compat_keybd(int c, int d)
{
    if (d && c == KEY_EXIT) return demo_pause_goto(0);

    return 1;
}

static int demo_compat_buttn(int b, int d)
{
    if (d)
    {
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return goto_state(&st_demo_play);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return demo_pause_goto(0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static float phi, theta;

static int   demo_look_panning;
static float demo_look_stick_x[2],
             demo_look_stick_y[2],
             demo_look_stick_z;

static int demo_look_enter(struct state *st, struct state *prev, int intent)
{
    demo_look_stick_x[0] = 0;
    demo_look_stick_y[0] = 0;
    demo_look_stick_x[1] = 0;
    demo_look_stick_y[1] = 0;
    demo_look_stick_z = 0;
    phi = 0;
    theta = 0;
    return 0;
}

static int demo_look_leave(struct state *st, struct state *next, int id, int intent)
{
    if (next == &st_null)
    {
        demo_replay_stop(0);

        demo_dir_free(demo_items);
        demo_items = NULL;
    }

    return 0;
}

static void demo_look_timer(int id, float dt)
{
    theta += demo_look_stick_x[1] *  2 * dt;
    phi   += demo_look_stick_y[1] * -2 * dt;

    if (phi > +90.0f)    phi    = +90.0f;
    if (phi < -90.0f)    phi    = -90.0f;

    if (theta > +180.0f) theta -= 360.0f;
    if (theta < -180.0f) theta += 360.0f;

    float look_moves[2] = {
        (fcosf((V_PI * theta) / 180) * +demo_look_stick_x[0]) +
        (fsinf((V_PI * theta) / 180) * -demo_look_stick_y[0]),
        (fcosf((V_PI * theta) / 180) * +demo_look_stick_y[0]) +
        (fsinf((V_PI * theta) / 180) * +demo_look_stick_x[0]) };

    game_look_v2(look_moves[0]     * (dt * 5),
                 demo_look_stick_z * (dt * 5),
                 look_moves[1]     * (dt * 5),
                 phi, theta);
}

static void demo_look_paint(int id, float t)
{
    game_client_draw(0, t);
}

static void demo_look_point(int id, int x, int y, int dx, int dy)
{
    if (demo_look_panning)
    {
        phi   += 90.0f  * dy / video.device_h;
        theta += 180.0f * dx / video.device_w;

        if (phi > +90.0f)    phi    = +90.0f;
        if (phi < -90.0f)    phi    = -90.0f;

        if (theta > +180.0f) theta -= 360.0f;
        if (theta < -180.0f) theta += 360.0f;

        game_look(phi, theta);
    }
}

static void demo_look_stick(int id, int a, float v, int bump)
{
    if (config_tst_d(CONFIG_JOYSTICK_AXIS_X0, a))
        demo_look_stick_x[0] = v;
    if (config_tst_d(CONFIG_JOYSTICK_AXIS_Y0, a))
        demo_look_stick_y[0] = v;
    if (config_tst_d(CONFIG_JOYSTICK_AXIS_X1, a))
        demo_look_stick_x[1] = v;
    if (config_tst_d(CONFIG_JOYSTICK_AXIS_Y1, a))
        demo_look_stick_y[1] = v;
}

static int demo_look_click(int b, int d)
{
    if (d && config_tst_d(CONFIG_MOUSE_CAMERA_R, b))
        demo_look_panning = 1;
    else if (config_tst_d(CONFIG_MOUSE_CAMERA_R, b))
        demo_look_panning = 0;

    return 1;
}

static int demo_look_keybd(int c, int d)
{
    if (d)
    {
        if (c == KEY_EXIT || c == KEY_LOOKAROUND)
            return exit_state(&st_demo_play);
        if (c == SDLK_LSHIFT)
            demo_look_stick_z = -1;
        if (c == SDLK_SPACE)
            demo_look_stick_z = 1;
    }
    else if (!d)
    {
        if (c == SDLK_LSHIFT || c == SDLK_SPACE)
            demo_look_stick_z = 0;
    }

    return 1;
}

static int demo_look_buttn(int b, int d)
{
    if (d && (config_tst_d(CONFIG_JOYSTICK_BUTTON_START, b)))
        return goto_state(&st_demo_play);

    return 1;
}

/*---------------------------------------------------------------------------*/

struct state st_demo_restricted = {
    demo_restricted_enter,
    demo_restricted_leave,
    shared_paint,
<<<<<<< HEAD
    demo_restricted_timer,
    shared_point,
    shared_stick,
=======
    demo_timer,
    demo_point,
    demo_stick,
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
    shared_angle,
    shared_click_basic,
    demo_restricted_keybd,
    demo_restricted_buttn
};

struct state st_demo = {
    demo_enter,
    demo_leave,
    demo_paint,
    shared_timer,
    shared_point,
    demo_stick,
    shared_angle,
    demo_click,
    demo_keybd,
    demo_buttn,
    NULL,
    NULL,
    demo_shared_fade
};

struct state st_demo_play = {
    demo_play_enter,
    demo_play_leave,
    demo_play_paint,
    demo_play_timer,
    NULL,
    demo_play_stick,
    NULL,
    demo_play_click,
    demo_play_keybd,
    demo_play_buttn,
    demo_play_wheel,
    NULL,
    demo_shared_fade
};

struct state st_demo_end = {
    demo_end_enter,
    demo_leave,
    demo_end_paint,
    demo_end_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    demo_end_keybd,
    demo_end_buttn
};

struct state st_demo_del = {
    demo_del_enter,
    demo_leave,
    shared_paint,
    shared_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click,
    demo_del_keybd,
    demo_del_buttn,
    NULL,
    NULL,
    demo_shared_fade
};

struct state st_demo_compat = {
    demo_compat_enter,
    demo_leave,
    shared_paint,
    demo_compat_timer,
    shared_point,
    shared_stick,
    shared_angle,
    shared_click_basic,
    demo_compat_keybd,
    demo_compat_buttn
};

struct state st_demo_look = {
    demo_look_enter,
    demo_look_leave,
    demo_look_paint,
    demo_look_timer,
    demo_look_point,
    demo_look_stick,
    NULL,
    demo_look_click,
    demo_look_keybd,
    demo_look_buttn
};
