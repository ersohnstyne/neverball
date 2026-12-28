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

#include <assert.h>

/*
 * HACK: Used with console version
 */
#include "console_control_gui.h"

#include "glext.h"
#include "config.h"
#include "audio.h"
#include "video.h"
#include "geom.h"
#include "lang.h"
#include "gui.h"
#include "transition.h"

#include "st_common.h"
#include "st_setup.h"

#if NB_HAVE_PB_BOTH!=1 && defined(SWITCHBALL_GUI)
#error Security compilation error: Preprocessor definitions can be used it, \
       once you have transferred or joined into the target Discord Server, \
       and verified and promoted as Developer Role. \
       This invite link can be found under https://discord.gg/qnJR263Hm2/.
#endif

#define AUD_MENU     "snd/menu.ogg"
#define AUD_BACK     "snd/back.ogg"
#define AUD_DISABLED "snd/disabled.ogg"

/* Macros helps with the action game menu. */

#define GENERIC_GAMEMENU_ACTION                      \
        if (st_global_animating() ||                 \
            time_state() < 0.1f) {                   \
            audio_play(AUD_DISABLED, 1.0f);          \
            return 1;                                \
        } else audio_play(GUI_BACK == tok ?          \
                          AUD_BACK :                 \
                          (GUI_NONE == tok ?         \
                           AUD_DISABLED : AUD_MENU), \
                          1.0f)

#define GAMEPAD_GAMEMENU_ACTION_SCROLL(tok1, tok2, itemstep) \
        if (st_global_animating() || time_state() < 0.1f) {  \
            audio_play(AUD_DISABLED, 1.0f);                  \
            return 1;                                        \
        } else if (tok == tok1 || tok == tok2) {             \
            if (tok == tok1)                                 \
                audio_play(first > 1 ?                       \
                           AUD_MENU : AUD_DISABLED, 1.0f);   \
            if (tok == tok2)                                 \
                audio_play(first + itemstep < total ?        \
                           AUD_MENU : AUD_DISABLED, 1.0f);   \
        } else GENERIC_GAMEMENU_ACTION

#if defined(__WII__)
/* We're using SDL 1.2 on Wii, which has SDLKey instead of SDL_Keycode. */
typedef SDLKey SDL_Keycode;
#endif

/*---------------------------------------------------------------------------*/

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

/*---------------------------------------------------------------------------*/

/*
 * Conf screen GUI helpers.
 */

void conf_slider(int id, const char *text,
                 int token, int value,
                 int *ids, int num)
{
    int jd, kd, i;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        /* A series of empty buttons forms a "slider". */

        for (i = num - 1; i >= 0; i--)
        {
            ids[i] = gui_state(kd, NULL, GUI_SML, token, i);

            gui_set_hilite(ids[i], (i == value));
        }

        gui_label(jd, text, GUI_SML, 0, 0);
    }
}

int  conf_slider_v2(int id, const char *text, int tok, int val)
{
    int jd, kd, ld = 0, md = 0;

    if ((jd = gui_harray(id)) && (kd = gui_hstack(jd)))
    {
#ifdef SWITCHBALL_GUI
        ld = gui_maybe_img(kd, "gui/navig/arrow_right_disabled.png",
                               "gui/navig/arrow_right.png",
                               tok, GUI_NONE, 1);
#else
        ld = gui_maybe(kd, GUI_TRIANGLE_RIGHT, tok, GUI_NONE, 1);
#endif
        gui_set_state(ld, tok, +1);

        gui_filler(kd);

        md = gui_label(kd, _("XXXXXX"), GUI_SML, gui_wht, gui_wht);

        if (val == 0) gui_set_label(md, _("Off"));
        else
        {
            char valattr[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(valattr, sizeof (valattr),
#else
            sprintf(valattr,
#endif
                    "%d %%", val * 10);

            gui_set_label(md, valattr);
        }

        gui_set_count(md, val);

        gui_filler(kd);

#ifdef SWITCHBALL_GUI
        ld = gui_maybe_img(kd, "gui/navig/arrow_left_disabled.png",
                               "gui/navig/arrow_left.png",
                               tok, GUI_NONE, 1);
#else
        ld = gui_maybe(kd, GUI_TRIANGLE_RIGHT, tok, GUI_NONE, 1);
#endif
        gui_set_state(ld, tok, -1);

        gui_label(jd, text, GUI_SML, 0, 0);
    }

    return md;
}

void conf_set_slider_v2(int id, int val)
{
    if (val == 0) gui_set_label(id, _("Off"));
    else
    {
        char valattr[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(valattr, sizeof (valattr),
#else
        sprintf(valattr,
#endif
                "%d %%", val * 10);

        gui_set_label(id, valattr);
    }

    gui_set_count(id, val);
}

int conf_state(int id, const char *label, const char *text, int token)
{
    int jd, kd, rd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        rd = gui_state(kd, text, GUI_SML, token, 0);
        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return rd;
}

int conf_start(int id, const char *label, const char *text, int token)
{
    int jd, kd, rd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        rd = gui_start(kd, text, GUI_SML, token, 0);
        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return rd;
}

int conf_state_icon(int id, const char *label, const char *icon, const char *text, int token)
{
    int jd, kd, rd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        rd = gui_state_icon(kd, GUI_TRIANGLE_RIGHT, 0, text, GUI_SML, token, 0);
        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return rd;
}

int conf_start_icon(int id, const char *label, const char *icon, const char *text, int token)
{
    int jd, kd, rd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        rd = gui_start_icon(kd, GUI_TRIANGLE_RIGHT, 0, text, GUI_SML, token, 0);
        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return rd;
}

int conf_toggle_simple(int id, const char *label, int token, int value,
                       int value1, int value0)
{
    int jd = 0, kd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        int btn0, btn1;

        btn1 = gui_label(kd, GUI_CHECKMARK, GUI_SML, GUI_COLOR_GRN);
        btn0 = gui_label(kd, GUI_CROSS,     GUI_SML, GUI_COLOR_RED);

        gui_set_font(btn1, "ttf/DejaVuSans-Bold.ttf");
        gui_set_font(btn0, "ttf/DejaVuSans-Bold.ttf");

        gui_set_state(btn1, token, value1);
        gui_set_state(btn0, token, value0);

        gui_set_hilite(btn0, (value == value0));
        gui_set_hilite(btn1, (value == value1));

        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return kd;
}

int conf_toggle(int id, const char *label, int token, int value,
                const char *text1, int value1,
                const char *text0, int value0)
{
    int jd = 0, kd = 0;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        int btn0, btn1;

        btn0 = gui_state(kd, text0, GUI_SML, token, value0);
        btn1 = gui_state(kd, text1, GUI_SML, token, value1);

        gui_set_hilite(btn0, (value == value0));
        gui_set_hilite(btn1, (value == value1));

        gui_label(jd, label, GUI_SML, 0, 0);
    }

    return kd;
}

void conf_set_toggle(int id, int value)
{
    int btn0 = gui_child(id, 0);
    int btn1 = gui_child(id, 1);

    if (value == 0)
    {
        gui_set_hilite(btn0, 1);
        gui_set_hilite(btn1, 0);
        gui_pulse(btn0, 1.2f);
    }

    if (value == 1)
    {
        gui_set_hilite(btn0, 0);
        gui_set_hilite(btn1, 1);
        gui_pulse(btn1, 1.2f);
    }
}

void conf_header(int id, const char *text, int token)
{
    int jd = 0, kd = 0;

    if ((jd = gui_hstack(id)))
    {
        gui_label(jd, text, GUI_SML, 0, 0);
        gui_filler(jd);
        gui_space(jd);

#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (current_platform == PLATFORM_PC && !console_gui_shown())
#endif
        {
            if ((kd = gui_hstack(jd)))
            {
                const int icn_id = gui_label(kd, GUI_CROSS, GUI_SML, GUI_COLOR_RED);
                gui_label(kd, _("Back"), GUI_SML, GUI_COLOR_WHT);
                gui_set_font(icn_id, "ttf/DejaVuSans-Bold.ttf");

                gui_set_state(kd, token, 0);
                gui_set_rect(kd, GUI_ALL);
            }
        }
    }

    gui_space(id);
}

void conf_select(int id, const char *text, int token, int value,
                 const struct conf_option *opts, int num)
{
    int jd, kd, ld;

    if ((jd = gui_harray(id)) && (kd = gui_harray(jd)))
    {
        for (int i = 0; i < num; i++)
        {
            ld = gui_state(kd, _(opts[i].text), GUI_SML,
                           token, opts[i].value);

            gui_set_hilite(ld, (opts[i].value == value));
        }

        gui_label(jd, text, GUI_SML, 0, 0);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * Code shared by most screens (not just conf screens).
 *
 * FIXME: This probably makes ball/st_shared.c obsolete.
 */

static int (*common_action)(int tok, int val);

void common_init(int (*action_fn)(int, int))
{
    common_action = action_fn;
}

int common_leave(struct state *st, struct state *next, int id, int intent)
{
    return transition_slide(id, 0, intent);
}

void common_paint(int id, float st)
{
    gui_paint(id);
}

void common_timer(int id, float dt)
{
    gui_timer(id, dt);
}

void common_point(int id, int x, int y, int dx, int dy)
{
    gui_pulse(gui_point(id, x, y), 1.2f);
}

void common_stick(int id, int a, float v, int bump)
{
    gui_pulse(gui_stick(id, a, v, bump), 1.2f);
}

int common_click(int b, int d)
{
    if (config_tst_d(CONFIG_MOUSE_CANCEL_MENU, b))
        return common_action(GUI_BACK, 0);

    if (gui_click(b, d))
    {
        int active = gui_active();
        return common_action(gui_token(active), gui_value(active));
    }
    return 1;
}

int common_keybd(int c, int d)
{
    if (d)
    {
        if (c == KEY_EXIT)
            return common_action(GUI_BACK, 0);

        if (c == SDLK_LEFTBRACKET)
            return common_action(GUI_PREV, 0);

        if (c == SDLK_RIGHTBRACKET)
            return common_action(GUI_NEXT, 0);
    }

    return 1;
}

int common_buttn(int b, int d)
{
    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return common_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return common_action(GUI_BACK, 0);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_L1, b))
            return common_action(GUI_PREV, 0);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_R1, b))
            return common_action(GUI_NEXT, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/*
 * Internal screen state for in-game settings (including WGCL system settings)
 */
struct state st_perf_warning;

struct state st_video;
struct state st_video_advanced;
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
struct state st_display;
#endif
#if !defined(RESIZEABLE_WINDOW)
struct state st_resol;
#endif
struct state st_restart_required;

/*---------------------------------------------------------------------------*/

static void (*conf_bg_paint_fn)(float) = NULL;

static int common_allowfade;
static int is_common_bg;

void conf_common_bg_paint(void (*fn)(float))
{
    conf_bg_paint_fn = fn;
}

void conf_common_init(int (*action_fn)(int, int), int allowfade)
{
    common_allowfade = allowfade;

    if (common_allowfade)
    {
        back_init("back/gui.png");
        is_common_bg = 1;

        if (!game_setup_process())
#if NB_HAVE_PB_BOTH==1
            audio_music_fade_to(0.5f, switchball_useable() ? "bgm/title-switchball.ogg" :
                                                           _("bgm/title.ogg"), 1);
#else
            audio_music_fade_to(0.5f, "gui/bgm/inter.ogg", 1);
#endif
    }

    common_init(action_fn);
}

int conf_common_leave(struct state *st, struct state *next, int id, int intent)
{
    config_save();

    if (common_allowfade && is_common_bg)
    {
        is_common_bg = 0;
        back_free();
    }

    return transition_slide(id, 0, intent);
}

void conf_common_paint(int id, float t)
{
    if (conf_bg_paint_fn)
    {
        conf_bg_paint_fn(t);
    }
    else
    {
        video_set_perspective((float) config_get_d(CONFIG_VIEW_FOV), 0.1f, FAR_DIST);
        back_draw_easy();
    }

    if (is_common_bg) back_draw_easy();

    gui_paint(id);

    if (curr_state() != &st_perf_warning) {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (current_platform != PLATFORM_PC || console_gui_shown())
            console_gui_list_paint();
#endif
    }
}

/*---------------------------------------------------------------------------*/

enum
{
    PERF_WARNING_DO_IT = GUI_LAST,
};

static int perf_warning_autoconfig = 0;
static int perf_warning_mode       = -1;
static int perf_warning_value;

static int perf_warning_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    int f = config_get_d(CONFIG_FULLSCREEN);
    int w = config_get_d(CONFIG_WIDTH);
    int h = config_get_d(CONFIG_HEIGHT);
    int r = 1;

    if (tok == PERF_WARNING_DO_IT && perf_warning_autoconfig) {
        audio_play("snd/2.2/game_button_down.ogg", 1.0f);
        goto_state(&st_null);
#if ENABLE_DUALDISPLAY==1
        r = video_mode_auto_config(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
        r = video_mode_auto_config(f, w, h);
#endif
        if (r) r = exit_state(&st_video);
        else
        {
#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif
            if (r) r = exit_state(&st_video);
        }

        if (r) config_set_d(CONFIG_CAMERA_SHAKE, 1);

        config_save();

        perf_warning_autoconfig = 0;
        perf_warning_mode       = -1;
        return r;
    }

    if (tok == PERF_WARNING_DO_IT) switch (perf_warning_mode)
    {
#if ENABLE_MOTIONBLUR!=0
        case 0: config_tgl_d(CONFIG_MOTIONBLUR); break;
#endif
        case 1:
        {
            goto_state(&st_null);
            config_set_d(CONFIG_REFLECTION,           perf_warning_value);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID,   5);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, perf_warning_value);

            config_save();

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif
            if (r)
            {
                config_set_d(CONFIG_GRAPHIC_RESTORE_ID,   -1);
                config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, 0);
            }
        }
        break;

        case 2:
        {
            goto_state(&st_null);
            config_set_d(CONFIG_MULTISAMPLE,          perf_warning_value);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID,   4);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, perf_warning_value);

            config_save();

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif
            if (r)
            {
                config_set_d(CONFIG_GRAPHIC_RESTORE_ID,   -1);
                config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, 0);
            }
        }
        break;

        case 3:
        {

        }
        break;
    }

    if (r) {
        if (perf_warning_autoconfig) {
            perf_warning_autoconfig = 0;
            return exit_state(&st_video);
        }

        perf_warning_mode = -1;
        return exit_state(&st_video_advanced);
    } else return 0;
}

