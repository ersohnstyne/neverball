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

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
<<<<<<< HEAD
#elif NB_HAVE_PB_BOTH==1 && NB_PB_SDL3==1
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_oldnames.h>
#elif _WIN32 && __MINGW32__
#include <SDL2/SDL_thread.h>
#elif _WIN32 && _MSC_VER
#include <SDL_thread.h>
#elif _WIN32
#error Security compilation error: No target include file in path for Windows specified!
#else
#include <SDL_thread.h>
=======
#else
#include <SDL_thread.h>
#include "queue.h"
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "campaign.h"
#include "progress.h"
#include "demo.h"
#include "audio.h"
#include "config.h"
#include "binary.h"
#include "common.h"
#include "level.h"
#include "array.h"
#include "dir.h"
#include "cmd.h"
<<<<<<< HEAD
#include "queue.h"
=======
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

#include "game_server.h"
#include "game_client.h"
#include "game_proxy.h"
#include "game_common.h"

#define DATELEN sizeof ("DD.MM.YYYYTHH:MM:SS")

fs_file demo_fp;

/*---------------------------------------------------------------------------*/

static const char *demo_path(const char *name, int name_ten)
{
    static char name_ext[MAXSTR];

    SAFECPY(name_ext, name);
    SAFECAT(name_ext, name_ten ? ".nbrx" : ".nbr");

    static char path[MAXSTR];

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(path, sizeof (path),
#else
    sprintf(path,
#endif
            "Replays/%s", name_ext);

    return path;
}

static const char *demo_name(const char *path)
{
    static char name[MAXSTR];
    SAFECPY(name, base_name_sans(path,
                                 str_ends_with(path, ".nbrx") ?
                                 ".nbrx" : ".nbr"));
    return name;
}

/*---------------------------------------------------------------------------*/

int demo_requires_update;
static int demo_fp_state;

static int demo_header_read(fs_file fp, struct demo *d, int fp_ten)
{
    struct tm date = {0};
    char datestr[DATELEN];

    const int demo_src_magic   = get_index(fp);
    const int demo_src_version = get_index(fp);

#ifdef CMD_NBRX
    if (demo_src_magic == DEMO_MAGIC &&
        ((!fp_ten &&
          (demo_src_version >= DEMO_VERSION_MIN && demo_src_version <= 9)) ||
         (fp_ten &&
          (demo_src_version >= 10 && demo_src_version <= DEMO_VERSION))))
#else
    if (demo_src_magic == DEMO_MAGIC &&
        (demo_src_version >= DEMO_VERSION_MIN && demo_src_version <= DEMO_VERSION))
#endif
    {
        d->timer = get_index(fp);

        d->coins  = get_index(fp);
        d->status = get_index(fp);
        d->mode   = get_index(fp);

        get_string(fp, d->player, sizeof (d->player));
        get_string(fp, datestr, sizeof (datestr));

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        if (sscanf_s(datestr,
#else
        if (sscanf(datestr,
#endif
                  "%d-%d-%dT%d:%d:%d",
                  &date.tm_year,
                  &date.tm_mon,
                  &date.tm_mday,
                  &date.tm_hour,
                  &date.tm_min,
                  &date.tm_sec) != 6)
        {
            log_errorf("Invalid replay date format!: %s\n", datestr);
            return (demo_fp_state = 0);
        }

        date.tm_year -= 1900;
        date.tm_mon  -= 1;
        date.tm_isdst = -1;

        d->date = make_time_from_utc(&date);

        get_string(fp, d->shot, PATHMAX);
        get_string(fp, d->file, PATHMAX);

        d->time  = get_index(fp);
        d->goal  = get_index(fp);
        (void)     get_index(fp);
        d->score = get_index(fp);
        d->balls = get_index(fp);
        d->times = get_index(fp);

        return (demo_fp_state = 1);
    }

    if (fp_ten && demo_src_version > DEMO_VERSION)
        demo_requires_update = 1;

    return (demo_fp_state = 0);
}

static void demo_header_write(fs_file fp, struct demo *d)
{
    char datestr[DATELEN];

#ifdef __EMSCRIPTEN__
    sprintf(datestr, "%04d-%02d-%02dT%02d:%02d:%02d",
            EM_ASM_INT({ return new Date().getFullYear();  }),
            EM_ASM_INT({ return new Date().getMonth() + 1; }),
            EM_ASM_INT({ return new Date().getDate();      }),
            EM_ASM_INT({ return new Date().getHours();     }),
            EM_ASM_INT({ return new Date().getMinutes();   }),
            EM_ASM_INT({ return new Date().getSeconds();   }));
#elif _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    struct tm outputGmTime; gmtime_s(&outputGmTime, &d->date);
    strftime(datestr, sizeof (datestr), "%Y-%m-%dT%H:%M:%S", &outputGmTime);
#else
    strftime(datestr, sizeof (datestr), "%Y-%m-%dT%H:%M:%S", gmtime(&d->date));
#endif

    put_index(fp, DEMO_MAGIC);
    put_index(fp, DEMO_VERSION);
    put_index(fp, 0);
    put_index(fp, 0);
    put_index(fp, 0);
    put_index(fp, d->mode);

    put_string(fp, d->player);
    put_string(fp, datestr);

#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    put_string(fp, d->mode == MODE_CAMPAIGN || campaign_used() ?
                   "gui/levels/campaign_replay.jpg" : d->shot);
#else
    put_string(fp, d->shot);
#endif
    put_string(fp, d->file);

    put_index(fp, d->time);
    put_index(fp, d->goal);
    put_index(fp, 0);                   /* Unused (was goal enabled flag).   */
    put_index(fp, d->score);
    put_index(fp, d->balls);
    put_index(fp, d->times);
}

/*---------------------------------------------------------------------------*/

int demo_load(struct demo *d, const char *path)
{
    int rc = 0;

    if (d)
    {
        fs_file fp;

        memset(d, 0, sizeof (*d));

        if ((fp = fs_open_read(path)))
        {
            SAFECPY(d->path, path);
            SAFECPY(d->name, demo_name(path));

            if (demo_header_read(fp, d, str_ends_with(d->path, ".nbrx")))
                rc = 1;

            fs_close(fp);
            fp = NULL;
        }
    }

    return rc;
}

void demo_free(struct demo *d)
{
    if (d) {
        /* HACK: Just kick... ! - Ersohn Styne */

        memset(d->path,   0, sizeof (d->path));
        memset(d->name,   0, sizeof (d->path));
        memset(d->player, 0, sizeof (d->path));
        memset(d->shot,   0, sizeof (d->path));
        memset(d->file,   0, sizeof (d->path));

        d->timer  = 0;
        d->coins  = 0;
        d->status = 0;
        d->mode   = 0;

        d->time         = 0;
        d->score        = 0;
        d->balls        = 0;
        d->times        = 0;
        d->speedpercent = 0;

        memset(d, 0, sizeof (*d));
    }
}

int demo_state(void)
{
    return demo_fp_state;
}

/*---------------------------------------------------------------------------*/

int demo_exists(const char *name)
{
#ifdef CMD_NBRX
    return fs_exists(demo_path(name, 0)) || fs_exists(demo_path(name, 1));
#else
    return fs_exists(demo_path(name, 0));
#endif
}

const char *demo_format_name(const char *fmt,
                             const char *set,
                             const char *level,
                             int status)
{
    const char *d_status;
    static char name[MAXSTR];
    int         space_left;
    char       *numpart;

    if (!fmt)
        return NULL;

    if (!set)
        set = "none";

    if (!level)
        level = "00";

    switch (status)
    {
        case GAME_GOAL: d_status = "g"; break;
        case GAME_FALL: d_status = "xf"; break;
        case GAME_TIME: d_status = "xt"; break;
        default: d_status = "x"; break;
    }

    memset(name, 0, sizeof (name));
    space_left = MAXSTRLEN(name);

    /* Construct name, replacing each format sequence as appropriate. */

    while (*fmt && space_left > 0)
    {
        if (*fmt == '%')
        {
            fmt++;

            switch (*fmt)
            {
                case 's':
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    strncat_s(name, sizeof (name), set, space_left);
#else
                    strncat(name, set, space_left);
#endif
                    space_left -= strlen(set);
                    break;

                case 'l':
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    strncat_s(name, sizeof (name), level, space_left);
#else
                    strncat(name, level, space_left);
#endif
                    space_left -= strlen(level);
                    break;

                case 'r':
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    strncat_s(name, sizeof (name), d_status, space_left);
#else
                    strncat(name, d_status, space_left);
#endif
                    space_left -= strlen(d_status);
                    break;

                case '%':
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    strncat_s(name, sizeof (name), "%", space_left);
#else
                    strncat(name, "%", space_left);
#endif
                    space_left--;
                    break;

                case '\0':
                    /* Missing format. */
                    fmt--;
                    break;

                default:
                    /* Invalid format. */
                    break;
            }
        }
        else
        {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            strncat_s(name, sizeof (name), fmt, 1);
#else
            strncat(name, fmt, 1);
#endif
            space_left--;
        }

        fmt++;
    }

#ifdef DEMO_FORMAT_DATETIME
    struct tm date_src; time_t date_dst;

    /*
     * Append a unique datetime format preceded by an underscore to the
     * file name, discarding characters if there's not enough space
     * left in the buffer.
     */

    if (space_left < strlen("_YYYY-MM-DD_HH-MM-SS"))
        numpart = name + MAXSTRLEN(name) - strlen("_YYYY-MM-DD_HH-MM-SS");
    else
        numpart = name + MAXSTRLEN(name) - space_left;

    make_time_from_utc(&date_src);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(numpart, sizeof (numpart),
#else
    sprintf(numpart,
#endif
            "_%04d-%02d-%02d_%02d-%02d-%02d",
            date_src.tm_year + 1900,
            date_src.tm_mon + 1,
            date_src.tm_mday,
            date_src.tm_hour,
            date_src.tm_min,
            date_src.tm_sec);
#else
    /*
     * Append a unique 4-digit number preceded by an underscore to the
     * file name, discarding characters if there's not enough space
     * left in the buffer.
     */

    if (space_left < strlen("_23"))
        numpart = name + MAXSTRLEN(name) - strlen("_23");
    else
        numpart = name + MAXSTRLEN(name) - space_left;

    for (int i = 1; i < 100; i++)
    {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(numpart, sizeof (numpart),
#else
        sprintf(numpart,
#endif
                "_%02d", i);

        if (!demo_exists(name))
            break;
    }
#endif

    return name;
}

/*---------------------------------------------------------------------------*/
/*
 * Offload cmd_put() and stdio writes to a background thread so gameplay does
 * not block on disk I/O. Emscripten writes directly because MEMFS is already
 * in-memory.
 */

static fs_file writer_fp;

#ifdef __EMSCRIPTEN__

static void demo_writer_init(fs_file fp)
{
    writer_fp = fp;
}

void demo_play_cmd(union cmd *cmdp)
{
    cmd_put(writer_fp, cmdp);
    cmd_free(cmdp);
}

static void demo_writer_stop(void)
{
    writer_fp = NULL;
}

#else

static Queue       writer_queue;
static SDL_mutex  *writer_mutex;
static SDL_cond   *writer_cond;
static SDL_Thread *writer_thread;
static int         writer_stop;

static int demo_writer_main(void *data)
{
    (void) data;

    SDL_LockMutex(writer_mutex);

    for (;;)
    {
        while (queue_empty(writer_queue) && !writer_stop)
            SDL_CondWait(writer_cond, writer_mutex);

        if (!queue_empty(writer_queue))
        {
            union cmd *cmdp = (union cmd *) queue_deq(writer_queue);

            SDL_UnlockMutex(writer_mutex);

            cmd_put(writer_fp, cmdp);
            cmd_free(cmdp);

            SDL_LockMutex(writer_mutex);
        }
        else if (writer_stop)
        {
            break;
        }
    }

    SDL_UnlockMutex(writer_mutex);
    fs_flush(writer_fp);
    return 0;
}

static void demo_writer_init(fs_file fp)
{
    writer_fp    = fp;
    writer_queue = queue_new();
    writer_mutex = SDL_CreateMutex();
    writer_cond  = SDL_CreateCond();
    writer_stop  = 0;

    if (writer_queue && writer_mutex && writer_cond)
        writer_thread = SDL_CreateThread(demo_writer_main, "demo_writer", NULL);

    if (!writer_thread)
    {
        if (writer_cond)  { SDL_DestroyCond(writer_cond);   writer_cond  = NULL; }
        if (writer_mutex) { SDL_DestroyMutex(writer_mutex); writer_mutex = NULL; }
        if (writer_queue) { queue_free(writer_queue);       writer_queue = NULL; }
    }
}

void demo_play_cmd(union cmd *cmdp)
{
    if (writer_thread)
    {
        int was_empty;

        SDL_LockMutex(writer_mutex);
        was_empty = queue_empty(writer_queue);
        queue_enq(writer_queue, cmdp);
        SDL_UnlockMutex(writer_mutex);

        /*
         * Signal outside the lock to avoid immediate lock contention; wakeup
         * cannot be lost because was_empty and queue_enq ran under writer_mutex.
         */
        if (was_empty)
            SDL_CondSignal(writer_cond);
        return;
    }

    cmd_put(writer_fp, cmdp);
    cmd_free(cmdp);
}

static void demo_writer_stop(void)
{
    if (writer_thread)
    {
        SDL_LockMutex(writer_mutex);
        writer_stop = 1;
        SDL_UnlockMutex(writer_mutex);

        SDL_CondSignal(writer_cond);

        SDL_WaitThread(writer_thread, NULL);
        writer_thread = NULL;

        SDL_DestroyCond(writer_cond);
        writer_cond = NULL;

        SDL_DestroyMutex(writer_mutex);
        writer_mutex = NULL;

        queue_free(writer_queue);
        writer_queue = NULL;
    }

    writer_fp = NULL;
}

#endif

/*---------------------------------------------------------------------------*/

#define DEMO_WRITE_BUF_SIZE (256 * 1024)

/*
 * Offload cmd_put() and stdio writes to a background thread so gameplay does
 * not block on disk I/O. Emscripten writes directly because MEMFS is already
 * in-memory.
 */

static fs_file writer_fp;

#ifdef __EMSCRIPTEN__

static void demo_writer_init(fs_file fp)
{
    writer_fp = fp;
}

void demo_play_cmd(union cmd *cmdp)
{
    cmd_put(writer_fp, cmdp);
    cmd_free(cmdp);
}

static void demo_writer_stop(void)
{
    writer_fp = NULL;
}

#else

static Queue       writer_queue;
static SDL_mutex  *writer_mutex;
static SDL_cond   *writer_cond;
static SDL_Thread *writer_thread;
static int         writer_stop;

static int demo_writer_main(void *data)
{
    (void) data;

    SDL_LockMutex(writer_mutex);

    for (;;)
    {
        while (queue_empty(writer_queue) && !writer_stop)
            SDL_CondWait(writer_cond, writer_mutex);

        if (!queue_empty(writer_queue))
        {
            union cmd *cmdp = (union cmd *) queue_deq(writer_queue);

            SDL_UnlockMutex(writer_mutex);

            cmd_put(writer_fp, cmdp);
            cmd_free(cmdp);

            SDL_LockMutex(writer_mutex);
        }
        else if (writer_stop)
        {
            break;
        }
    }

    SDL_UnlockMutex(writer_mutex);
    fs_flush(writer_fp);
    return 0;
}

static void demo_writer_init(fs_file fp)
{
    writer_fp    = fp;
    writer_queue = queue_new();
    writer_mutex = SDL_CreateMutex();
    writer_cond  = SDL_CreateCond();
    writer_stop  = 0;

    if (writer_queue && writer_mutex && writer_cond)
        writer_thread = SDL_CreateThread(demo_writer_main, "demo_writer", NULL);

    if (!writer_thread)
    {
        if (writer_cond)  { SDL_DestroyCond(writer_cond);   writer_cond  = NULL; }
        if (writer_mutex) { SDL_DestroyMutex(writer_mutex); writer_mutex = NULL; }
        if (writer_queue) { queue_free(writer_queue);       writer_queue = NULL; }
    }
}

void demo_play_cmd(union cmd *cmdp)
{
    if (writer_thread)
    {
        int was_empty;

        SDL_LockMutex(writer_mutex);
        was_empty = queue_empty(writer_queue);
        queue_enq(writer_queue, cmdp);
        SDL_UnlockMutex(writer_mutex);

        /*
         * Signal outside the lock to avoid immediate lock contention; wakeup
         * cannot be lost because was_empty and queue_enq ran under writer_mutex.
         */
        if (was_empty)
            SDL_CondSignal(writer_cond);
        return;
    }

    cmd_put(writer_fp, cmdp);
    cmd_free(cmdp);
}

static void demo_writer_stop(void)
{
    if (writer_thread)
    {
        SDL_LockMutex(writer_mutex);
        writer_stop = 1;
        SDL_UnlockMutex(writer_mutex);

        SDL_CondSignal(writer_cond);

        SDL_WaitThread(writer_thread, NULL);
        writer_thread = NULL;

        SDL_DestroyCond(writer_cond);
        writer_cond = NULL;

        SDL_DestroyMutex(writer_mutex);
        writer_mutex = NULL;

        queue_free(writer_queue);
        writer_queue = NULL;
    }

    writer_fp = NULL;
}

#endif

/*---------------------------------------------------------------------------*/

#define DEMO_WRITE_BUF_SIZE (256 * 1024)

static struct demo demo_play;

static int demo_stat_valid;

int demo_play_init(const char *name, const struct level *level,
                   int mode, int scores, int balls, int times, float speedpercent)
{
#if !DISABLE_RECORDINGS
    struct demo *d = &demo_play;

    /* Stop any prior active recording before memset overwrites demo_play.path. */
    if (demo_play_active())
        demo_play_stop(1);

    memset(d, 0, sizeof (*d));

    SAFECPY(d->path,   demo_path(name, DEMO_VERSION > 9));
    SAFECPY(d->name,   name);
    SAFECPY(d->player, config_get_s(CONFIG_PLAYER));
    SAFECPY(d->shot,   level_shot(level));
    SAFECPY(d->file,   level_file(level));

    d->mode  = mode;
    d->date  = time(NULL);
    d->time  = level_time(level);
    d->goal  = level_goal(level);
    d->score = scores;
    d->balls = balls;
    d->times = times;

    d->speedpercent = speedpercent;
    if ((demo_fp = fs_open_write(d->path)))
    {
        /* Write the header before the worker thread starts and takes ownership of demo_fp. */
#ifndef __EMSCRIPTEN__
        fs_set_buffer(demo_fp, DEMO_WRITE_BUF_SIZE);
#endif
        demo_header_write(demo_fp, d);
        demo_stat_valid = 0;

        demo_writer_init(demo_fp);
        return 1;
    }
#endif
    return 0;
}

int demo_play_active(void)
{
    return demo_fp != NULL && writer_fp != NULL;
}

void demo_play_stat(int status, int coins, int timer)
{
    /*
     * Defer header patching until demo_play_stop() joins the writer thread,
     * since writer_thread owns demo_fp.
     */
    if (demo_play_active())
    {
        demo_play.status = status;
        demo_play.coins  = coins;
        demo_play.timer  = timer;
        demo_stat_valid  = 1;
    }
}

static void demo_refresh(void)
{
#ifdef __EMSCRIPTEN__
    EM_ASM({
        Neverball.refreshReplays();
    });
#endif
}

void demo_play_stop(int d)
{
    if (demo_play_active())
    {
        demo_writer_stop();

        /* writer_thread has joined, so demo_fp is safe to seek and patch. */
        if (!d && demo_stat_valid)
        {
            fs_seek(demo_fp, 8, SEEK_SET);
            put_index(demo_fp, demo_play.timer);
            put_index(demo_fp, demo_play.coins);
            put_index(demo_fp, demo_play.status);
        }

        fs_close(demo_fp);
        demo_fp = NULL;
        demo_stat_valid = 0;

        if (d) fs_remove(demo_play.path);

        demo_refresh();
    }
}

int demo_saved(void)
{
    /* Avoid probing the filesystem while recording is still active. */
    return demo_play_active() || fs_exists(demo_play.path);
}

int demo_rename(const char *name)
{
    int r = 1;
    char path[MAXSTR];

    if (name && *name)
    {
        SAFECPY(path, demo_path(name, DEMO_VERSION > 9));

        if (strcmp(demo_play.name, name) != 0 && fs_exists(demo_play.path))
        {
            r = fs_rename(demo_play.path, path);
            demo_refresh();
        }
    }

    return r;
}

void demo_rename_player(const char *name, const char *player)
{
    /* TODO */
    return;
}

/*---------------------------------------------------------------------------*/

static struct lockstep update_step;

static void demo_update_read(float dt)
{
    if (demo_fp)
    {
        union cmd cmd;

        while (cmd_get(demo_fp, &cmd))
        {
            game_proxy_enq(&cmd);

            if (cmd.type == CMD_UPDATES_PER_SECOND)
                update_step.dt = 1.0f / cmd.ups.n;

            if (cmd.type == CMD_END_OF_UPDATE)
            {
                game_client_sync(0);
                break;
            }
        }
    }
}

static struct lockstep update_step = { demo_update_read, DT };

float demo_replay_blend(void)
{
    return lockstep_blend(&update_step);
}

/*---------------------------------------------------------------------------*/

static struct demo demo_replay;

const char *curr_demo(void)
{
    return curr_demo_path();
}

const char *curr_demo_path(void)
{
    return demo_replay.path;
}

int curr_demo_mode(void)
{
    return demo_replay.mode;
}

int curr_demo_curr_balls(void)
{
    return demo_replay.balls;
}

int curr_demo_status(void)
{
    return demo_replay.status;
}

int demo_replay_init(const char *path, int *g, int *m, int *b, int *s, int *tt, float *spp)
{
    lockstep_clr(&update_step);

    if (demo_play_active())
        demo_play_stop(1);

    if ((demo_fp = fs_open_read(path)))
    {
        if (demo_header_read(demo_fp, &demo_replay, str_ends_with(path, ".nbrx")))
        {
            struct level level;

            SAFECPY(demo_replay.path, path);
            SAFECPY(demo_replay.name, demo_name(path));

            if (level_load(demo_replay.file, &level))
            {
                if (g)  *g  = demo_replay.goal;
                if (m)  *m  = demo_replay.mode;
                if (b)  *b  = demo_replay.balls;
                if (s)  *s  = demo_replay.score;
                if (tt) *tt = demo_replay.times;

                if (spp) *spp = demo_replay.speedpercent;

                /*
                 * Init client and then read and process the first batch of
                 * commands from the replay file.
                 */

                if (game_client_init(demo_replay.file))
                {
                    game_client_toggle_show_balls(1);

                    if (g && b && s && tt)
                    {
                        const int progress_challenge_classic = demo_replay.mode == MODE_CHALLENGE || demo_replay.mode == MODE_BOOST_RUSH
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
                                                            || demo_replay.mode == MODE_HARDCORE
#else
                                                            || demo_replay.mode == MODE_ROGUE
#endif
                                                            || demo_replay.mode == MODE_DAILY;

#ifdef _DEBUG
                        const int progress_challenge_lightning = progress_challenge_classic;
#else
                        const int progress_challenge_lightning = demo_replay.mode == MODE_LIGHTNING;
#endif

                        if (progress_challenge_lightning)
                        {
                            audio_music_stop();
                            audio_music_fade_to(0.5f, "bgm/challenge_bjwld_lightning_main_start.ogg", 0);
                            audio_music_intensedanger_fade_to(0.5f, "bgm/challenge_bjwld_lightning_intense_start.ogg", 0);
                            audio_music_enq_multi("bgm/challenge_bjwld_lightning_main_loop.ogg", "bgm/challenge_bjwld_lightning_intense_loop.ogg", 1);
                        }
                        else
                            audio_music_fade_to(1.0f, progress_challenge_classic
                                                    ? "bgm/challenge_mbu.ogg" :
                                                      BGM_TITLE_MAP(level.song), 1);
                    }

                    demo_update_read(0);

                    if (!fs_eof(demo_fp))
                        return 1;
                }
            }
        }

        fs_close(demo_fp);
        demo_fp = NULL;
    }

    return 0;
}

int demo_replay_step(float dt)
{
    if (demo_fp)
    {
        lockstep_run(&update_step, dt);
        return !fs_eof(demo_fp);
    }
    return 0;
}

void demo_replay_stop(int d)
{
<<<<<<< HEAD
    if (demo_fp_state)
        demo_fp_state = 0;

=======
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
    if (demo_fp && !demo_play_active())
    {
        fs_close(demo_fp);
        demo_fp = NULL;

        if (d) fs_remove(demo_replay.path);

        demo_refresh();
    }
}

void demo_replay_speed(int speed)
{
    if (SPEED_NONE <= speed && speed < SPEED_MAX)
        lockstep_scl(&update_step, SPEED_FACTORS[speed]);
}

void demo_replay_manual_speed(float speeddir)
{
    lockstep_scl(&update_step, speeddir);
}

/*---------------------------------------------------------------------------*/
