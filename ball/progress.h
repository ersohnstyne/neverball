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

#ifndef PROGRESS_H
#define PROGRESS_H

#include "util.h"

#include "level.h"
#include "campaign.h"

/*---------------------------------------------------------------------------*/

#if ENABLE_LIVESPLIT!=0

/* TODO: For LiveSplit, use this method inside this source. */

void  progress_livesplit_init (int);
void  progress_livesplit_exit (void);
void  progress_livesplit_step (float);
void  progress_livesplit_stat (int);
void  progress_livesplit_pause(int);
void  progress_livesplit_next (void);

int   progress_livesplit_started  (void);
int   progress_livesplit_paused   (void);
int   progress_livesplit_reseted  (void);
int   progress_livesplit_level    (void);
float progress_livesplit_game_time(void);

#endif

/*---------------------------------------------------------------------------*/

void progress_rush_collect_coin_value(int);

/*---------------------------------------------------------------------------*/

#define progress_reinit(_mode) \
    do { progress_exit(); progress_init(_mode); } while (0)

void progress_init_home(void);
void progress_init(int);
void progress_extend(void);
int  progress_extended(void);

int  progress_loading(void);
int  progress_play(struct level *);
void progress_buy_balls(int);
void progress_step(float dt);
void progress_stat(int status);
void progress_stop(void);
void progress_exit(void);

#if NB_HAVE_PB_BOTH==1
int  progress_raise_gems(int, int, int *, int *, int *, int *);
#endif
int  progress_same_avail(void);
int  progress_next_avail(void);

/*
 * Please disable all checkpoints,
 * before you attempt to restart the level.
 */
int  progress_same(void);

/*
 * Please disable all checkpoints,
 * before you attempt to restart the level.
 */
int  progress_next(void);

void progress_rename(int);

/*
 * This replay function init will be replaced into the progress_replay_full.
 * Your functions will be replaced using seven parameters.
 */
_CRT_NB_UTIL_DEPRECATED(int, (const char *), progress_replay, progress_replay_full);

int  progress_replay_full(const char *filename,
                          int *g, int *m,
                          int *b, int *s, int *tt,
                          int mus);

int  progress_dead(void);
int  progress_done(void);
int  progress_last(void);

int  progress_lvl_high(void);
int  progress_set_high(void);

struct level *curr_level(void);

float curr_speed_percent(void);

int  curr_xp_penalty(void);
int  curr_balls     (void);
int  curr_score     (void);
int  curr_times     (void);
int  curr_times_diff(void);
int  curr_goal      (void);

/*
 * FIXME: To use the pre-efficient challenge game mode,
 * use `WGCL_GAMEMODE_IS_CHALLENGE` instead of `curr_mode() == MODE_CHALLENGE`.
 */
int  curr_mode(void);

#if NB_HAVE_PB_BOTH==1
int curr_flawless_runs(void);
#endif

int  progress_time_rank(void);
int  progress_goal_rank(void);
int  progress_coin_rank(void);

int  progress_times_rank(void);
int  progress_score_rank(void);

int  progress_reward_ball(int);

#if ENABLE_RFD==1
int  progress_rfd_take_powerup(int);
int  progress_rfd_get_powerup (int);
#endif

/*---------------------------------------------------------------------------*/

enum
{
    MODE_NONE       = 0,

    MODE_CHALLENGE  = 1,                 /* Challenge Mode  */
    MODE_NORMAL     = 2,                 /* Classic Mode    */
    MODE_STANDALONE = 3,                 /* Standalone Mode */
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    MODE_HARDCORE   = 4,                 /* Hardcore Mode!  */
#else
    MODE_ROGUE      = 4,                 /* Roguelike: cross-set random pool, no set progression */
#endif
    MODE_ZEN        = 5,                 /* Zen Mode        */
    MODE_BOOST_RUSH = 6,                 /* Boost Rush Mode */
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    MODE_CAMPAIGN   = 7,                 /* Campaign Mode   */
#endif
    MODE_DAILY      = 8,                 /* Daily Mode      */

    MODE_LIGHTNING  = 32,                /* Lightning Mode! */

    MODE_MAX
};

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
#define WGCL_GAMEMODE_IS_CHALLENGE     \
    (curr_mode() == MODE_CHALLENGE  || \
     curr_mode() == MODE_HARDCORE   || \
     curr_mode() == MODE_BOOST_RUSH || \
     curr_mode() == MODE_DAILY)
#else
#define WGCL_GAMEMODE_IS_CHALLENGE     \
    (curr_mode() == MODE_CHALLENGE  || \
     curr_mode() == MODE_ROGUE      || \
     curr_mode() == MODE_BOOST_RUSH || \
     curr_mode() == MODE_DAILY)
#endif

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
/*
 * This enumeration token will be replaced into MODE_HARDCORE.
 * Your token will be replaced while using campaign.
 */
#define MODE_ROGUE MODE_HARDCORE
#endif

const char *mode_to_str(int, int);

/*---------------------------------------------------------------------------*/

#endif