static int perf_warning_confirm_btns(int pd, int enabled)
{
    int id;

    const char *s_enable  = N_("Enable");
    const char *s_disable = N_("Disable");

    if ((id = gui_harray(pd))) {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (current_platform != PLATFORM_PC || console_gui_shown()) {
            int jd;

            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _("Cancel"), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_b_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_B), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _(enabled ? s_enable : s_disable), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_a_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_A), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
        } else
#endif
        {
            gui_start(id, _("Cancel"), GUI_SML, GUI_BACK, 0);
            gui_state(id, _(enabled ? s_enable : s_disable),
                          GUI_SML, PERF_WARNING_DO_IT, enabled);
        }
    }

    return id;
}

static int perf_warning_confirm_autoconfig_btns(int pd)
{
    int id;

    if ((id = gui_harray(pd))) {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (current_platform != PLATFORM_PC || console_gui_shown()) {
            int jd;

            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _("Cancel"), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_b_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_B), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _("Start"), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_a_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_A), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
        } else
#endif
        {
            gui_start(id, _("Cancel"), GUI_SML, GUI_BACK, 0);
            gui_state(id, _("Start"),
                          GUI_SML, PERF_WARNING_DO_IT, 1);
        }
    }

    return id;
}

static int perf_warning_confirm_range_btns(int pd, int higher)
{
    int id;

    const char *s_higher = N_("Higher");
    const char *s_lower  = N_("Lower");

    if ((id = gui_harray(pd))) {
#if NB_HAVE_PB_BOTH==1 && !defined(__EMSCRIPTEN__)
        if (current_platform != PLATFORM_PC || console_gui_shown()) {
            int jd;

            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _("Cancel"), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_b_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_B), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
            if ((jd = gui_hstack(id))) {
                gui_filler(jd);
                gui_label(jd, _(higher ? s_higher : s_lower), GUI_SML, GUI_COLOR_WHT);
                gui_space(jd);
                console_gui_create_a_button(jd, config_get_d(CONFIG_JOYSTICK_BUTTON_A), 0);
                gui_filler(jd);
                gui_set_rect(jd, GUI_ALL);
            }
        } else
#endif
        {
            gui_start(id, _("Cancel"), GUI_SML, GUI_BACK, 0);
            gui_state(id, _(higher ? s_higher : s_lower),
                          GUI_SML, PERF_WARNING_DO_IT, perf_warning_value);
        }
    }

    return id;
}

static int perf_warning_autoconfig_gui(void)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Warning"), GUI_MED, gui_red, gui_red);
        gui_space(id);

        const char *s0 =
                   N_("Using Auto-Configure may take a while\n"
                      "to calculate on your device specifications.\n"
                      "Start Auto-Configuration for now?");
        gui_multi(id, _(s0), GUI_SML, gui_wht, gui_wht);

        gui_space(id);
        perf_warning_confirm_autoconfig_btns(id);
    }

    gui_layout(id, 0, 0);

    return id;
}

#if ENABLE_MOTIONBLUR!=0
static int perf_warning_motionblur_gui(int enabled)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Warning"), GUI_MED, gui_red, gui_red);

        gui_space(id);

        const int videocard_recommended = glext_get_recommended();

        const char *s_disable_recommended =
                   N_("Disabling motion blur is not recommended.\n"
                      "Disable it anyway?\n"
                      "This may decrease performance.");
        const char *s_disable =
                   N_("Disable motion blur?\n"
                      "This may decrease performance.");

        const char *s_enable_recommended =
                   N_("Enable motion blur?\n"
                      "This may increase performance.");
        const char *s_enable =
                   N_("Your video card may not fully support\n"
                      "this feature.\n"
                      "If you experience slower performance,\n"
                      "please disable it.\n"
                      "Enable it anyway?");

        gui_multi(id, _(enabled ? (videocard_recommended ? s_enable_recommended : s_enable) :
                                  (videocard_recommended ? s_disable_recommended : s_disable)),
                      GUI_SML, gui_wht, gui_wht);

        gui_space(id);
        perf_warning_confirm_btns(id, enabled);
    }

    gui_layout(id, 0, 0);

    return id;
}
#endif

static int perf_warning_refl_gui(int enabled)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Warning"), GUI_MED, gui_red, gui_red);

        gui_space(id);

        const int videocard_recommended = glext_get_recommended();

        const char *s_disable_recommended =
                   N_("Disabling reflection is not recommended.\n"
                      "Disable it anyway?\n"
                      "This may decrease performance.");
        const char *s_disable =
                   N_("Disable reflection?\n"
                      "This may decrease performance.");

        const char *s_enable_recommended =
                   N_("Enable reflection?\n"
                      "This may increase performance.");
        const char *s_enable =
                   N_("Your video card may not fully support\n"
                      "this feature.\n"
                      "If you experience slower performance,\n"
                      "please disable it.\n"
                      "Enable it anyway?");

        gui_multi(id, _(enabled ? (videocard_recommended ? s_enable_recommended : s_enable) :
                                  (videocard_recommended ? s_disable_recommended : s_disable)),
                      GUI_SML, gui_wht, gui_wht);

        gui_space(id);
        perf_warning_confirm_btns(id, enabled);
    }

    gui_layout(id, 0, 0);

    return id;
}

static int perf_warning_sampling_gui(int value)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Warning"), GUI_MED, gui_red, gui_red);

        gui_space(id);

        const int can_higher = value <= perf_warning_value;

        const char *s_lower =
                   N_("Set this to lower Antialiasing (Multisample)\n"
                      "decreases your video quality.\n"
                      "Lower this value?");

        const char *s_higher =
                   N_("Set this to higher Antialiasing (Multisample)\n"
                      "increases your video quality.\n"
                      "Higher this value?");

        gui_multi(id, _(can_higher ? s_higher : s_lower),
                      GUI_SML, gui_wht, gui_wht);

        gui_space(id);
        perf_warning_confirm_range_btns(id, can_higher);
    }

    gui_layout(id, 0, 0);

    return id;
}

static int gamepad_perf_warning_value = 0;

static int perf_warning_enter(struct state *st, struct state *prev, int intent)
{
    audio_play("snd/warning.ogg", 1.0f);

    conf_common_init(perf_warning_action, 1);

    if (perf_warning_autoconfig)
        return transition_slide(perf_warning_autoconfig_gui(), 1, intent);
    else
#if ENABLE_MOTIONBLUR!=0
    if (perf_warning_mode == 0) {
        gamepad_perf_warning_value = !config_get_d(CONFIG_MOTIONBLUR);
        return transition_slide(
            perf_warning_motionblur_gui(!config_get_d(CONFIG_MOTIONBLUR)),
            1, intent);
    } else
#endif
    if (perf_warning_mode == 1) {
        gamepad_perf_warning_value = !config_get_d(CONFIG_REFLECTION);
        return transition_slide(
            perf_warning_refl_gui(!config_get_d(CONFIG_REFLECTION)),
            1, intent);
    } else if (perf_warning_mode == 2) {
        gamepad_perf_warning_value = config_get_d(CONFIG_MULTISAMPLE);
        return transition_slide(
            perf_warning_sampling_gui(config_get_d(CONFIG_MULTISAMPLE)),
            1, intent);
    } else return 0;
}

static int perf_warning_buttn(int b, int d)
{
    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return perf_warning_action(PERF_WARNING_DO_IT, gamepad_perf_warning_value);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return perf_warning_action(GUI_BACK, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

enum
{
    VIDEO_SCREENANIMATIONS = GUI_LAST,
    VIDEO_DISPLAY,
    VIDEO_FULLSCREEN,
    VIDEO_WIDESCREEN,
    VIDEO_RESOLUTION,
    VIDEO_TEXTURES,
    VIDEO_HMD,
    VIDEO_AUTO_CONFIGURE,
    VIDEO_ADVANCED
};

static struct state *video_back;

static int transitions_id = 0;
static int fullscreen_id  = 0;
static int textures_id    = 0;

int goto_video(struct state *returnable)
{
    video_back = returnable;

    return goto_state(&st_video);
}

static int video_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    int f = config_get_d(CONFIG_FULLSCREEN);
    int w = config_get_d(CONFIG_WIDTH);
    int h = config_get_d(CONFIG_HEIGHT);
    int r = 1;

    /* Revert values */
    int oldHmd   = config_get_d(CONFIG_HMD);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
    int oldF = config_get_d(CONFIG_FULLSCREEN);
#endif

    switch (tok)
    {
        case GUI_BACK:
            exit_state(video_back);
            video_back = NULL;
            break;

        case VIDEO_SCREENANIMATIONS:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            config_set_d(CONFIG_SCREEN_ANIMATIONS, val);
            config_set_d(CONFIG_TRANSITIONS,       val);
            config_save();

#if NB_HAVE_PB_BOTH==1
            conf_set_toggle(transitions_id, config_get_d(CONFIG_SCREEN_ANIMATIONS) == 0 || config_get_d(CONFIG_TRANSITIONS) == 0);
#else
            conf_set_toggle(transitions_id, config_get_d(CONFIG_SCREEN_ANIMATIONS) != 0 && config_get_d(CONFIG_TRANSITIONS) != 0);
#endif
            break;

        case VIDEO_DISPLAY:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
            return goto_state(&st_display);
#endif
            break;

        case VIDEO_FULLSCREEN:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
            if (oldF == val) return 1;
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            goto_state(&st_null);
            if ((r = video_fullscreen(val)))
            {
#if NB_HAVE_PB_BOTH==1
                conf_set_toggle(fullscreen_id, config_get_d(CONFIG_FULLSCREEN) == 0);
#else
                conf_set_toggle(fullscreen_id, config_get_d(CONFIG_FULLSCREEN) != 0);
#endif
                r = exit_state(&st_video);
            }
            else if ((r = video_fullscreen(val))) r = exit_state(&st_video);
            else
            {
                config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 0);
                config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            }

            config_save();
#endif
            break;

        /*case VIDEO_WIDESCREEN:
#if defined(__WII__)
            config_set_d(CONFIG_WIDESCREEN, val);
            w = val ? 854 : 640;
            config_set_d(CONFIG_WIDTH, w);
            video_set_window_size(w, 480);
#endif
            break;*/

        case VIDEO_RESOLUTION:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
#ifndef RESIZEABLE_WINDOW
            return goto_state(&st_resol);
#endif
#endif
            break;

        case VIDEO_HMD:
            if (oldHmd == val) return 1;
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            goto_state(&st_restart_required);
#else
            goto_state(&st_null);
            config_set_d(CONFIG_HMD, val);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 6);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif

            if (r) r = exit_state(&st_video);
            else
            {
                config_set_d(CONFIG_HMD, oldHmd);
#if ENABLE_DUALDISPLAY==1
                r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
                r = video_mode(f, w, h);
#endif
                if (r) exit_state(&st_video);
            }
#endif

            config_save();

            break;

        case VIDEO_TEXTURES:
            audio_play(val != 2 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            config_set_d(CONFIG_TEXTURES, val);
            config_save();
#if NB_HAVE_PB_BOTH==1
            conf_set_toggle(textures_id, config_get_d(CONFIG_TEXTURES) == 1);
#else
            conf_set_toggle(textures_id, config_get_d(CONFIG_TEXTURES) != 1);
#endif
            break;

        case VIDEO_AUTO_CONFIGURE:
            perf_warning_autoconfig = 1;
            return goto_state(&st_perf_warning);

        case VIDEO_ADVANCED:
            return goto_state(&st_video_advanced);
    }

    return r;
}

