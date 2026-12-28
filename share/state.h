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

#ifndef STATE_H
#define STATE_H

#if _WIN32
#define _CRT_NB_SCREENSTATE_DEPRECATED(_Type, _Params, _Func, _Replaces) \
    __declspec(deprecated(                                               \
        "This function or variable has been superseded by newer UI "     \
        "animations functionality. Consider using " #_Replaces           \
        " instead."                                                      \
    )) _Type _Func _Params
#else
#define _CRT_NB_SCREENSTATE_DEPRECATED(_Type, _Params, _Func, _Replaces) \
    _Type _Func _Params                                                  \
    __attribute__ ((deprecated(                                          \
        "This function or variable has been superseded by newer UI "     \
        "animations functionality. Consider using " #_Replaces           \
        " instead."                                                      \
    )))
#endif

#if NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_oldnames.h>
#elif _WIN32 && __MINGW32__
#include <SDL2/SDL_events.h>
#elif _WIN32 && _MSC_VER
#include <SDL_events.h>
#elif _WIN32
#error Security compilation error: No target include file in path for Windows specified!
#else
#include <SDL_events.h>
#endif

/*---------------------------------------------------------------------------*/

#define CHECK_GAMESPEED(a, b) \
    if (accessibility_get_d(ACCESSIBILITY_SLOWDOWN) < a \
        || accessibility_get_d(ACCESSIBILITY_SLOWDOWN) > b) \
        accessibility_set_d(ACCESSIBILITY_SLOWDOWN, CLAMP(a, accessibility_get_d(ACCESSIBILITY_SLOWDOWN), b));

extern int st_global_loop(void);

/*---------------------------------------------------------------------------*/

/*
 * Things throttles, just find the keyword regex
 * with "struct state [^*]+= {\n"
 */

struct state
{
    int  (*enter) (struct state *, struct state *prev, int intent);
    int  (*leave) (struct state *, struct state *next, int id, int intent);
    void (*paint) (int id, float t);
    void (*timer) (int id, float dt);
    void (*point) (int id, int x, int y, int dx, int dy);
    void (*stick) (int id, int a, float v, int bump);
    void (*angle) (int id, float x, float z);
    int  (*click) (int b,  int d);
    int  (*keybd) (int c,  int d);
    int  (*buttn) (int b,  int d);
    void (*wheel) (int x,  int y);
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__)
    int  (*touch) (const SDL_TouchFingerEvent *);
#else
    int  (*touch) (const void *);
#endif
    void (*fade)  (float alpha);

    int  (*dpad)  (int id, int b, int d);

    int gui_id;
};

struct state *curr_state(void);
struct state *queue_state(void);

float time_state(void);
void  init_state(struct state *);

/*
 * This screenstate transition will be replaced into the goto_state_full_intent.
 * Your functions will be replaced using five parameters.
 */
_CRT_NB_SCREENSTATE_DEPRECATED(int, (struct state *st), goto_state, goto_state_full_intent);

/*
 * This screenstate transition will be replaced into the goto_state_full_intent.
 * Your functions will be replaced using five parameters.
 */
_CRT_NB_SCREENSTATE_DEPRECATED(int, (struct state *st, int intent), goto_state_intent, goto_state_full_intent);

/*
 * This screenstate transition will be replaced into the goto_state_full_intent.
 * Your functions will be replaced using five parameters.
 */
_CRT_NB_SCREENSTATE_DEPRECATED(int, (struct state *st, int fromdirection, int todirection, int noanimation), goto_state_full, goto_state_full_intent);

int  goto_state_full_intent(struct state *st, int fromdirection, int todirection, int noanimation, int intent);

/*
 * This screenstate transition will be replaced into the goto_state_full_intent.
 * Your functions will be replaced using five parameters.
 */
_CRT_NB_SCREENSTATE_DEPRECATED(int, (struct state *st), exit_state, goto_state_full_intent);

int  st_global_animating(void);

void st_paint(float, int);
void st_timer(float);
void st_point(int, int, int, int);
void st_stick(int, float);
void st_angle(float, float);
void st_wheel(int, int);
int  st_click(int, int);
int  st_keybd(int, int);
<<<<<<< HEAD
int  st_keybd_raw(int);
=======
void st_keybd_raw(int);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
int  st_buttn(int, int);
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__)
int  st_touch(const SDL_TouchFingerEvent *);
#endif
int  st_dpad (int, int, int *);

void st_autocalibrate_stick(void);

/*---------------------------------------------------------------------------*/

#endif
