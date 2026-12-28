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

#ifndef ST_COMMON_H
#define ST_COMMON_H

#include "state.h"
#include "key.h"

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1
#define st_conf_set_toggle(_widget_id, _conf_id, _val) \
    config_set_d(_conf_id, _val);                      \
    conf_set_toggle(_widget_id, _val == 0);
#else
#define st_conf_set_toggle(_widget_id, _conf_id, _val) \
    config_set_d(_conf_id, _val);                      \
    conf_set_toggle(_widget_id, _val != 0);
#endif

struct conf_option
{
    char text[16];
    int  value;
};

void conf_slider(int id, const char *text,
                 int token, int value,
                 int *ids, int num);
int  conf_slider_v2(int id, const char *text,
                    int token, int value);
void conf_set_slider_v2(int id, int val);
int  conf_state (int id, const char *label, const char *text, int token);
int  conf_start (int id, const char *label, const char *text, int token);
int  conf_state_icon(int id, const char *label, const char *icon, const char *text, int token);
int  conf_start_icon(int id, const char *label, const char *icon, const char *text, int token);
int  conf_toggle_simple(int id, const char *label, int token, int value,
                        int value1, int value0);
int  conf_toggle(int id, const char *label, int token, int value,
                 const char *text1, int value1,
                 const char *text0, int value0);
void conf_header(int id, const char *text, int token);
void conf_select(int id, const char *text, int token, int value,
                 const struct conf_option *opts, int num);

void conf_set_toggle(int id, int value);

/*---------------------------------------------------------------------------*/

void common_init(int (*action_fn)(int, int));
int  common_leave(struct state *st, struct state *next, int id, int intent);
void common_paint(int id, float st);
void common_timer(int id, float dt);
void common_point(int id, int x, int y, int dx, int dy);
void common_stick(int id, int a, float v, int bump);
int  common_click(int b, int d);
int  common_keybd(int c, int d);
int  common_buttn(int b, int d);

/*---------------------------------------------------------------------------*/

void conf_common_init(int (*action_fn)(int, int), int allowfade);
int  conf_common_leave(struct state *st, struct state *next, int id, int intent);
void conf_common_paint(int id, float t);
void conf_common_bg_paint(void (*fn)(float));

/*---------------------------------------------------------------------------*/

int goto_video(struct state *);

/*---------------------------------------------------------------------------*/

/*
 * This is only a common declaration, this module does not implement
 * this state. Check out ball/st_conf.c and putt/st_conf.c instead.
 */
extern struct state st_null;

/*
 * These are actually implemented by this module.
 */
extern struct state st_lang;
extern struct state st_keyboard;
<<<<<<< HEAD
=======
extern struct state st_joystick;
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
extern struct state st_loading;

/*---------------------------------------------------------------------------*/

#endif