static int video_gui(void)
{
#ifndef __EMSCRIPTEN__
    int id, jd, autoconf_id = 0;
#else
    int id, autoconf_id = 0;
#endif

<<<<<<< HEAD
    transitions_id = 0;
    fullscreen_id  = 0;
    textures_id    = 0;

    if ((id = gui_vstack(0)))
    {
        conf_header(id, _("Graphics"), GUI_BACK);

#ifdef SWITCHBALL_GUI
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifndef __EMSCRIPTEN__
        SDL_DisplayMode dpyMode;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        const SDL_DisplayMode *_tmp_dpyMode = SDL_GetCurrentDisplayMode(config_get_d(CONFIG_DISPLAY));
        assert(_tmp_dpyMode); if (_tmp_dpyMode) dpyMode = *_tmp_dpyMode;
=======
    int id;

    if ((id = gui_vstack(0)))
    {
#ifndef __EMSCRIPTEN__
        char resolution[sizeof ("12345678 x 12345678")];
        const char *display;
        int dpy = config_get_d(CONFIG_DISPLAY);
        int jd;

        sprintf(resolution, "%d x %d", video.window_w, video.window_h);

        if (!(display = SDL_GetDisplayName(dpy)))
            display = _("Unknown Display");
#endif

        conf_header(id, _("Graphics"), GUI_BACK);

#ifndef __EMSCRIPTEN__
        if ((jd = conf_state(id, _("Display"), "Longest Name", VIDEO_DISPLAY)))
        {
            gui_set_trunc(jd, TRUNC_TAIL);
            gui_set_label(jd, display);
        }
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

        int num_displays = 0;
        SDL_DisplayID *display_id = SDL_GetDisplays(&num_displays);
        if (display_id) SDL_free(display_id);
#else
        const int num_displays = SDL_GetNumVideoDisplays();
        SDL_GetCurrentDisplayMode(config_get_d(CONFIG_DISPLAY), &dpyMode);
#endif

        int dpy = config_get_d(CONFIG_DISPLAY);
        const char *display;
        int out_num_displays = 0;
        if (!(display = video_get_display_name(dpy, &out_num_displays)))
            display = _("Unknown Display");

        char dpy_info[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(dpy_info, sizeof (dpy_info),
#else
        sprintf(dpy_info,
#endif
                "%s\n"
                "%d x %d - %d Hz",
                display,
                dpyMode.w, dpyMode.h, dpyMode.refresh_rate);
        gui_multi(id, dpy_info, GUI_SML, gui_wht, gui_wht);

        gui_space(id);
#endif
#endif

#if NB_HAVE_PB_BOTH==1
        transitions_id = conf_toggle_simple(id, _("Screen Animations / UI Transitions"), VIDEO_SCREENANIMATIONS,
                                                config_get_d(CONFIG_SCREEN_ANIMATIONS) != 0 && config_get_d(CONFIG_TRANSITIONS) != 0, 1, 0);
#else
        transitions_id = conf_toggle(id, _("Screen Animations / UI Transitions"), VIDEO_SCREENANIMATIONS,
                                         config_get_d(CONFIG_SCREEN_ANIMATIONS) != 0 && config_get_d(CONFIG_TRANSITIONS) != 0, _("On"), 1, _("Off"), 0);
#endif

#if ENABLE_HMD && !defined(__EMSCRIPTEN__)
        gui_space(id);
#if NB_HAVE_PB_BOTH==1
        conf_toggle_simple(id, _("HMD"), VIDEO_HMD,
                               config_get_d(CONFIG_HMD), 1, 0);
#else
        conf_toggle(id, _("HMD"), VIDEO_HMD,
                        config_get_d(CONFIG_HMD), _("On"), 1, _("Off"), 0);
#endif
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        gui_space(id);

        /* This ignores display configurations, sorry for incoherence problems. */
#if !defined(__EMSCRIPTEN__) && NB_STEAM_API==0
        if (num_displays > 1)
            if ((jd = conf_state(id, _("Display"), "Super Longest Name",
                                     VIDEO_DISPLAY)))
            {
                gui_set_trunc(jd, TRUNC_TAIL);
                gui_set_label(jd, video_get_display_name(dpy, &out_num_displays));
            }
#endif

        /* This ignores resolution and fullscreen configurations. */
#ifndef __EMSCRIPTEN__
#ifndef RESIZEABLE_WINDOW
        char resolution[sizeof ("12345678 x 12345678")];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(resolution, sizeof (resolution),
#else
        sprintf(resolution,
#endif
                "%d x %d",
                video.window_w,
                video.window_h);

        if ((jd = conf_state(id, _("Resolution"), resolution,
            VIDEO_RESOLUTION)))
        {
            /*
             * Because we always use the desktop display mode, disable
             * display mode switching in fullscreen.
             */

            if (config_get_d(CONFIG_FULLSCREEN))
            {
                gui_set_state(jd, GUI_NONE, 0);
                gui_set_color(jd, gui_gry, gui_gry);
            }
        }
#endif
<<<<<<< HEAD

#if defined(__WII__)
/*#if NB_HAVE_PB_BOTH==1
        conf_toggle_simple(id, _("Widescreen"), VIDEO_WIDESCREEN,
                               config_get_d(CONFIG_WIDESCREEN), 1, 0);
#else
        conf_toggle(id, _("Widescreen"), VIDEO_WIDESCREEN,
                        config_get_d(CONFIG_WIDESCREEN), _("On"), 1, _("Off"), 0);
#endif*/
#elif !defined(__EMSCRIPTEN__)
#if NB_HAVE_PB_BOTH==1
        fullscreen_id = conf_toggle_simple(id, _("Fullscreen"), VIDEO_FULLSCREEN,
                                               config_get_d(CONFIG_FULLSCREEN), 1, 0);
#else
        fullscreen_id = conf_toggle(id, _("Fullscreen"), VIDEO_FULLSCREEN,
                                         config_get_d(CONFIG_FULLSCREEN), _("On"), 1, _("Off"), 0);
#endif
#endif

        gui_space(id);
#endif

        textures_id = conf_toggle(id, _("Textures"), VIDEO_TEXTURES,
                                      config_get_d(CONFIG_TEXTURES), _("High"), 1, _("Low"), 2);

        gui_space(id);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
        autoconf_id = gui_state(id, _("Auto Configure"),
                                    GUI_SML, VIDEO_AUTO_CONFIGURE, 0);
#endif
#endif

#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
        if (autoconf_id)
        {
            gui_set_color(autoconf_id, gui_gry, gui_gry);
            gui_set_state(autoconf_id, GUI_NONE, 0);
        }
#endif
#else
        gui_multi(id, _("Switchball's configurations\n"
                        "requires SWITCHBALL_GUI\n"
                        "definition preprocessors!"),
                      GUI_SML, gui_red, gui_red);
        gui_space(id);
#endif

        gui_state(id, _("Advanced"), GUI_SML, VIDEO_ADVANCED, 0);
    }

    gui_layout(id, 0, 0);
    return id;
}

static int video_enter(struct state *st, struct state *prev, int intent)
{
    if (!video_back) video_back = prev;

    conf_common_init(video_action, 1);
    return transition_slide(video_gui(), 1, intent);
}

/*---------------------------------------------------------------------------*/

enum
{
    VIDEO_ADVANCED_FULLSCREEN = GUI_LAST,
    VIDEO_ADVANCED_WIDESCREEN,
    VIDEO_ADVANCED_CAMERA_SHAKE,
    VIDEO_ADVANCED_SMOOTH_FIX,
    VIDEO_ADVANCED_FORCE_SMOOTH_FIX,
    VIDEO_ADVANCED_DISPLAY,
    VIDEO_ADVANCED_RESOLUTION,
    VIDEO_ADVANCED_HMD,
    VIDEO_ADVANCED_MOTIONBLUR,
    VIDEO_ADVANCED_REFLECTION,
    VIDEO_ADVANCED_BACKGROUND,
    VIDEO_ADVANCED_SHADOW,
    VIDEO_ADVANCED_MIPMAP,
    VIDEO_ADVANCED_ANISO,
    VIDEO_ADVANCED_VSYNC,
    VIDEO_ADVANCED_MULTISAMPLE,
    VIDEO_ADVANCED_TRANSITIONS,
    VIDEO_ADVANCED_TEXTURES
};

static struct state *video_advanced_back;

static int advanced_camshake_id    = 0;
static int advanced_transitions_id = 0;
static int advanced_mipmap_id      = 0;
static int advanced_aniso_id       = 0;
static int advanced_bg_id          = 0;
static int advanced_shadow_id      = 0;

static int advanced_smoothfix_ids[2];

static int video_advanced_action(int tok, int val)
{
    int backups = 0;
#if !defined(__EMSCRIPTEN__) && NB_STEAM_API!=1
    int f = config_get_d(CONFIG_FULLSCREEN);
    int w = config_get_d(CONFIG_WIDTH);
    int h = config_get_d(CONFIG_HEIGHT);
#endif
    int r = 1;

    /* Revert values */
    int oldHmd   = config_get_d(CONFIG_HMD);
#if ENABLE_MOTIONBLUR!=0
    int oldMBlur = config_get_d(CONFIG_MOTIONBLUR);
#endif
    int oldRefl  = config_get_d(CONFIG_REFLECTION);
    int oldVsync = config_get_d(CONFIG_VSYNC);
    int oldSamp  = config_get_d(CONFIG_MULTISAMPLE);
    int oldText  = config_get_d(CONFIG_TEXTURES);

#ifndef __EMSCRIPTEN__
    int oldF = config_get_d(CONFIG_FULLSCREEN);
#endif

    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case GUI_BACK:
            r = exit_state(video_advanced_back);
            video_advanced_back = NULL;
            return r;

        case VIDEO_ADVANCED_DISPLAY:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
            r = goto_state(&st_display);
#endif
            break;

        case VIDEO_ADVANCED_RESOLUTION:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
#ifndef RESIZEABLE_WINDOW
            r = goto_state(&st_resol);
#endif
#endif
            break;

        case VIDEO_ADVANCED_FULLSCREEN:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__) && !defined(__EMSCRIPTEN__)
            if (oldF == val) return 1;
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            backups = 1;
#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            goto_state(&st_restart_required);
#else
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 0);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            config_save();
            goto_state(&st_null);
            r = video_fullscreen(val);

            if (r) r = exit_state(&st_video_advanced);
            else
            {
                r = video_fullscreen(val);
                if (r) r = exit_state(&st_video_advanced);
            }
#endif
#endif
            break;

        /*case VIDEO_ADVANCED_WIDESCREEN:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
#if defined(__WII__)
            config_set_d(CONFIG_WIDESCREEN, val);
            w = val ? 854 : 640;
            config_set_d(CONFIG_WIDTH, w);
            video_set_window_size(w, 480);
#endif
            break;*/

        case VIDEO_ADVANCED_CAMERA_SHAKE:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            st_conf_set_toggle(advanced_camshake_id, CONFIG_CAMERA_SHAKE, val);
            config_save();
            break;

        case VIDEO_ADVANCED_HMD:
            if (oldHmd == val) return 1;
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            backups = 1;
#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            config_set_d(CONFIG_HMD, val);
            goto_state(&st_restart_required);
#else
            config_set_d(CONFIG_HMD, val);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 6);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            config_save();
            goto_state(&st_null);

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif

            if (r) r = exit_state(&st_video_advanced);
            else
            {
                config_set_d(CONFIG_HMD, oldHmd);
#if ENABLE_DUALDISPLAY==1
                r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
                r = video_mode(f, w, h);
#endif
                if (r) r = exit_state(&st_video_advanced);
            }
#endif
            break;

        case VIDEO_ADVANCED_MOTIONBLUR:
#if ENABLE_MOTIONBLUR!=0
            if (oldMBlur == val) return 1;

            perf_warning_mode  = 0;
            perf_warning_value = val;
            r = goto_state(&st_perf_warning);
#endif
            break;

        case VIDEO_ADVANCED_REFLECTION:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if (oldRefl == val) return 1;

            perf_warning_mode  = 1;
            perf_warning_value = val;
            r = goto_state(&st_perf_warning);

            /*backups = 1;
            config_set_d(CONFIG_REFLECTION, val);

#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            goto_state(&st_restart_required);
#else
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 5);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            config_save();
            goto_state(&st_null);

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif

            if (r) r = exit_state(&st_video_advanced);
            else
            {
                config_set_d(CONFIG_REFLECTION, oldRefl);
#if ENABLE_DUALDISPLAY==1
                r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
                r = video_mode(f, w, h);
#endif
                if (r) r = exit_state(&st_video_advanced);
            }
#endif*/
#endif

            break;

        case VIDEO_ADVANCED_BACKGROUND:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            st_conf_set_toggle(advanced_bg_id, CONFIG_BACKGROUND, val);
            config_save();
            break;

        case VIDEO_ADVANCED_SHADOW:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            st_conf_set_toggle(advanced_shadow_id, CONFIG_SHADOW, val);
            config_save();
            break;

#ifdef GL_GENERATE_MIPMAP_SGIS
        case VIDEO_ADVANCED_MIPMAP:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            st_conf_set_toggle(advanced_mipmap_id, CONFIG_MIPMAP, val);
            config_save();
            break;
#endif

#ifdef GL_TEXTURE_MAX_ANISOTROPY_EXT
        case VIDEO_ADVANCED_ANISO:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            config_set_d(CONFIG_ANISO, val);
            config_save();
#if NB_HAVE_PB_BOTH==1
            conf_set_toggle(advanced_aniso_id, config_get_d(CONFIG_ANISO) != 2);
#else
            conf_set_toggle(advanced_aniso_id, config_get_d(CONFIG_ANISO) == 2);
#endif
            break;
#endif

        case VIDEO_ADVANCED_VSYNC:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if (oldVsync == val) return 1;
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            backups = 1;
#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            config_set_d(CONFIG_VSYNC, val);
            goto_state(&st_restart_required);
#else
            config_set_d(CONFIG_VSYNC, val);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 3);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            config_save();
            goto_state(&st_null);

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif

            if (r) r = exit_state(&st_video_advanced);
            else
            {
                config_set_d(CONFIG_VSYNC, oldVsync);
#if ENABLE_DUALDISPLAY==1
                r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
                r = video_mode(f, w, h);
#endif
                if (r) r = exit_state(&st_video_advanced);
            }
#endif
#endif
            break;

        case VIDEO_ADVANCED_TEXTURES:
            if (oldText == val) return 1;
            audio_play(val != 2 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            backups = 1;
            config_set_d(CONFIG_TEXTURES, val);
            config_save();
#if NB_HAVE_PB_BOTH==1
            conf_set_toggle(advanced_aniso_id, config_get_d(CONFIG_TEXTURES) == 2);
#else
            conf_set_toggle(advanced_aniso_id, config_get_d(CONFIG_TEXTURES) != 2);
#endif
            break;

        case VIDEO_ADVANCED_MULTISAMPLE:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if (oldSamp == val) return 1;

            perf_warning_mode  = 2;
            perf_warning_value = val;
            r = goto_state(&st_perf_warning);

            /*backups = 1;
#if defined(__EMSCRIPTEN__) || NB_STEAM_API==1
            config_set_d(CONFIG_MULTISAMPLE, val);
            goto_state(&st_restart_required);
#else
            config_set_d(CONFIG_MULTISAMPLE, val);
            config_set_d(CONFIG_GRAPHIC_RESTORE_ID, 4);
            config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, val);
            config_save();
            goto_state(&st_null);

#if ENABLE_DUALDISPLAY==1
            r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
            r = video_mode(f, w, h);
#endif
            if (r) r = exit_state(&st_video_advanced);
            else
            {
                config_set_d(CONFIG_MULTISAMPLE, oldSamp);
#if ENABLE_DUALDISPLAY==1
                r = video_mode(f, w, h) && video_dualdisplay_mode(f, w, h);
#else
                r = video_mode(f, w, h);
#endif
                if (r) r = exit_state(&st_video_advanced);
            }
#endif*/
#endif
            break;

        case VIDEO_ADVANCED_TRANSITIONS:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            config_set_d(CONFIG_SCREEN_ANIMATIONS, val);
            config_set_d(CONFIG_TRANSITIONS,       val);
            config_save();
#if NB_HAVE_PB_BOTH==1
            conf_set_toggle(advanced_transitions_id, config_get_d(CONFIG_SCREEN_ANIMATIONS) == 0 || config_get_d(CONFIG_TRANSITIONS) == 0);
#else
            conf_set_toggle(advanced_transitions_id, config_get_d(CONFIG_SCREEN_ANIMATIONS) != 0 && config_get_d(CONFIG_TRANSITIONS) != 0);
#endif
            break;

        case VIDEO_ADVANCED_SMOOTH_FIX:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            r = config_get_d(CONFIG_SMOOTH_FIX) != val;
            st_conf_set_toggle(advanced_smoothfix_ids[0], CONFIG_SMOOTH_FIX, val);
            config_save();
            r = r ? goto_state(&st_video_advanced) : 1;
            break;

        case VIDEO_ADVANCED_FORCE_SMOOTH_FIX:
            audio_play(val != 0 ? "snd/2.2/game_button_down.ogg" : "snd/2.2/game_button_up.ogg", 1.0f);
            st_conf_set_toggle(advanced_smoothfix_ids[1], CONFIG_FORCE_SMOOTH_FIX, val);
            config_save();
            break;
    }

    if (r && backups)
    {
        config_set_d(CONFIG_GRAPHIC_RESTORE_ID, -1);
        config_set_d(CONFIG_GRAPHIC_RESTORE_VAL1, -1);
        config_save();
    }

    return r;
}

static int video_advanced_gui(void)
{
    static const struct conf_option multisample_opts_sixteen[] = {
        { N_("Off"), 0 },
        { "2x",  2 },
        { "4x",  4 },
        { "8x",  8 },
        { "16x", 16 },
    };

    static const struct conf_option multisample_opts_eight[] = {
        { N_("Off"), 0 },
        { "2x",  2 },
        { "4x",  4 },
        { "8x",  8 },
    };

    static const struct conf_option multisample_opts_four[] = {
        { N_("Off"), 0 },
        { "2x",  2 },
        { "4x",  4 },
    };

    static const struct conf_option multisample_opts_two[] = {
        { N_("Off"), 0 },
        { "2x",  2 },
    };

#ifdef SWITCHBALL_GUI
    int id;
#else
    int id, jd;
#endif

    advanced_camshake_id    = 0;
    advanced_transitions_id = 0;
    advanced_mipmap_id      = 0;
    advanced_aniso_id       = 0;
    advanced_bg_id          = 0;
    advanced_shadow_id      = 0;

    if ((id = gui_vstack(0)))
    {
#ifdef SWITCHBALL_GUI
        /*
         * Build the common GUI
         *
         * In order: Resolution, render quality, texture quality, widescreen
         * point lights, bloom, motion blur, projections, distortions,
         * anti aliasing
         */

        conf_header(id, _("Graphics"), GUI_BACK);

#if NB_HAVE_PB_BOTH==1
        advanced_camshake_id = conf_toggle_simple(id, _("Camera Shake"), VIDEO_ADVANCED_CAMERA_SHAKE,
                                                      config_get_d(CONFIG_CAMERA_SHAKE),
                                                      1, 0);
        advanced_smoothfix_ids[0] = conf_toggle_simple(id, _("Smooth fix"), VIDEO_ADVANCED_SMOOTH_FIX,
                                                           config_get_d(CONFIG_SMOOTH_FIX),
                                                           1, 0);

        if (config_get_d(CONFIG_SMOOTH_FIX))
            advanced_smoothfix_ids[1] = conf_toggle_simple(id, _("Force smooth fix"), VIDEO_ADVANCED_FORCE_SMOOTH_FIX,
                                                               config_get_d(CONFIG_FORCE_SMOOTH_FIX),
                                                               1, 0);

#ifdef GL_GENERATE_MIPMAP_SGIS
        advanced_mipmap_id = conf_toggle_simple(id, _("Mipmap"), VIDEO_ADVANCED_MIPMAP,
                                                    config_get_d(CONFIG_MIPMAP), 1, 0);
#endif
#if defined(GL_TEXTURE_MAX_ANISOTROPY_EXT) && \
    GL_TEXTURE_MAX_ANISOTROPY_EXT != 0 && GL_TEXTURE_MAX_ANISOTROPY_EXT != -1
        advanced_aniso_id = conf_toggle_simple(id, _("Anisotropic"), VIDEO_ADVANCED_ANISO,
                                                   config_get_d(CONFIG_ANISO), 8, 0);
=======
#if ENABLE_HMD
        conf_toggle(id, _("HMD"),          VIDEO_HMD,
                    config_get_d(CONFIG_HMD),        _("On"), 1, _("Off"), 0);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
#endif
#if !defined(__EMSCRIPTEN__) || ENABLE_HMD
        gui_space(id);
#endif

#if ENABLE_MOTIONBLUR!=0
        if (video_perf() < 90)
            conf_toggle_simple(id, _("Motion Blur"),  VIDEO_ADVANCED_MOTIONBLUR,
                                   config_get_d(CONFIG_MOTIONBLUR), 1, 0);
#endif
        conf_toggle_simple(id, _("Reflection"),   VIDEO_ADVANCED_REFLECTION,
                               config_get_d(CONFIG_REFLECTION), 1, 0);
        advanced_bg_id = conf_toggle_simple(id, _("Background"),   VIDEO_ADVANCED_BACKGROUND,
                                                config_get_d(CONFIG_BACKGROUND), 1, 0);
        advanced_shadow_id = conf_toggle_simple(id, _("Shadow"),       VIDEO_ADVANCED_SHADOW,
                                                    config_get_d(CONFIG_SHADOW),     1, 0);
#else
        advanced_camshake_id = conf_toggle(id, _("Camera Shake"), VIDEO_ADVANCED_CAMERA_SHAKE,
                                               config_get_d(CONFIG_CAMERA_SHAKE),
                                               _("On"), 1, _("Off"), 0);
        advanced_smoothfix_ids[0] = conf_toggle(id, _("Smooth fix"), VIDEO_ADVANCED_SMOOTH_FIX,
                                                    config_get_d(CONFIG_SMOOTH_FIX),
                                                    _("On"), 1, _("Off"), 0);

        if (config_get_d(CONFIG_SMOOTH_FIX))
            advanced_smoothfix_ids[1] = conf_toggle(id, _("Force smooth fix"), VIDEO_ADVANCED_FORCE_SMOOTH_FIX,
                                                        config_get_d(CONFIG_FORCE_SMOOTH_FIX),
                                                        _("On"), 1, _("Off"), 0);

#ifdef GL_GENERATE_MIPMAP_SGIS
        advanced_mipmap_id = conf_toggle(id, _("Mipmap"), VIDEO_ADVANCED_MIPMAP,
                                             config_get_d(CONFIG_MIPMAP), _("On"), 1, _("Off"), 0);
#endif
#if defined(GL_TEXTURE_MAX_ANISOTROPY_EXT) && \
    GL_TEXTURE_MAX_ANISOTROPY_EXT != 0 && GL_TEXTURE_MAX_ANISOTROPY_EXT != -1
        advanced_aniso_id = conf_toggle(id, _("Anisotropic"), VIDEO_ADVANCED_ANISO,
                                            config_get_d(CONFIG_ANISO),  _("On"), 2, _("Off"), 0);
#endif

        gui_space(id);

#if ENABLE_MOTIONBLUR!=0
        if (video_perf() < 90)
            conf_toggle(id, _("Motion Blur"),  VIDEO_ADVANCED_MOTIONBLUR,
                            config_get_d(CONFIG_MOTIONBLUR), _("On"), 1, _("Off"), 0);
#endif
        conf_toggle(id, _("Reflection"),   VIDEO_ADVANCED_REFLECTION,
                        config_get_d(CONFIG_REFLECTION), _("On"), 1, _("Off"), 0);
        advanced_bg_id = conf_toggle(id, _("Background"),   VIDEO_ADVANCED_BACKGROUND,
                                         config_get_d(CONFIG_BACKGROUND), _("On"), 1, _("Off"), 0);
        advanced_shadow_id = conf_toggle(id, _("Shadow"),       VIDEO_ADVANCED_SHADOW,
                                             config_get_d(CONFIG_SHADOW),     _("On"), 1, _("Off"), 0);
#endif

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        gui_space(id);

        conf_select(id, _("Antialiasing"), VIDEO_ADVANCED_MULTISAMPLE,
                        config_get_d(CONFIG_MULTISAMPLE),
                        multisample_opts_sixteen,
                        ARRAYSIZE(multisample_opts_sixteen));
#if NB_HAVE_PB_BOTH==1
        conf_toggle_simple(id, _("V-Sync"), VIDEO_ADVANCED_VSYNC,
                               config_get_d(CONFIG_VSYNC), 1, 0);
#else
        conf_toggle(id, _("V-Sync"), VIDEO_ADVANCED_VSYNC,
                        config_get_d(CONFIG_VSYNC), _("On"), 1, _("Off"), 0);
#endif
#endif
#else
        char resolution[sizeof ("12345678 x 12345678")];
        const char *display;
        int dpy = config_get_d(CONFIG_DISPLAY);
        int out_num_displays = 0;

        conf_header(id, _("Graphics"), GUI_BACK);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(resolution, sizeof (resolution),
#else
        sprintf(resolution,
#endif
                "%d x %d",
                video.window_w,
                video.window_h);

        if (!(display = video_get_display_name(dpy, &out_num_displays)))
            display = _("Unknown Display");

        /* This ignores display configurations and resolutions. */

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#ifndef __EMSCRIPTEN__
        if (SDL_GetNumVideoDisplays() > 1)
            if ((jd = conf_state(id, _("Display"), "Super Longest Name",
                                     VIDEO_ADVANCED_DISPLAY)))
            {
                gui_set_trunc(jd, TRUNC_TAIL);
                gui_set_label(jd, display);
            }

        conf_toggle(id, _("Fullscreen"), VIDEO_ADVANCED_FULLSCREEN,
                        config_get_d(CONFIG_FULLSCREEN), _("On"), 1, _("Off"), 0);
        /*conf_toggle(id, _("Widescreen"), VIDEO_ADVANCED_WIDESCREEN,
                        config_get_d(CONFIG_WIDESCREEN), _("On"), 1, _("Off"), 0);*/

#ifndef RESIZEABLE_WINDOW
        if ((jd = conf_state(id, _("Resolution"), resolution,
            VIDEO_ADVANCED_RESOLUTION)))
        {
            /*
             * Because we always use the desktop display mode, disable
             * display mode switching in fullscreen.
             */

            if (config_get_d(CONFIG_FULLSCREEN))
            {
                gui_set_state(jd, GUI_NONE, 0);
                gui_set_color(jd, gui_gry, gui_gry);
            }
        }
#endif
#endif

#if ENABLE_HMD && !defined(__EMSCRIPTEN__)
        conf_toggle(id, _("HMD"), VIDEO_ADVANCED_HMD,
                        config_get_d(CONFIG_HMD), _("On"), 1, _("Off"), 0);
#endif
#endif

        advanced_smoothfix_ids[0] = conf_toggle(id, _("Smooth fix"), VIDEO_ADVANCED_SMOOTH_FIX,
                                                    config_get_d(CONFIG_SMOOTH_FIX), _("On"), 1, _("Off"), 0);

        gui_space(id);

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
        conf_toggle(id, _("V-Sync"), VIDEO_ADVANCED_VSYNC,
                        config_get_d(CONFIG_VSYNC), _("On"), 1, _("Off"), 0);

        conf_select(id, _("Antialiasing"), VIDEO_ADVANCED_MULTISAMPLE,
                        config_get_d(CONFIG_MULTISAMPLE),
                        multisample_opts_sixteen,
                        ARRAYSIZE(multisample_opts_sixteen));
#endif

        gui_space(id);

        conf_toggle(id, _("Reflection"), VIDEO_ADVANCED_REFLECTION,
                        config_get_d(CONFIG_REFLECTION), _("On"), 1, _("Off"), 0);
        conf_toggle(id, _("Background"), VIDEO_ADVANCED_BACKGROUND,
                        config_get_d(CONFIG_BACKGROUND), _("On"), 1, _("Off"), 0);
        advanced_shadow_id = conf_toggle(id, _("Shadow"), VIDEO_ADVANCED_SHADOW,
                                             config_get_d(CONFIG_SHADOW), _("On"), 1, _("Off"), 0);

#ifdef GL_GENERATE_MIPMAP_SGIS
        advanced_mipmap_id = conf_toggle(id, _("Mipmap"), VIDEO_ADVANCED_MIPMAP,
                                             config_get_d(CONFIG_MIPMAP), _("On"), 1, _("Off"), 0);
#endif
#if defined(GL_TEXTURE_MAX_ANISOTROPY_EXT) && \
    GL_TEXTURE_MAX_ANISOTROPY_EXT != 0 && GL_TEXTURE_MAX_ANISOTROPY_EXT != -1
        advanced_aniso_id = conf_toggle(id, _("Anisotropic"), VIDEO_ADVANCED_ANISO,
                                            config_get_d(CONFIG_ANISO), _("On"), 2, _("Off"), 0);
#endif

        conf_toggle(id, _("Textures"), VIDEO_ADVANCED_TEXTURES,
                        config_get_d(CONFIG_TEXTURES), _("High"), 1, _("Low"), 2);

        gui_space(id);

        advanced_transitions_id = conf_toggle(id, _("Screen Animations / UI Transitions"), VIDEO_ADVANCED_TRANSITIONS,
                                                  config_get_d(CONFIG_SCREEN_ANIMATIONS) != 0 && config_get_d(CONFIG_TRANSITIONS) != 0, _("On"), 1, _("Off"), 0);
#endif
        gui_layout(id, 0, 0);
    }

    return id;
}

static int video_advanced_enter(struct state *st, struct state *prev, int intent)
{
    if (prev == &st_perf_warning) config_save();

    if (!video_advanced_back) video_advanced_back = prev;

    conf_common_init(video_advanced_action, 1);
    return transition_slide(video_advanced_gui(), 1, intent);
}

/*---------------------------------------------------------------------------*/

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
enum
{
    DISPLAY_SELECT = GUI_LAST
};

static struct state *display_back;

static int display_action(int tok, int val)
{
    int r = 1;

    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case GUI_BACK:
            r = exit_state(display_back);
            display_back = NULL;
            break;

        case DISPLAY_SELECT:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if (val != config_get_d(CONFIG_DISPLAY))
            {
                config_set_d(CONFIG_DISPLAY, val);
                video_set_display(val);
                r = goto_state(&st_display);
            }

            config_save();
#endif

            break;
    }

    return r;
}

static int display_gui(void)
{
    int id, jd, i;

    if ((id = gui_vstack(0)))
    {
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
        int num_displays = 0;
        SDL_DisplayID *display_id = SDL_GetDisplays(&num_displays);
        if (display_id) SDL_free(display_id);
#else
        int num_displays = SDL_GetNumVideoDisplays();
#endif

        conf_header(id, _("Display"), GUI_BACK);

#if _WIN32
        if (num_displays > 1)
        {
            gui_multi(id,
                      _("Go to settings or press WIN+P\n"
                        "to change the multiple Displays."),
                      GUI_SML, gui_wht, gui_cya);

            gui_space(id);
        }
#endif

        if (video_get_hatsune_miku() && glext_get_hatsune_miku())
        {
            gui_multi(id,
                      _("This configuration was locked by the\n"
                        "Hatsune Miku PC set."),
                      GUI_SML, gui_red, gui_red);
        }

        for (i = 0; i < num_displays; i++)
        {
            char name[MAXSTR];
            SDL_DisplayMode dpyMode;
#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
            const SDL_DisplayMode *_tmp_dpyMode = SDL_GetCurrentDisplayMode(config_get_d(CONFIG_DISPLAY));
            assert(_tmp_dpyMode); if (_tmp_dpyMode) dpyMode = *_tmp_dpyMode;
#else
            SDL_GetCurrentDisplayMode(config_get_d(CONFIG_DISPLAY), &dpyMode);
#endif

            int out_num_displays = 0;
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            sprintf_s(name, sizeof (name),
#else
            sprintf(name,
#endif
                    "%d: %s\n"
                    "%d x %d - %d Hz",
                    i + 1,
                    video_get_display_name(i, &out_num_displays),
                    dpyMode.w, dpyMode.h, dpyMode.refresh_rate);

            jd = gui_multi(id,
                           "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n"
                           "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
                           GUI_SML, gui_wht, gui_wht);
            gui_set_state (jd, DISPLAY_SELECT, i);
            gui_set_hilite(jd, (i == config_get_d(CONFIG_DISPLAY)));
            gui_set_trunc (jd, TRUNC_TAIL);
            gui_set_multi (jd, name);
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int display_enter(struct state *st, struct state *prev, int intent)
{
    if (!display_back) display_back = prev;

    conf_common_init(display_action, 1);
    return transition_slide(display_gui(), 1, intent);
}
#endif

/*---------------------------------------------------------------------------*/

#ifndef RESIZEABLE_WINDOW
struct mode
{
    int w;
    int h;
};

#if _WIN32
static const struct mode win32_modes[] = {
    { 3840, 2160 },
    { 2560, 1600 },
    { 2560, 1440 },
    { 2048, 1152 },
    { 1920, 1440 },
    { 1920, 1200 },
    { 1920, 1080 },
    { 1856, 1392 },
    { 1792, 1344 },
    { 1768, 992 },
    { 1680, 1200 },
    { 1680, 1050 },
    { 1600, 1200 },
    { 1600, 1024 },
    { 1600, 900 },
    { 1440, 1080 },
    { 1440, 1050 },
    { 1440, 900 },
    { 1366, 768 },
    { 1360, 768 },
    { 1280, 1024 },
    { 1280, 960 },
    { 1280, 800 },
    { 1280, 768 },
    { 1280, 720 },
    { 1280, 600 },
    { 1176, 664 },
    { 1152, 864 },
    { 1024, 768 },
    { 1024, 600 },
    { 800, 600 },
};
#else
static const struct mode modes[] = {
    { 3840, 2160 },
    { 2560, 1600 },
    { 2560, 1440 },
    { 2048, 1152 },
    { 1920, 1440 },
    { 1920, 1200 },
    { 1920, 1080 },
    { 1856, 1392 },
    { 1792, 1344 },
    { 1768, 992 },
    { 1680, 1200 },
    { 1680, 1050 },
    { 1600, 1200 },
    { 1600, 1024 },
    { 1600, 900 },
    { 1440, 1080 },
    { 1440, 1050 },
    { 1440, 900 },
    { 1366, 768 },
    { 1360, 768 },
    { 1280, 1024 },
    { 1280, 960 },
    { 1280, 800 },
    { 1280, 768 },
    { 1280, 720 },
    { 1280, 600 },
    { 1176, 664 },
    { 1152, 864 },
    { 1024, 768 },
    { 1024, 600 },
    { 848, 480 },
    { 800, 600 },
    { 640, 480 },
    { 480, 320 },
    { 320, 240 }
};
#endif

static struct mode customresol_modes[1024];

enum
{
    RESOL_MODE = GUI_LAST
};

static struct state *resol_back;

static int resol_action(int tok, int val)
{
    int r = 1;

    GENERIC_GAMEMENU_ACTION;

    int oldW = config_get_d(CONFIG_WIDTH);
    int oldH = config_get_d(CONFIG_HEIGHT);

    switch (tok)
    {
        case GUI_BACK:
            r = exit_state(resol_back);
            resol_back = NULL;
            break;

        case RESOL_MODE:
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
            if (customresol_modes[val].w == oldW &&
                customresol_modes[val].h == oldH) {
                log_printf("Resolutions remains the same size!\n");
                return 1;
            }

            video_set_window_size(customresol_modes[val].w,
                                  customresol_modes[val].h);
            r = 1;

            config_save();
#endif
            break;
    }

    return r;
}

static int resol_gui(void)
{
    int id, jd, kd;

    if ((id = gui_vstack(0)))
    {
        const int W = config_get_d(CONFIG_WIDTH);
        const int H = config_get_d(CONFIG_HEIGHT);

        int i = 0;
        int n = 0;

        SDL_DisplayMode custom_dm0;
        int curr_w = 0, curr_h = 0;
        memset(customresol_modes, 0, 1024);
        while (SDL_GetDisplayMode(video_display(), i, &custom_dm0) == 0)
        {
            if ((curr_w != custom_dm0.w || curr_h != custom_dm0.h)
#if _WIN32
                && custom_dm0.w >= 600 && custom_dm0.h >= 600
#endif
                )
            {
                curr_w = custom_dm0.w;
                curr_h = custom_dm0.h;
                customresol_modes[n].w = curr_w;
                customresol_modes[n].h = curr_h;
                n++;
            }

            i++;
        }

        char buff[sizeof ("1234567890 x 1234567890")] = "";

        conf_header(id, _("Resolution"), GUI_BACK);

        for (i = 0; i < n; i += 4)
            if ((jd = gui_harray(id)))
                for (int j = 3; j >= 0; j--)
                {
                    int m = i + j;

                    if (m < n)
                    {
                        SDL_DisplayMode dm;

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                        sprintf_s(buff, sizeof (buff),
#else
                        sprintf(buff,
#endif
                                "%d x %d",
                                customresol_modes[m].w, customresol_modes[m].h);

                        kd = gui_state(jd, buff, GUI_SML, RESOL_MODE, m);
                        gui_set_hilite(kd, (customresol_modes[m].w == W &&
                                            customresol_modes[m].h == H));

                        if (SDL_GetDesktopDisplayMode(video_display(), &dm) == 0)
                        {
                            if (dm.w < customresol_modes[m].w ||
                                dm.h < customresol_modes[m].h)
                            {
                                gui_set_color(kd, gui_gry, gui_gry);
                                gui_set_state(kd, GUI_NONE, m);
                            }
                        }
                    }
                    else gui_space(jd);
                }

        if (n == 0) gui_label(id, _("Not available"), GUI_SML, 0, 0);

        gui_layout(id, 0, 0);
    }

    return id;
}

static int resol_enter(struct state *st, struct state *prev, int intent)
{
    if (!resol_back) resol_back = prev;

    conf_common_init(resol_action, 1);
    return transition_slide(resol_gui(), 1, intent);
}

#endif

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1
#define LANG_STEP 7
#else
#define LANG_STEP 10
#endif

static Array langs;
static int   first;

enum
{
    LANG_DEFAULT = GUI_LAST,
    LANG_SELECT,
};

static struct state *lang_back;

static int lang_action(int tok, int val)
{
    int r = 1;

#if ENABLE_NLS==1 || _MSC_VER
    struct lang_desc *desc;
#endif

    int total = array_len(langs);

    GAMEPAD_GAMEMENU_ACTION_SCROLL(GUI_PREV, GUI_NEXT, LANG_STEP);

    switch (tok)
    {
        case GUI_BACK:
            exit_state(lang_back);
            lang_back = NULL;
            break;

        case GUI_PREV:
            first = MAX(first - LANG_STEP, 0);
            return exit_state(&st_lang);
            break;

        case GUI_NEXT:
            first = MIN(first + LANG_STEP, total - 1);
            return goto_state(&st_lang);
            break;

#if ENABLE_NLS==1 || _MSC_VER
        case LANG_DEFAULT:
            /* HACK: Reload resources to load the localized font. */
            goto_state(&st_null);
            config_set_s(CONFIG_LANGUAGE, "");
            lang_init();
            audio_play(_("snd/lang/preview.ogg"), 1.0f);
            r = exit_state(&st_lang);
            config_save();
            break;

        case LANG_SELECT:
            desc = LANG_GET(langs, val);
            goto_state(&st_null);
            config_set_s(CONFIG_LANGUAGE, desc->code);
            lang_init();
            audio_play(_("snd/lang/preview.ogg"), 1.0f);
            r = exit_state(&st_lang);
            config_save();
            break;
#endif
    }

    return r;
}

static int lang_gui(void)
{
    const int step = (first == 0 ? LANG_STEP - 1 : LANG_STEP);

    int id, jd;
    int i;

    if ((id = gui_vstack(0)))
    {
        if ((jd = gui_hstack(id)))
        {
            gui_label(jd, _("Language"), GUI_SML, 0, 0);
            gui_space(jd);
            gui_filler(jd);
            gui_navig(jd, array_len(langs), first, LANG_STEP);
        }

        if ((jd = gui_vstack(id)))
        {
            gui_space(jd);

            if (step < LANG_STEP)
            {
                int default_id;
                default_id = gui_state(jd, _("Default"), GUI_SML, LANG_DEFAULT, 0);
                gui_set_hilite(default_id, !*config_get_s(CONFIG_LANGUAGE));
            }

            for (i = (step < LANG_STEP ? first : first - 1);
                 i < (step < LANG_STEP ? first : first - 1) + step;
                 i++)
            {
                if (i < array_len(langs))
                {
                    struct lang_desc *desc = LANG_GET(langs, i);

#if NB_HAVE_PB_BOTH==1
                    int lang_root_id, lang_top_id, lang_bot_id;

                    if ((lang_root_id = gui_vstack(jd)))
                    {
                        lang_top_id = gui_label(lang_root_id, "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", GUI_SML, GUI_COLOR_WHT);
                        lang_bot_id = gui_label(lang_root_id, "XXXXXXXXXXXXXXXXXXXXXXXXXXXX", GUI_TNY, GUI_COLOR_WHT);
                        gui_set_label(lang_top_id, " ");
                        gui_set_label(lang_bot_id, " ");
                        gui_set_trunc(lang_top_id, TRUNC_TAIL);
                        gui_set_trunc(lang_bot_id, TRUNC_TAIL);

                        gui_set_rect(lang_root_id, GUI_ALL);

                        /* Set font and rebuild texture. */

                        gui_set_font(lang_top_id, desc->font);
                        gui_set_label(lang_top_id, lang_name(desc));
                        gui_set_label(lang_bot_id, desc->name1);

                        gui_set_hilite(lang_root_id, (strcmp(config_get_s(CONFIG_LANGUAGE),
                                                      desc->code) == 0));
                        gui_set_state(lang_root_id, LANG_SELECT, i);
                    }
#else
                    int lang_id;

                    lang_id = gui_state(jd, "XXXXXXXXXXXXXXXXXXXXXXXXXXXX",
                                            GUI_SML, LANG_SELECT, i);
                    gui_set_label(lang_id, " ");
                    gui_set_trunc(lang_id, TRUNC_TAIL);

                    gui_set_hilite(lang_id, (strcmp(config_get_s(CONFIG_LANGUAGE),
                                             desc->code) == 0));

                    /* Set detailed locale information. */

                    char lang_infotext[MAXSTR];
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(lang_infotext, sizeof (lang_infotext),
#else
                    sprintf(lang_infotext,
#endif
                            "%s / %s", desc->name1, lang_name(desc));

                    /* Set font and rebuild texture. */

                    gui_set_font(lang_id, desc->font);
                    gui_set_label(lang_id, lang_infotext);
#endif
                }
                else
                {
#if NB_HAVE_PB_BOTH==1
                    int lang_root_id;

                    if ((lang_root_id = gui_vstack(jd)))
                    {
                        gui_label(lang_root_id, " ", GUI_SML, 0, 0);
                        gui_label(lang_root_id, " ", GUI_TNY, 0, 0);
                        gui_set_rect(lang_root_id, GUI_ALL);
                    }
#else
                    gui_label(jd, " ", GUI_SML, 0, 0);
#endif
                }
            }
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int lang_enter(struct state *st, struct state *prev, int intent)
{
#if ENABLE_NLS==1 || _MSC_VER
    if (!langs)
    {
        langs = lang_dir_scan();
        first = 0;
    }
#endif

    if (!lang_back) lang_back = prev;

    conf_common_init(lang_action, 1);

    if (prev == &st_lang)
        return transition_page(lang_gui(), 1, intent);

    return transition_slide(lang_gui(), 1, intent);
}

static int lang_leave(struct state *st, struct state *next, int id, int intent)
{
#if ENABLE_NLS==1 || _MSC_VER
    if (!(next == &st_lang || next == &st_null))
    {
        lang_dir_free(langs);
        langs = NULL;
    }
#endif

    if (next == &st_lang)
        return transition_page(id, 0, intent);

    return conf_common_leave(st, next, id, intent);
}

static int lang_buttn(int b, int d)
{
    if (d)
    {
        int active = gui_active();

        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_A, b))
            return common_action(gui_token(active), gui_value(active));
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return common_action(GUI_BACK, 0);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_L1, b) && first > 0)
            return common_action(GUI_PREV, 0);
        if (config_tst_d(CONFIG_JOYSTICK_BUTTON_R1, b) &&
            first + 10 < array_len(langs))
            return common_action(GUI_NEXT, 0);
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static struct state *restart_required_back;

static int restart_required_action(int tok, int val)
{
    if (tok == GUI_BACK)
        return exit_state(restart_required_back);

    return 1;
}

static int restart_required_gui(void)
{
    int id;

    if ((id = gui_vstack(0)))
    {
#ifdef __EMSCRIPTEN__
        gui_label(id, _("Reload required!"), GUI_MED, gui_red, gui_red);
#else
        gui_label(id, _("Restart required!"), GUI_MED, gui_red, gui_red);
#endif

        gui_space(id);

#ifdef __EMSCRIPTEN__
        gui_multi(id, _("Please reload your page,\n"
                        "to change this affects!"),
                      GUI_SML, gui_wht, gui_wht);
#else
        gui_multi(id, _("Please restart your game,\n"
                        "to change this affects!"),
                      GUI_SML, gui_wht, gui_wht);
#endif
        gui_space(id);
        gui_state(id, _("OK"), GUI_SML, GUI_BACK, 0);
    }

    gui_layout(id, 0, 0);

    return id;
}

static int restart_required_enter(struct state *st, struct state *prev, int intent)
{
    if (!restart_required_back) restart_required_back = prev;

    conf_common_init(restart_required_action, 1);
    return restart_required_gui();
}

/*---------------------------------------------------------------------------*/

enum
{
    KEYBOARD_ASSIGN = GUI_LAST,
    KEYBOARD_CONFIRM
};

enum
{
    KEYBOARD_MODAL_NONE = 0,
    KEYBOARD_MODAL_ASSIGN,
    KEYBOARD_MODAL_RESERVED,
    KEYBOARD_MODAL_UNSUPPORTED,
    KEYBOARD_MODAL_CONFIRM,
    KEYBOARD_MODAL_MAX
};

static struct state *keyboard_back;

static int   keyboard_modal_id[KEYBOARD_MODAL_MAX];
static int   keyboard_modal;
static int   keyboard_option_index;
static int   keyboard_pending_key;
static float keyboard_feedback_time;

static float keyboard_modal_alpha = 0.0f;

static const struct
{
    int        *opt;
    const char *name;
}
keyboard_options[] = {
    { &CONFIG_KEY_FORWARD,       N_("Forward")       },
    { &CONFIG_KEY_BACKWARD,      N_("Backward")      },
    { &CONFIG_KEY_LEFT,          N_("Left")          },
    { &CONFIG_KEY_RIGHT,         N_("Right")         },

    { &CONFIG_KEY_CAMERA_L,      N_("Camera Left")   },
    { &CONFIG_KEY_CAMERA_R,      N_("Camera Right")  },
    { &CONFIG_KEY_CAMERA_TOGGLE, N_("Camera Toggle") },
    { &CONFIG_KEY_CAMERA_1,         "KEYBD_KEY_CAM_1"},
    { &CONFIG_KEY_CAMERA_2,         "KEYBD_KEY_CAM_2"},
    { &CONFIG_KEY_CAMERA_3,         "KEYBD_KEY_CAM_3"},
    { &CONFIG_KEY_ROTATE_FAST,   N_("Fast Rotate")   },

    { &CONFIG_KEY_RESTART,       N_("Restart")       },
    { &CONFIG_KEY_SCORE_NEXT,    N_("Next Scores")   },
};

static int keyboard_option_ids[ARRAYSIZE(keyboard_options)];

static int keyboard_is_capturing(void)
{
    return keyboard_modal != KEYBOARD_MODAL_NONE &&
        keyboard_modal != KEYBOARD_MODAL_CONFIRM;
}

static int keyboard_is_reserved(int c)
{
    if (KEY_IS_PAUSE(c) || c == SDLK_RETURN || c == SDLK_KP_ENTER)
        return 1;

    switch ((enum key) c)
    {
    case KEY_EXIT:
    case KEY_LOOKAROUND:
    case KEY_WIREFRAME:
    case KEY_RESOURCES:
    case KEY_LEVELSHOTS:
    case KEY_FPS:
    case KEY_POSE:
    case KEY_FULLSCREEN:
    case KEY_SCREENSHOT:
        return 1;
    }

    return 0;
}

static const char* keyboard_key_name(int value)
{
    const char* name = value ? SDL_GetKeyName((SDL_Keycode)value) : NULL;

    return (name && name[0]) ? name : NULL;
}

static void keyboard_set_label(int id, int value)
{
    const char* name = keyboard_key_name(value);

    gui_set_label(id, name ? name : _("None"));
}

static void keyboard_set_option(int index, int value)
{
    if (index >= 0 && index < ARRAYSIZE(keyboard_options))
    {
        config_set_d(*keyboard_options[index].opt, value);
        keyboard_set_label(keyboard_option_ids[index], value);

        /* Focus the next button. */

        if (index < ARRAYSIZE(keyboard_options) - 1)
            gui_focus(keyboard_option_ids[index + 1]);
        else
            gui_focus(keyboard_option_ids[index]);
    }
}

static int keyboard_has_conflicts(int index, int key)
{
    int i;

    for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
    {
        if (i != index && config_get_d(*keyboard_options[i].opt) == key)
            return 1;
    }

    return 0;
}

static void keyboard_unbind_conflicts(int index, int key)
{
    int i;

    for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
    {
        if (i != index && config_get_d(*keyboard_options[i].opt) == key)
        {
            config_set_d(*keyboard_options[i].opt, 0);
            keyboard_set_label(keyboard_option_ids[i], 0);
        }
    }
}

<<<<<<< HEAD
static void keyboard_set_modal(int modal)
=======
static void joystick_set_modal(int modal)
{
    joystick_modal = modal;
    st_keybd_raw(modal != 0);
}

static int joystick_action(int tok, int val)
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
{
    if (modal != KEYBOARD_MODAL_CONFIRM &&
        keyboard_modal_id[KEYBOARD_MODAL_CONFIRM])
    {
        gui_delete(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM]);
        keyboard_modal_id[KEYBOARD_MODAL_CONFIRM] = 0;
        keyboard_pending_key = 0;
    }

    keyboard_modal = modal;
    keyboard_feedback_time = (modal == KEYBOARD_MODAL_RESERVED ||
                              modal == KEYBOARD_MODAL_UNSUPPORTED) ? 1.5f : 0.0f;
    st_keybd_raw(keyboard_is_capturing());
}

static int keyboard_action(int tok, int val)
{
    GENERIC_GAMEMENU_ACTION;

    switch (tok)
    {
        case GUI_BACK:
            if (keyboard_modal)
            {
<<<<<<< HEAD
                int restore = (keyboard_modal == KEYBOARD_MODAL_CONFIRM);

                keyboard_set_modal(KEYBOARD_MODAL_NONE);

                if (restore &&
                    keyboard_option_index >= 0 &&
                    keyboard_option_index < ARRAYSIZE(keyboard_options))
                    gui_focus(keyboard_option_ids[keyboard_option_index]);
=======
                joystick_set_modal(0);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
            }
            else
            {
                exit_state(keyboard_back);
                keyboard_back = NULL;
            }
            break;

<<<<<<< HEAD
        case KEYBOARD_ASSIGN:
            keyboard_set_modal(KEYBOARD_MODAL_ASSIGN);
            keyboard_option_index = val;
            break;

        case KEYBOARD_CONFIRM:
            if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
            {
                int key = keyboard_pending_key;
                int index = keyboard_option_index;

                keyboard_set_modal(KEYBOARD_MODAL_NONE);
                keyboard_unbind_conflicts(index, key);
                keyboard_set_option(index, key);
            }
=======
        case JOYSTICK_ASSIGN_BUTTON:
        case JOYSTICK_ASSIGN_AXIS:
            joystick_set_modal(tok);
            joystick_option_index = val;
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
            break;
    }

    return 1;
}

static int keybd_cam_speed(int c)
{
    switch (c)
    {
    case 0: return config_get_d(CONFIG_CAMERA_1_SPEED);
    case 1: return config_get_d(CONFIG_CAMERA_2_SPEED);
    case 2: return config_get_d(CONFIG_CAMERA_3_SPEED);
    default:    return 250;
    }
}

static int keybd_cam_torque(int c)
{
    switch (c)
    {
    case 0: return config_get_d(CONFIG_CAMERA_1_TORQUE);
    case 1: return config_get_d(CONFIG_CAMERA_2_TORQUE);
    case 2: return config_get_d(CONFIG_CAMERA_3_TORQUE);
    default:    return 1;
    }
}

static int keybd_cam_free_rotate(int c)
{
    switch (c)
    {
    case 0: return config_get_d(CONFIG_CAMERA_1_FREE_ROTATE);
    case 1: return config_get_d(CONFIG_CAMERA_2_FREE_ROTATE);
    case 2: return config_get_d(CONFIG_CAMERA_3_FREE_ROTATE);
    default:    return 1;
    }
}

static int keybd_cam_velocity_xz(int c)
{
    switch (c)
    {
    case 0: return config_get_d(CONFIG_CAMERA_1_VELOCITY_XZ);
    case 1: return config_get_d(CONFIG_CAMERA_2_VELOCITY_XZ);
    case 2: return config_get_d(CONFIG_CAMERA_3_VELOCITY_XZ);
    default:    return 1;
    }
}

static int keybd_cam_rotate_max(int c)
{
    switch (c)
    {
    case 0: return config_get_d(CONFIG_CAMERA_1_ROTATE_MAX);
    case 1: return config_get_d(CONFIG_CAMERA_2_ROTATE_MAX);
    case 2: return config_get_d(CONFIG_CAMERA_3_ROTATE_MAX);
    default:    return 150;
    }
}

static int keybd_cam_preset_get(int c)
{
    int speed    = keybd_cam_speed(c);
    int torque   = keybd_cam_torque(c);
    int free_rot = keybd_cam_free_rotate(c);
    int vxz      = keybd_cam_velocity_xz(c);
    int rot_max  = keybd_cam_rotate_max(c);

    if (speed == 250 && torque == 1 && free_rot == 0 && vxz == 0 && rot_max == 100)
        return 1;

    if (speed == 250 && torque == 0 && free_rot == 1 && vxz == 1 && rot_max == 150)
        return 2;

    if (speed == 250 && torque == 0 && free_rot == 1 && vxz == 1 && rot_max == 100)
        return 3;

    if (speed == 250 && torque == 1 && free_rot == 1 && vxz == 1 && rot_max == 150)
        return 0;

    return 4;
}

static const char *keybd_cam_to_str(int c)
{
    static char str[64];

    int spd = keybd_cam_speed(c);

    if (spd < 0)
        return _("Manual Camera");
    if (spd == 0)
        return _("Static Camera");
    if (spd >= 0 && spd <= 0.01f)
        return _("Lazy Camera");

    switch (keybd_cam_preset_get(c))
    {
    case 1: return _("1.4 Classic");
    case 2: return _("1.5 Classic");
    case 3: return _("1.6 Classic");
    case 4: return _("Chase Camera");
    }

    /* Custom configuration fallback */
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(str, sizeof (str),
#else
    sprintf(str,
#endif
            _("Camera %d"), c + 1);
    return str;
}

static int keyboard_gui(void)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        int i;

        conf_header(id, _("Keyboard"), GUI_BACK);

        for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
        {
            int btn_id;
            int value = config_get_d(*keyboard_options[i].opt);

            char tmp_opt_name[MAXSTR];

            if (str_starts_with(keyboard_options[i].name, "KEYBD_KEY_CAM_1"))
                SAFECPY(tmp_opt_name, keybd_cam_to_str(0));
            else if (str_starts_with(keyboard_options[i].name, "KEYBD_KEY_CAM_2"))
                SAFECPY(tmp_opt_name, keybd_cam_to_str(1));
            else if (str_starts_with(keyboard_options[i].name, "KEYBD_KEY_CAM_3"))
                SAFECPY(tmp_opt_name, keybd_cam_to_str(2));
            else
                SAFECPY(tmp_opt_name, _(keyboard_options[i].name));

            if ((btn_id = conf_state(id, _(tmp_opt_name),
                                     "Right Shift", 0)))
            {
                keyboard_option_ids[i] = btn_id;

                gui_set_state(btn_id, KEYBOARD_ASSIGN, i);
                gui_set_trunc(btn_id, TRUNC_TAIL);

                keyboard_set_label(btn_id, value);
            }
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int keyboard_modal_gui(const char *text, const GLubyte *c)
{
    int id;

    if ((id = gui_label(0, text, GUI_MED, c, c)))
        gui_layout(id, 0, 0);

    return id;
}

static int keyboard_confirm_gui(int key)
{
    int id, jd;
    const char *name = keyboard_key_name(key);
    char msg[MAXSTR];

    snprintf(msg, sizeof (msg),
             _("Key \"%s\" is already assigned.\n"
               "The previous binding will be cleared."),
             name ? name : _("None"));

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Reassign Key?"), GUI_MED, 0, 0);

        gui_space(id);

        gui_multi(id, msg, GUI_SML, gui_wht, gui_wht);

        gui_space(id);

        if ((jd = gui_harray(id)))
        {
            gui_start(jd, _("Cancel"),   GUI_SML, GUI_BACK, 0);
            gui_state(jd, _("Reassign"), GUI_SML, KEYBOARD_CONFIRM, 0);
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int keyboard_enter(struct state *st, struct state *prev, int intent)
{
    if (!keyboard_back)
        keyboard_back = prev;

    conf_common_init(keyboard_action, 1);

<<<<<<< HEAD
    keyboard_set_modal(KEYBOARD_MODAL_NONE);
    keyboard_option_index = -1;
=======
    joystick_set_modal(0);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

    keyboard_modal_id[KEYBOARD_MODAL_ASSIGN]      = keyboard_modal_gui(_("Press a key..."),    gui_wht);
    keyboard_modal_id[KEYBOARD_MODAL_RESERVED]    = keyboard_modal_gui(_("Key is reserved"),   gui_yel);
    keyboard_modal_id[KEYBOARD_MODAL_UNSUPPORTED] = keyboard_modal_gui(_("Key not supported"), gui_yel);

    return transition_slide(keyboard_gui(), 1, intent);
}

static int keyboard_leave(struct state *st, struct state *next, int id, int intent)
{
<<<<<<< HEAD
    int i;

    keyboard_set_modal(KEYBOARD_MODAL_NONE);

    for (i = KEYBOARD_MODAL_ASSIGN; i <= KEYBOARD_MODAL_UNSUPPORTED; ++i)
    {
        gui_delete(keyboard_modal_id[i]);
        keyboard_modal_id[i] = 0;
    }

    keyboard_modal_alpha = 0.0f;
=======
    joystick_set_modal(0);

    gui_delete(joystick_modal_button_id);
    gui_delete(joystick_modal_axis_id);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

    return conf_common_leave(st, next, id, intent);
}

static void keyboard_paint(int id, float t)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        conf_common_paint(0, t);
    else
        conf_common_paint(id, t);

    if (keyboard_modal)
        gui_paint(keyboard_modal_id[keyboard_modal]);
}

<<<<<<< HEAD
static void keyboard_timer(int id, float dt)
=======
static int joystick_keybd(int c, int d)
{
    if (joystick_modal)
    {
        if (d && c == KEY_EXIT)
            return joystick_action(GUI_BACK, 0);

        return 1;
    }

    return common_keybd(c, d);
}

static int joystick_buttn(int b, int d)
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
{
    common_timer(id, dt);
    common_timer(keyboard_modal_id[keyboard_modal], dt);
    common_timer(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], dt);

    keyboard_modal_alpha = CLAMP(0.0f, keyboard_modal_alpha, 1.0f);

    gui_alpha(id, 1 - keyboard_modal_alpha);
    gui_alpha(keyboard_modal_id[keyboard_modal], keyboard_modal_alpha);
    gui_alpha(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], keyboard_modal_alpha);

    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
    {
<<<<<<< HEAD
        keyboard_modal_alpha = keyboard_modal_alpha + (dt * 4);
        common_timer(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], dt);
    }
    else if(keyboard_modal == KEYBOARD_MODAL_ASSIGN)
    {
        keyboard_modal_alpha = keyboard_modal_alpha + (dt * 4);

        gui_timer(keyboard_modal_id[keyboard_modal], dt);
=======
        if (joystick_modal == JOYSTICK_ASSIGN_BUTTON)
        {
            joystick_set_option(joystick_option_index, b);
            joystick_set_modal(0);
            return 1;
        }
        else if (joystick_modal)
        {
            /* Allow backing out of other modal types with B. */

            if (config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
                joystick_set_modal(0);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

        if ((keyboard_feedback_time -= dt) <= 0.0f)
            keyboard_set_modal(KEYBOARD_MODAL_ASSIGN);
    }
    else keyboard_modal_alpha = keyboard_modal_alpha - (dt * 4);
}

static void keyboard_point(int id, int x, int y, int dx, int dy)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        common_point(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], x, y, dx, dy);
    else
        common_point(id, x, y, dx, dy);
}

static void keyboard_stick(int id, int a, float v, int bump)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        common_stick(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], a, v, bump);
    else if (!keyboard_modal)
        common_stick(id, a, v, bump);
}

static int keyboard_keybd(int c, int d)
{
    if (keyboard_is_capturing())
    {
        if (d)
        {
            if (c == KEY_EXIT)
                return keyboard_action(GUI_BACK, 0);

            if (keyboard_is_reserved(c))
            {
                keyboard_set_modal(KEYBOARD_MODAL_RESERVED);
                gui_pulse(keyboard_modal_id[KEYBOARD_MODAL_RESERVED], 1.2f);
                return 1;
            }

            if (!keyboard_key_name(c))
            {
                keyboard_set_modal(KEYBOARD_MODAL_UNSUPPORTED);
                gui_pulse(keyboard_modal_id[KEYBOARD_MODAL_UNSUPPORTED], 1.2f);
                return 1;
            }

            if (keyboard_has_conflicts(keyboard_option_index, c))
            {
                keyboard_pending_key = c;
                keyboard_modal_id[KEYBOARD_MODAL_CONFIRM] = keyboard_confirm_gui(c);
                keyboard_set_modal(KEYBOARD_MODAL_CONFIRM);
            }
            else
            {
                keyboard_set_modal(KEYBOARD_MODAL_NONE);
                keyboard_set_option(keyboard_option_index, c);
            }
        }

        return 1;
    }

    return common_keybd(c, d);
}

static int keyboard_buttn(int b, int d)
{
    if (keyboard_is_capturing())
    {
        if (d && config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return keyboard_action(GUI_BACK, 0);

        return 1;
    }

    return common_buttn(b, d);
}

<<<<<<< HEAD
=======
static void joystick_stick(int id, int a, float v, int bump)
{
    if (joystick_modal == JOYSTICK_ASSIGN_AXIS)
    {
        if (bump)
        {
            joystick_set_option(joystick_option_index, a);
            joystick_set_modal(0);
        }

        return;
    }
    else if (joystick_modal)
    {
        /* Ignore stick motion if another type of modal is active. */
        return;
    }

    gui_pulse(gui_stick(id, a, v, bump), 1.2f);
}

>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
/*---------------------------------------------------------------------------*/

enum
{
    KEYBOARD_ASSIGN = GUI_LAST,
    KEYBOARD_CONFIRM
};

enum
{
    KEYBOARD_MODAL_NONE = 0,
    KEYBOARD_MODAL_ASSIGN,
    KEYBOARD_MODAL_RESERVED,
    KEYBOARD_MODAL_UNSUPPORTED,
    KEYBOARD_MODAL_CONFIRM,
    KEYBOARD_MODAL_MAX
};

static struct state *keyboard_back;

static int   keyboard_modal_id[KEYBOARD_MODAL_MAX];
static int   keyboard_modal;
static int   keyboard_option_index;
static int   keyboard_pending_key;
static float keyboard_feedback_time;

static const struct
{
    int        *opt;
    const char *name;
}
keyboard_options[] = {
    { &CONFIG_KEY_FORWARD,       N_("Forward")       },
    { &CONFIG_KEY_BACKWARD,      N_("Backward")      },
    { &CONFIG_KEY_LEFT,          N_("Left")          },
    { &CONFIG_KEY_RIGHT,         N_("Right")         },

    { &CONFIG_KEY_CAMERA_L,      N_("Camera Left")   },
    { &CONFIG_KEY_CAMERA_R,      N_("Camera Right")  },
    { &CONFIG_KEY_CAMERA_TOGGLE, N_("Camera Toggle") },
    { &CONFIG_KEY_CAMERA_1,      N_("Chase Camera")  },
    { &CONFIG_KEY_CAMERA_2,      N_("Lazy Camera")   },
    { &CONFIG_KEY_CAMERA_3,      N_("Manual Camera") },
    { &CONFIG_KEY_ROTATE_FAST,   N_("Fast Rotate")   },

    { &CONFIG_KEY_RESTART,       N_("Restart")       },
    { &CONFIG_KEY_SCORE_NEXT,    N_("Next Scores")   },
};

static int keyboard_option_ids[ARRAYSIZE(keyboard_options)];

static int keyboard_is_capturing(void)
{
    return keyboard_modal != KEYBOARD_MODAL_NONE &&
           keyboard_modal != KEYBOARD_MODAL_CONFIRM;
}

static int keyboard_is_reserved(int c)
{
    if (KEY_IS_PAUSE(c) || c == SDLK_RETURN || c == SDLK_KP_ENTER)
        return 1;

    switch ((enum key) c)
    {
    case KEY_EXIT:
    case KEY_LOOKAROUND:
    case KEY_WIREFRAME:
    case KEY_RESOURCES:
    case KEY_LEVELSHOTS:
    case KEY_FPS:
    case KEY_POSE:
    case KEY_FULLSCREEN:
    case KEY_SCREENSHOT:
        return 1;
    }

    return 0;
}

static const char *keyboard_key_name(int value)
{
    const char *name = value ? SDL_GetKeyName((SDL_Keycode) value) : NULL;

    return (name && name[0]) ? name : NULL;
}

static void keyboard_set_label(int id, int value)
{
    const char *name = keyboard_key_name(value);

    gui_set_label(id, name ? name : _("None"));
}

static void keyboard_set_option(int index, int value)
{
    if (index >= 0 && index < ARRAYSIZE(keyboard_options))
    {
        config_set_d(*keyboard_options[index].opt, value);
        keyboard_set_label(keyboard_option_ids[index], value);

        /* Focus the next button. */

        if (index < ARRAYSIZE(keyboard_options) - 1)
            gui_focus(keyboard_option_ids[index + 1]);
        else
            gui_focus(keyboard_option_ids[index]);
    }
}

static int keyboard_has_conflicts(int index, int key)
{
    int i;

    for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
    {
        if (i != index && config_get_d(*keyboard_options[i].opt) == key)
            return 1;
    }

    return 0;
}

static void keyboard_unbind_conflicts(int index, int key)
{
    int i;

    for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
    {
        if (i != index && config_get_d(*keyboard_options[i].opt) == key)
        {
            config_set_d(*keyboard_options[i].opt, 0);
            keyboard_set_label(keyboard_option_ids[i], 0);
        }
    }
}

static void keyboard_set_modal(int modal)
{
    if (modal != KEYBOARD_MODAL_CONFIRM &&
        keyboard_modal_id[KEYBOARD_MODAL_CONFIRM])
    {
        gui_delete(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM]);
        keyboard_modal_id[KEYBOARD_MODAL_CONFIRM] = 0;
        keyboard_pending_key = 0;
    }

    keyboard_modal = modal;
    keyboard_feedback_time = (modal == KEYBOARD_MODAL_RESERVED ||
                              modal == KEYBOARD_MODAL_UNSUPPORTED) ? 1.5f : 0.0f;
    st_keybd_raw(keyboard_is_capturing());
}

static int keyboard_action(int tok, int val)
{
    audio_play(AUD_MENU, 1.0f);

    switch (tok)
    {
        case GUI_BACK:
            if (keyboard_modal)
            {
                int restore = (keyboard_modal == KEYBOARD_MODAL_CONFIRM);

                keyboard_set_modal(KEYBOARD_MODAL_NONE);

                if (restore &&
                    keyboard_option_index >= 0 &&
                    keyboard_option_index < ARRAYSIZE(keyboard_options))
                    gui_focus(keyboard_option_ids[keyboard_option_index]);
            }
            else
            {
                exit_state(keyboard_back);
                keyboard_back = NULL;
            }
            break;

        case KEYBOARD_ASSIGN:
            keyboard_set_modal(KEYBOARD_MODAL_ASSIGN);
            keyboard_option_index = val;
            break;

        case KEYBOARD_CONFIRM:
            if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
            {
                int key = keyboard_pending_key;
                int index = keyboard_option_index;

                keyboard_set_modal(KEYBOARD_MODAL_NONE);
                keyboard_unbind_conflicts(index, key);
                keyboard_set_option(index, key);
            }
            break;
    }

    return 1;
}

static int keyboard_gui(void)
{
    int id;

    if ((id = gui_vstack(0)))
    {
        int i;

        conf_header(id, _("Keyboard"), GUI_BACK);

        for (i = 0; i < ARRAYSIZE(keyboard_options); ++i)
        {
            int btn_id;
            int value = config_get_d(*keyboard_options[i].opt);

            if ((btn_id = conf_state(id, _(keyboard_options[i].name),
                                     "Right Shift", 0)))
            {
                keyboard_option_ids[i] = btn_id;

                gui_set_state(btn_id, KEYBOARD_ASSIGN, i);
                gui_set_trunc(btn_id, TRUNC_TAIL);

                keyboard_set_label(btn_id, value);
            }
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int keyboard_modal_gui(const char *text, const GLubyte *c)
{
    int id;

    if ((id = gui_label(0, text, GUI_MED, c, c)))
        gui_layout(id, 0, 0);

    return id;
}

static int keyboard_confirm_gui(int key)
{
    int id, jd;
    const char *name = keyboard_key_name(key);
    char msg[MAXSTR];

    snprintf(msg, sizeof (msg),
             _("Key \"%s\" is already assigned.\n"
               "The previous binding will be cleared."),
             name ? name : _("None"));

    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Reassign Key?"), GUI_MED, 0, 0);

        gui_space(id);

        gui_multi(id, msg, GUI_SML, gui_wht, gui_wht);

        gui_space(id);

        if ((jd = gui_harray(id)))
        {
            gui_start(jd, _("Cancel"),   GUI_SML, GUI_BACK, 0);
            gui_state(jd, _("Reassign"), GUI_SML, KEYBOARD_CONFIRM, 0);
        }

        gui_layout(id, 0, 0);
    }

    return id;
}

static int keyboard_enter(struct state *st, struct state *prev, int intent)
{
    if (!keyboard_back)
        keyboard_back = prev;

    conf_common_init(keyboard_action);

    keyboard_set_modal(KEYBOARD_MODAL_NONE);
    keyboard_option_index = -1;

    keyboard_modal_id[KEYBOARD_MODAL_ASSIGN]      = keyboard_modal_gui(_("Press a key..."),    gui_wht);
    keyboard_modal_id[KEYBOARD_MODAL_RESERVED]    = keyboard_modal_gui(_("Key is reserved"),   gui_yel);
    keyboard_modal_id[KEYBOARD_MODAL_UNSUPPORTED] = keyboard_modal_gui(_("Key not supported"), gui_yel);

    return transition_slide(keyboard_gui(), 1, intent);
}

static int keyboard_leave(struct state *st, struct state *next, int id, int intent)
{
    int i;

    keyboard_set_modal(KEYBOARD_MODAL_NONE);

    for (i = KEYBOARD_MODAL_ASSIGN; i <= KEYBOARD_MODAL_UNSUPPORTED; ++i)
    {
        gui_delete(keyboard_modal_id[i]);
        keyboard_modal_id[i] = 0;
    }

    return conf_common_leave(st, next, id, intent);
}

static void keyboard_paint(int id, float t)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        conf_common_paint(0, t);
    else
        conf_common_paint(id, t);

    if (keyboard_modal)
        gui_paint(keyboard_modal_id[keyboard_modal]);
}

static void keyboard_timer(int id, float dt)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        common_timer(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], dt);
    else
    {
        common_timer(id, dt);

        if (keyboard_modal > KEYBOARD_MODAL_ASSIGN)
        {
            gui_timer(keyboard_modal_id[keyboard_modal], dt);

            if ((keyboard_feedback_time -= dt) <= 0.0f)
                keyboard_set_modal(KEYBOARD_MODAL_ASSIGN);
        }
    }
}

static void keyboard_point(int id, int x, int y, int dx, int dy)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        common_point(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], x, y, dx, dy);
    else
        common_point(id, x, y, dx, dy);
}

static void keyboard_stick(int id, int a, float v, int bump)
{
    if (keyboard_modal == KEYBOARD_MODAL_CONFIRM)
        common_stick(keyboard_modal_id[KEYBOARD_MODAL_CONFIRM], a, v, bump);
    else if (!keyboard_modal)
        common_stick(id, a, v, bump);
}

static int keyboard_keybd(int c, int d)
{
    if (keyboard_is_capturing())
    {
        if (d)
        {
            if (c == KEY_EXIT)
                return keyboard_action(GUI_BACK, 0);

            if (keyboard_is_reserved(c))
            {
                keyboard_set_modal(KEYBOARD_MODAL_RESERVED);
                gui_pulse(keyboard_modal_id[KEYBOARD_MODAL_RESERVED], 1.2f);
                return 1;
            }

            if (!keyboard_key_name(c))
            {
                keyboard_set_modal(KEYBOARD_MODAL_UNSUPPORTED);
                gui_pulse(keyboard_modal_id[KEYBOARD_MODAL_UNSUPPORTED], 1.2f);
                return 1;
            }

            if (keyboard_has_conflicts(keyboard_option_index, c))
            {
                keyboard_pending_key = c;
                keyboard_modal_id[KEYBOARD_MODAL_CONFIRM] = keyboard_confirm_gui(c);
                keyboard_set_modal(KEYBOARD_MODAL_CONFIRM);
            }
            else
            {
                keyboard_set_modal(KEYBOARD_MODAL_NONE);
                keyboard_set_option(keyboard_option_index, c);
            }
        }

        return 1;
    }

    return common_keybd(c, d);
}

static int keyboard_buttn(int b, int d)
{
    if (keyboard_is_capturing())
    {
        if (d && config_tst_d(CONFIG_JOYSTICK_BUTTON_B, b))
            return keyboard_action(GUI_BACK, 0);

        return 1;
    }

    return common_buttn(b, d);
}

/*---------------------------------------------------------------------------*/

static int loading_gui(void)
{
    int id = 0;

#if NB_HAVE_PB_BOTH!=1
    if ((id = gui_vstack(0)))
    {
        gui_label(id, _("Loading..."), GUI_MED, gui_wht, gui_wht);
        gui_layout(id, 0, 0);
    }
#endif

    return id;
}

static int loading_enter(struct state *st, struct state *prev, int intent)
{
#if NB_HAVE_PB_BOTH!=1
    back_init("back/space.png");
#endif
    return loading_gui();
}

static int loading_leave(struct state *st, struct state *next, int id, int intent)
{
    gui_delete(id);
    return 0;
}

static void loading_paint(int id, float t)
{
    //conf_common_paint(id, t);
    video_set_perspective((float) config_get_d(CONFIG_VIEW_FOV), 0.1f, FAR_DIST);
    gui_paint(id);
}

/*---------------------------------------------------------------------------*/

struct state st_perf_warning = {
    perf_warning_enter,
    conf_common_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    perf_warning_buttn
};

struct state st_video = {
    video_enter,
    conf_common_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    common_buttn
};

struct state st_video_advanced = {
    video_advanced_enter,
    conf_common_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    common_buttn
};

#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
struct state st_display = {
    display_enter,
    conf_common_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    common_buttn
};
#endif

#ifndef RESIZEABLE_WINDOW
struct state st_resol = {
    resol_enter,
    conf_common_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    common_buttn
};
#endif

struct state st_lang = {
    lang_enter,
    lang_leave,
    conf_common_paint,
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
    common_keybd,
    lang_buttn
};

struct state st_keyboard = {
    keyboard_enter,
    keyboard_leave,
    keyboard_paint,
    keyboard_timer,
    keyboard_point,
    keyboard_stick,
    NULL,
    common_click,
    keyboard_keybd,
    keyboard_buttn
};

<<<<<<< HEAD
struct state st_restart_required = {
    restart_required_enter,
    conf_common_leave,
    conf_common_paint,
=======
struct state st_joystick = {
    joystick_enter,
    joystick_leave,
    joystick_paint,
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
    common_timer,
    common_point,
    common_stick,
    NULL,
    common_click,
<<<<<<< HEAD
    common_keybd,
    common_buttn
=======
    joystick_keybd,
    joystick_buttn
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
};

struct state st_loading = {
    loading_enter,
    loading_leave,
    loading_paint
};

/*---------------------------------------------------------------------------*/
