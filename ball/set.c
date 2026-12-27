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
#endif

#include <stdio.h>
#include <string.h>

#include "strbuf/joinstr.h"

#if NB_HAVE_PB_BOTH==1
#include "account_wgcl.h"
#include "campaign.h"
#include "networking.h"

#if NB_STEAM_API==1
#include "score_online.h"
#endif
#endif

#include "glext.h"
#include "fbo.h"
#include "account.h"
#include "config.h"
#include "video.h"
#include "image.h"
#include "set.h"
#include "common.h"
#include "fs.h"
#include "log.h"
#include "lang.h"
#include "../putt/course.h"

#include "package_superwaifu.h"

#include "game_server.h"
#include "game_client.h"
#include "game_proxy.h"

#if NB_HAVE_PB_BOTH==1
#include "progress.h"
#endif

/*---------------------------------------------------------------------------*/

struct set
{
    /* Level set info                                                        */

    char file[PATHMAX];

    char *id;                           /* Internal set identifier           */
    char *name;                         /* Set name                          */
    char *desc;                         /* Set description                   */
    char *shot;                         /* Set screen-shot                   */

#if NB_HAVE_PB_BOTH==1
    int   star;                         /* Set stars (set)                   */
    int   star_prev;                    /* Set stars (current)               */
    int   star_obtained;                /* Set stars (current)               */

    int   balls_needed;                 /* Balls needed to start challenge   */
#endif

    /* HS Info                                                               */

    char *user_scores;                  /* User high-score file              */
    char *cheat_scores;                 /* Cheat mode score file             */

    struct score coin_score;            /* Challenge score (most coins)      */
    struct score time_score;            /* Challenge score (best time)       */

    /* Level info                                                            */

    int   count;                        /* Number of levels                  */
    char *level_name_v[MAXLVL];         /* List of level file names          */
};

#define SET_GET(a, i) ((struct set *) array_get((a), (i)))

static Array sets;
static int   curr;

static struct level level_v[MAXLVL_SET];

static char *bundled_filenames[64];
static int bundled_count;

/*---------------------------------------------------------------------------*/

#define SCORE_VERSION 3

static int score_version;

#define put_score  staticlocal_set_put_score
#define get_score  staticlocal_set_get_score
#define find_level staticlocal_set_find_level
#define get_stats  staticlocal_set_get_stats

static void put_score(fs_file fp, const struct score *s)
{
    for (int i = RANK_HARD; i <= RANK_EASY; i++)
        fs_printf(fp, "%d %d %s\n", s->timer[i], s->coins[i], s->player[i]);
}

static int get_score(fs_file fp, struct score *s)
{
    char line[MAXSTR];

    for (int i = RANK_HARD; i <= RANK_EASY; i++)
    {
        int n = -1;

        if (!fs_gets(line, sizeof (line), fp))
            return 0;

        strip_newline(line);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        if (sscanf_s(line,
#else
        if (sscanf(line,
#endif
                   "%d %d %n", &s->timer[i], &s->coins[i], &n) < 2)
            return 0;

        if (n < 0)
            return 0;

        SAFECPY(s->player[i], line + n);
    }

    return 1;
}

void set_store_hs(void)
{
    if (!sets) return;

    const struct set *s = SET_GET(sets, curr);
    fs_file fp;
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
    if ((fp = fs_open_write(config_cheat() ? s->cheat_scores : s->user_scores)))
#else
    if ((fp = fs_open_write(s->user_scores)))
#endif
    {
#if NB_HAVE_PB_BOTH==1
        fs_printf(fp, "version %d\nrewarded %d\nset %s\n", SCORE_VERSION,
                      s->star_obtained, s->id);
#else
        fs_printf(fp, "version %d\nset %s\n", 2, s->id);
#endif

        put_score(fp, &s->time_score);
        put_score(fp, &s->coin_score);

        for (int i = 0; i < s->count; i++)
        {
            const struct level *l = &level_v[i];

            int flags = 0;

            if (l->is_locked)    flags |= LEVEL_LOCKED;
            if (l->is_completed) flags |= LEVEL_COMPLETED;

            fs_printf(fp, "level %d %d %s\n", flags, l->version_num, l->file);

            fs_printf(fp, "stats %d %d %d\n", l->stats.completed,
                      l->stats.timeout, l->stats.fallout);

            put_score(fp, &l->scores[SCORE_TIME]);
            put_score(fp, &l->scores[SCORE_GOAL]);
            put_score(fp, &l->scores[SCORE_COIN]);
        }

        fs_close(fp);
        fp = NULL;
    }
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
    else log_errorf("Failure to save set high scores!: %s / %s\n",
                    config_cheat() ? s->cheat_scores : s->user_scores,
                    fs_error());
#else
    else log_errorf("Failure to save set high scores!: %s / %s\n",
                    s->user_scores, fs_error());
#endif
}

static struct level *find_level(const struct set *s, const char *file)
{
    for (int i = 0; i < s->count; i++)
        if (strcmp(level_v[i].file, file) == 0)
            return &level_v[i];

    return NULL;
}

static int get_stats(fs_file fp, struct level *l)
{
    char line[MAXSTR];

    if (!fs_gets(line, sizeof (line), fp))
        return 0;

    strip_newline(line);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    if (sscanf_s(line, "stats %d %d %d", &l->stats.completed,
                                         &l->stats.timeout,
                                         &l->stats.fallout) < 3)
#else
    if (sscanf(line, "stats %d %d %d", &l->stats.completed,
                                       &l->stats.timeout,
                                       &l->stats.fallout) < 3)
#endif
    {
        /* compatible with save files without stats info */
        l->stats.completed = 0;
        l->stats.timeout   = 0;
        l->stats.fallout   = 0;

        /* stats not available, rewind file pointer */
        fs_seek(fp, -strlen(line) - 1, SEEK_CUR);
    }

    return 1;
}

#if NB_HAVE_PB_BOTH==1
void WGCL_LevelSet_PostLoadHS(int load_mostcoins,
                              const char *player_hard, int coin_hard, int time_hard,
                              const char *player_medm, int coin_medm, int time_medm,
                              const char *player_easy, int coin_easy, int time_easy)
{
    struct set *s = SET_GET(sets, curr);

    int i, j;

    for (i = 0; i < RANK_LAST; i++)
    {
        int time_rank_default = RANK_LAST, time_score_can_insert = 1;
        int coin_rank_default = RANK_LAST, coin_score_can_insert = 1;

        switch (i)
        {
            case RANK_HARD:
                for (j = 0; j < 3; j++) {
                    if (load_mostcoins && strcmp(s->coin_score.player[j], player_hard) == 0) coin_score_can_insert = 0;
                    else if (!load_mostcoins && strcmp(s->time_score.player[j], player_hard) == 0) time_score_can_insert = 0;
                }
                if (strlen(player_hard) >= 3 && coin_hard >= 0) {
                    if (load_mostcoins && coin_score_can_insert) score_coin_insert(&s->coin_score, &coin_rank_default, player_hard, time_hard, coin_hard);
                    else if (!load_mostcoins && time_score_can_insert) score_time_insert(&s->time_score, &time_rank_default, player_hard, time_hard, coin_hard);
                }
                break;
            case RANK_MEDM:
                for (j = 0; j < 3; j++) {
                    if (load_mostcoins && strcmp(s->coin_score.player[j], player_medm) == 0) coin_score_can_insert = 0;
                    else if (!load_mostcoins && strcmp(s->time_score.player[j], player_medm) == 0) time_score_can_insert = 0;
                }
                if (strlen(player_medm) >= 3 && coin_medm >= 0) {
                    if (load_mostcoins && coin_score_can_insert) score_coin_insert(&s->coin_score, &coin_rank_default, player_hard, time_hard, coin_hard);
                    else if (!load_mostcoins && time_score_can_insert) score_time_insert(&s->time_score, &time_rank_default, player_hard, time_hard, coin_hard);
                }
                break;
            case RANK_EASY:
                for (j = 0; j < 3; j++) {
                    if (load_mostcoins && strcmp(s->coin_score.player[j], player_easy) == 0) coin_score_can_insert = 0;
                    else if (!load_mostcoins && strcmp(s->time_score.player[j], player_easy) == 0) time_score_can_insert = 0;
                }
                if (strlen(player_easy) >= 3 && coin_easy >= 0) {
                    if (load_mostcoins && coin_score_can_insert) score_coin_insert(&s->coin_score, &coin_rank_default, player_hard, time_hard, coin_hard);
                    else if (!load_mostcoins && time_score_can_insert) score_time_insert(&s->time_score, &time_rank_default, player_hard, time_hard, coin_hard);
                }
                break;
        }
    }
}

/**
 * WGCL: Load the world highscore for the current set.
 *
 * @param s The current level set
 */
static void set_load_hs_world(struct set *s)
{
    log_printf("WGCL: Loading world set highscore...: %s\n", s->id);

#if defined(__EMSCRIPTEN__)
    EM_ASM({ Neverball.gamecore_levelset_loadhs(UTF8ToString($0)); }, s->id);
#elif _WIN32 && _MSC_VER
    struct score_world_wgcl time_score_world;
    struct score_world_wgcl coin_score_world;

    if (!account_wgcl_seths_load(s->id, &time_score_world, &coin_score_world))
        return;

    int i, j;

    for (i = 0; i < 3; i++)
    {
        int time_rank_default = RANK_LAST, time_score_can_insert = 1;
        int coin_rank_default = RANK_LAST, coin_score_can_insert = 1;

        for (j = 0; j < 3; j++)
            if (strcmp(time_score_world.player[i], s->time_score.player[j]) == 0) time_score_can_insert = 0;

        if (time_score_can_insert && time_score_world.coins[i] >= 0)
            score_time_insert(&s->time_score, &time_rank_default, time_score_world.player[i], time_score_world.timer[i], time_score_world.coins[i]);

        for (j = 0; j < 3; j++)
            if (strcmp(coin_score_world.player[i], s->coin_score.player[j]) == 0) coin_score_can_insert = 0;

        if (coin_score_can_insert && coin_score_world.coins[i] >= 0)
            score_coin_insert(&s->coin_score, &time_rank_default, coin_score_world.player[i], coin_score_world.timer[i], coin_score_world.coins[i]);
    }
#endif
}
#else
/**
 * WGCL: Load the world highscore for the current set.
 *
 * You need to join Pennyball Discord Server in order
 * to activate the world set highscore:
 *
 * https://discord.gg/qnJR263Hm2/
 */
#define set_load_hs_world(_ps) ((void *) 0)
#endif

static void set_load_hs_v3(fs_file fp, struct set *s, char *buf, int size)
{
    struct score time_score;
    struct score coin_score;

#if NB_HAVE_PB_BOTH==1
    int rewarded_stars = 0;
    int set_stars = 0;
#endif

    int set_score = 0;
    int set_match = 1;

    while (fs_gets(buf, size, fp))
    {
        int set_version = 0;
        int flags       = 0;
        int n           = 0;

        strip_newline(buf);

#if NB_HAVE_PB_BOTH==1
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        if (sscanf_s(buf,
#else
        if (sscanf(buf,
#endif
                   "rewarded %d", &rewarded_stars) >= 1)
            set_stars = 1;

        else
#endif
        if (strncmp(buf, "set ", 4) == 0)
        {
            get_score(fp, &time_score);
            get_score(fp, &coin_score);
            set_load_hs_world(s);

            set_score = 1;
        }
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        else if (sscanf_s(buf,
#else
        else if (sscanf(buf,
#endif
                        "level %d %d %n", &flags, &set_version, &n) >= 2)
        {
            struct level *l;

            if ((l = find_level(s, buf + n)))
            {
                get_stats(fp, l);

                /* Always prefer "locked" flag from the score file. */

                l->is_locked = (flags & LEVEL_LOCKED);

                /* Only use "completed" flag and scores on version match. */

                if (set_version == l->version_num)
                {
                    l->is_completed = (flags & LEVEL_COMPLETED);

                    get_score(fp, &l->scores[SCORE_TIME]);
                    get_score(fp, &l->scores[SCORE_GOAL]);
                    get_score(fp, &l->scores[SCORE_COIN]);
                }
                else set_match = 0;
            }
            else set_match = 0;
        }
    }

#if NB_HAVE_PB_BOTH==1
    if (set_match && set_stars && s->star > 0)
    {
        s->star_obtained = rewarded_stars;
        s->star_prev = s->star_obtained;
    }
#endif

    if (set_match && set_score)
    {
        s->time_score = time_score;
        s->coin_score = coin_score;
    }
}

static void set_load_hs_v2(fs_file fp, struct set *s, char *buf, int size)
{
    struct score time_score;
    struct score coin_score;

    int set_score = 0;
    int set_match = 1;

    while (fs_gets(buf, size, fp))
    {
        int set_version = 0;
        int flags       = 0;
        int n           = 0;

        strip_newline(buf);

        if (strncmp(buf, "set ", 4) == 0)
        {
            get_score(fp, &time_score);
            get_score(fp, &coin_score);
            set_load_hs_world(s);

            set_score = 1;
        }
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        else if (sscanf_s(buf,
#else
        else if (sscanf(buf,
#endif
                        "level %d %d %n", &flags, &set_version, &n) >= 2)
        {
            struct level *l;

            if ((l = find_level(s, buf + n)))
            {
                get_stats(fp, l);

                /* Always prefer "locked" flag from the score file. */

                l->is_locked = (flags & LEVEL_LOCKED);

                /* Only use "completed" flag and scores on version match. */

                if (set_version == l->version_num)
                {
                    l->is_completed = (flags & LEVEL_COMPLETED);

                    get_score(fp, &l->scores[SCORE_TIME]);
                    get_score(fp, &l->scores[SCORE_GOAL]);
                    get_score(fp, &l->scores[SCORE_COIN]);
                }
                else set_match = 0;
            }
            else set_match = 0;
        }
    }

    if (set_match && set_score)
    {
        s->time_score = time_score;
        s->coin_score = coin_score;
    }
}

static void set_load_hs_v1(fs_file fp, struct set *s, char *buf, int size)
{
    struct level *l;
    int    i, n;

    /* First line holds level states. */

    n = MIN(strlen(buf), s->count);

    for (i = 0; i < n; i++)
    {
        l = &level_v[i];

        l->is_locked    = (buf[i] == 'L');
        l->is_completed = (buf[i] == 'C');
    }

    get_score(fp, &s->time_score);
    get_score(fp, &s->coin_score);
    set_load_hs_world(s);

    for (i = 0; i < n; i++)
    {
        l = &level_v[i];

        get_score(fp, &l->scores[SCORE_TIME]);
        get_score(fp, &l->scores[SCORE_GOAL]);
        get_score(fp, &l->scores[SCORE_COIN]);
    }
}

static void set_load_hs(void)
{
    struct set *s = SET_GET(sets, curr);
    fs_file fp;
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
    if ((fp = fs_open_read(config_cheat() ? s->cheat_scores : s->user_scores)))
#else
    if ((fp = fs_open_read(s->user_scores)))
#endif
    {
        char buf[MAXSTR];

        if (fs_gets(buf, sizeof (buf), fp))
        {
            strip_newline(buf);

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            if (sscanf_s(buf,
#else
            if (sscanf(buf,
#endif
                       "version %d", &score_version) == 1)
            {
                switch (score_version)
                {
                    case 2: set_load_hs_v2(fp, s, buf, sizeof (buf)); break;
                    case 3: set_load_hs_v3(fp, s, buf, sizeof (buf)); break;
                }
            }
            else
                set_load_hs_v1(fp, s, buf, sizeof (buf));
        }

        fs_close(fp);
        fp = NULL;
    }
    else set_load_hs_world(s);
}

/*---------------------------------------------------------------------------*/

int set_cmp_available_packages(const void *A, const void *B)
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

int set_check_id(const unsigned char *name, const char *needle)
{
    const unsigned char *haystack, *c;

    /* Validate inputs */

    if (name == NULL || needle == NULL)
        return 0; /* Invalid input */

    if (*needle == '\0')
        return 1; /* Empty substring is always "found" */

    /*
     * Search for the given string in set ID name
     * (just omnit prefix "set-", if necessary).
     */

    return (int) (strstr(str_starts_with(name, "set-") ? name + 4 : name, needle) != NULL);
}

static void set_free(struct set *s);

static int set_load_v1(struct set *s, fs_file fin)
{
    char *scores, *level_name;

    if (read_line(&s->name, fin) &&
        read_line(&s->desc, fin) &&
        read_line(&s->id, fin) &&
        read_line(&s->shot, fin) &&
        read_line(&scores, fin))
    {
        /* HACK: Using temporary HS values may especially efficient version. */

        int tmp_hs_timer[RANK_LAST], tmp_hs_coins[RANK_LAST];

        for (int i = 0; i < 3; i++)
        {
            tmp_hs_timer[i] = 359999;
            tmp_hs_coins[i] = 0;
        }

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sscanf_s(scores,
#else
        sscanf(scores,
#endif
#if NB_HAVE_PB_BOTH==1
               "%d %d %d %d %d %d %d %d",
#else
               "%d %d %d %d %d %d",
#endif
               &tmp_hs_timer[RANK_HARD],
               &tmp_hs_timer[RANK_MEDM],
               &tmp_hs_timer[RANK_EASY],
               &tmp_hs_coins[RANK_HARD],
               &tmp_hs_coins[RANK_MEDM],
               &tmp_hs_coins[RANK_EASY]
#if NB_HAVE_PB_BOTH==1
               , &s->star, &s->balls_needed
#endif
        );

        free(scores);

        for (int i = 0; i < 3; i++)
        {
            if (tmp_hs_timer[i] != 0) s->time_score.timer[i] = tmp_hs_timer[i];
            if (tmp_hs_coins[i] != 0) s->time_score.coins[i] = tmp_hs_coins[i];
        }

        while (s->count < MAXLVL && read_line(&level_name, fin))
        {
            strip_spaces(level_name);

            if (*level_name)
            {
                s->level_name_v[s->count] = level_name;
                s->count++;
            }
            else
            {
                free(level_name);
                level_name = NULL;
            }
        }

        return 1;
    }

    return 0;
}

static int set_load_v2(struct set *s, fs_file fin)
{
    char buf[512];

    while (fs_gets(buf, sizeof (buf), fin))
    {
        int i = 0, j = 0, k = 0, n = 0;

        strip_spaces(buf);
        
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        if (sscanf_s(buf, "name %n", &n) >= 0 && n > 0)
        {
            if (s->name)
                free(s->name);

            s->name = dupe_string(buf + n);
        }
        else if (sscanf_s(buf, "desc %n", &n) >= 0 && n > 0)
        {
            if (s->desc)
                free(s->desc);

            s->desc = dupe_string(buf + n);
        }
        else if (sscanf_s(buf, "id %n", &n) >= 0 && n > 0)
        {
            if (s->id)
                free(s->id);

            s->id = dupe_string(buf + n);
        }
        else if (sscanf_s(buf, "shot %n", &n) >= 0 && n > 0)
        {
            if (s->shot)
                free(s->shot);

            s->shot = dupe_string(buf + n);
        }
        else if ((n = sscanf_s(buf, "time_hs %d %d %d", &i, &j, &k)) >= 1)
        {
            s->time_score.timer[RANK_HARD] = i;

            if (n > 1)
                s->time_score.timer[RANK_MEDM] = j;

            if (n > 2)
                s->time_score.timer[RANK_EASY] = k;
        }
        else if ((n = sscanf_s(buf, "coin_hs %d %d %d", &i, &j, &k)) >= 1)
        {
            s->coin_score.coins[RANK_HARD] = i;

            if (n > 1)
                s->coin_score.coins[RANK_MEDM] = j;

            if (n > 2)
                s->coin_score.coins[RANK_EASY] = k;
        }
        else if (sscanf_s(buf, "level %n", &n) >= 0 && n > 0)
        {
            if (s->count < MAXLVL)
            {
                s->level_name_v[s->count] = dupe_string(buf + n);
                s->count++;
            }
            else log_errorf("%s has too many levels\n", s->file);
        }
#if NB_HAVE_PB_BOTH==1
        else if (sscanf_s(buf, "set_stars %n", &n) >= 0 && n > 0)
            s->star = n;
        else if (sscanf_s(buf, "stars %n", &n) >= 0 && n > 0)
            s->star = n;
        else if (sscanf_s(buf, "required_balls %n", &n) >= 0 && n > 0)
            s->balls_needed = n;
        else if (sscanf_s(buf, "balls %n", &n) >= 0 && n > 0)
            s->balls_needed = n;
#endif
#else
        if (sscanf(buf, "name %n", &n) >= 0 && n > 0)
        {
            if (s->name)
                free(s->name);

            s->name = dupe_string(buf + n);
        }
        else if (sscanf(buf, "desc %n", &n) >= 0 && n > 0)
        {
            if (s->desc)
                free(s->desc);

            s->desc = dupe_string(buf + n);
        }
        else if (sscanf(buf, "id %n", &n) >= 0 && n > 0)
        {
            if (s->id)
                free(s->id);

            s->id = dupe_string(buf + n);
        }
        else if (sscanf(buf, "shot %n", &n) >= 0 && n > 0)
        {
            if (s->shot)
                free(s->shot);

            s->shot = dupe_string(buf + n);
        }
        else if ((n = sscanf(buf, "time_hs %d %d %d", &i, &j, &k)) >= 1)
        {
            s->time_score.timer[RANK_HARD] = i;

            if (n > 1)
                s->time_score.timer[RANK_MEDM] = j;

            if (n > 2)
                s->time_score.timer[RANK_EASY] = k;
        }
        else if ((n = sscanf(buf, "coin_hs %d %d %d", &i, &j, &k)) >= 1)
        {
            s->coin_score.coins[RANK_HARD] = i;

            if (n > 1)
                s->coin_score.coins[RANK_MEDM] = j;

            if (n > 2)
                s->coin_score.coins[RANK_EASY] = k;
        }
        else if (sscanf(buf, "level %n", &n) >= 0 && n > 0)
        {
            if (s->count < MAXLVL)
            {
                s->level_name_v[s->count] = dupe_string(buf + n);
                s->count++;
            }
            else log_errorf("%s has too many levels\n", s->file);
        }
#if NB_HAVE_PB_BOTH==1
        else if (sscanf(buf, "set_stars %n", &n) >= 0 && n > 0)
            s->star = n;
        else if (sscanf(buf, "stars %n", &n) >= 0 && n > 0)
            s->star = n;
        else if (sscanf(buf, "required_balls %n", &n) >= 0 && n > 0)
            s->balls_needed = n;
        else if (sscanf(buf, "balls %n", &n) >= 0 && n > 0)
            s->balls_needed = n;
#endif
#endif
    }

    return (s->name && s->count > 0);
}

static const char *guess_set_id(const char *path)
{
    const char *base = base_name_sans(path, ".txt");

    if (!base) return "IDNOTFOUND";

    if (str_starts_with(base, "set-"))
        base += 4;

    if (!*base) return "IDNOTFOUND";

    return base;
}

static int set_load(struct set *s, const char *filename)
{
    fs_file  fin;
    char     buf[16];
    int      curr_date_month = 0;

    if (!s || !filename || !*filename)
        return 0;

    time_t    curr_date = time(NULL);
    struct tm curr_date_localtime = {0};
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    localtime_s(&curr_date_localtime, &curr_date);
#else
    struct tm *p_localtime = localtime(&curr_date);
    if (!p_localtime) memcpy(&curr_date_localtime, p_localtime, sizeof (curr_date_localtime));
#endif

    curr_date_month = curr_date_localtime.tm_mon + 1;

    if (!filename)
        return 0;

    /* Skip "Misc" when not in dev mode. */

    if ((strcmp(filename, SET_MISC) == 0)
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
        && !config_cheat()
#endif
        ) return 0;

    int set_has_event = strcmp(filename, "set-valentine.txt") == 0 ||
                        strcmp(filename, "set-freeland.txt")  == 0 ||
                        strcmp(filename, "set-halloween.txt") == 0 ||
                        strcmp(filename, "set-christmas.txt") == 0;

#if NB_HAVE_PB_BOTH==1
    if (!set_has_event)
    {
#ifdef CONFIG_INCLUDES_ACCOUNT
        /* Add more level sets when products bought. */

        if ((strcmp(filename, "set-easy.txt") != 0 &&
            strcmp(filename, "set-medium.txt") != 0 &&
            strcmp(filename, "set-hard.txt") != 0 &&
            strcmp(filename, "set-mym.txt") != 0 &&
            strcmp(filename, "set-mym2.txt") != 0 &&
            strcmp(filename, "set-fwp.txt") != 0 &&
            strcmp(filename, "set-tones.txt") != 0 &&
            strcmp(filename, SET_MISC) != 0) &&
            (!account_get_d(ACCOUNT_PRODUCT_LEVELS) &&
             !server_policy_get_d(SERVER_POLICY_LEVELSET_ENABLED_CUSTOMSET)))
            return 0;
#else
        if ((strcmp(filename, "set-easy.txt") != 0 &&
            strcmp(filename, "set-medium.txt") != 0 &&
            strcmp(filename, "set-hard.txt") != 0 &&
            strcmp(filename, "set-mym.txt") != 0 &&
            strcmp(filename, "set-mym2.txt") != 0 &&
            strcmp(filename, "set-fwp.txt") != 0 &&
            strcmp(filename, "set-tones.txt") != 0 &&
            strcmp(filename, SET_MISC) != 0) &&
            !server_policy_get_d(SERVER_POLICY_LEVELSET_ENABLED_CUSTOMSET))
            return 0;
#endif
    }

    /* Limited offered game dependencies or region only */

    if (set_check_id(filename, "anime")    &&
        !package_superwaifu_game_installed() &&
        !config_cheat())
    {
        if (server_policy_get_d(SERVER_POLICY_EDITION) < 3 &&
            !glext_get_hatsune_miku())
            return 0;

        if (config_get_s(CONFIG_LANGUAGE) &&
            (strcmp(config_get_s(CONFIG_LANGUAGE), "ja") != 0 &&
             strcmp(config_get_s(CONFIG_LANGUAGE), "jp") != 0) &&
            !glext_get_hatsune_miku())
        {
#ifdef __EMSCRIPTEN__
            if (EM_ASM_INT({ return Pennyball.gamecore_geolocation_checkisjapan() || navigator.language.startsWith("ja") || navigator.language.startsWith("jp") ? 0 : 1; }))
#endif
                return 0;
        }
#ifdef __EMSCRIPTEN__
        else if (EM_ASM_INT({ return Pennyball.gamecore_geolocation_checkisjapan() || navigator.language.startsWith("ja") || navigator.language.startsWith("jp") ? 0 : 1; }))
            return 0;
#endif
    }

    /* Limited special offers only */

    if (set_check_id(filename, "valentine") &&
        curr_date_month != 2 &&
        !config_cheat()){
        log_errorf("Valentine is not available outside month February. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "freeland") &&
        curr_date_month != 5 &&
        !config_cheat()){
        log_errorf("Freeland is not available outside month May. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "halloween") &&
        curr_date_month != 10 &&
        !config_cheat()){
        log_errorf("Halloween is not available outside month October. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "christmas") &&
        curr_date_month != 12 &&
        !config_cheat()){
        log_errorf("Christmas is not available outside month December. (Current month: %d)\n", curr_date_month);
        return 0;
    }
#endif

    if (!(fin = fs_open_read(filename)))
    {
        log_errorf("Failure to load set file: %s / %s\n",
                   filename, fs_error());
        return 0;
    }

    memset(s, 0, sizeof (struct set));

    /* Set some same values in case the scores are missing. */

    score_init_hs(&s->time_score, 359999, 0);
    score_init_hs(&s->coin_score, 359999, 0);

#if NB_STEAM_API==1
    score_steam_init_hs(s->id, 1);
#endif

    SAFECPY(s->file, filename);

    if (fs_gets(buf, sizeof (buf), fin))
    {
        strip_spaces(buf);

        fs_seek(fin, 0, SEEK_SET);

        if (strcmp(buf, "version 2") == 0)
        {
            if (!set_load_v2(s, fin))
                goto set_load_fail;
        }
        else
        {
            if (!set_load_v1(s, fin))
                goto set_load_fail;
        }
    }
    else goto set_load_fail;

    if (!s->id)
        s->id = dupe_string(guess_set_id(s->file));

    if (!s->desc)
        s->desc = dupe_string("");

    s->user_scores  = concat_string("Scores/", s->id, ".txt", NULL);
    s->cheat_scores = concat_string("Scores/", s->id, "-cheat.txt", NULL);

    fs_close(fin);
    fin = NULL;

    return 1;

set_load_fail:
    log_errorf("Failure to load set file: %s / %s\n",
               filename, fs_error());

    fs_close(fin);
    fin = NULL;
    set_free(s);

    return 0;
}

static const char *guess_set_id(const char *path)
{
    const char *base = base_name_sans(path, ".txt");

    if (!base) return "IDNOTFOUND";

    if (str_starts_with(base, "set-"))
        base += 4;

    if (!*base) return "IDNOTFOUND";

    return base;
}

static int set_load(struct set *s, const char *filename)
{
    fs_file  fin;
    char     buf[16];
    int      curr_date_month = 0;

    if (!s || !filename || !*filename)
        return 0;

    time_t     curr_date = time(NULL);
    struct tm *curr_date_localtime = localtime(&curr_date);

    if (curr_date_localtime)
        curr_date_month = curr_date_localtime->tm_mon + 1;

    if (!filename)
        return 0;

    /* Skip "Misc" when not in dev mode. */

    if ((strcmp(filename, SET_MISC) == 0)
#if NB_STEAM_API==0 && NB_EOS_SDK==0 && DEVEL_BUILD && !defined(NDEBUG)
        && !config_cheat()
#endif
        ) return 0;

    int set_has_event = strcmp(filename, "set-valentine.txt") == 0 ||
                        strcmp(filename, "set-freeland.txt")  == 0 ||
                        strcmp(filename, "set-halloween.txt") == 0 ||
                        strcmp(filename, "set-christmas.txt") == 0;

#if NB_HAVE_PB_BOTH==1
    if (!set_has_event)
    {
#ifdef CONFIG_INCLUDES_ACCOUNT
        /* Add more level sets when products bought. */

        if ((strcmp(filename, "set-easy.txt") != 0 &&
            strcmp(filename, "set-medium.txt") != 0 &&
            strcmp(filename, "set-hard.txt") != 0 &&
            strcmp(filename, "set-mym.txt") != 0 &&
            strcmp(filename, "set-mym2.txt") != 0 &&
            strcmp(filename, "set-fwp.txt") != 0 &&
            strcmp(filename, "set-tones.txt") != 0 &&
            strcmp(filename, SET_MISC) != 0) &&
            (!account_get_d(ACCOUNT_PRODUCT_LEVELS) &&
             !server_policy_get_d(SERVER_POLICY_LEVELSET_ENABLED_CUSTOMSET)))
            return 0;
#else
        if ((strcmp(filename, "set-easy.txt") != 0 &&
            strcmp(filename, "set-medium.txt") != 0 &&
            strcmp(filename, "set-hard.txt") != 0 &&
            strcmp(filename, "set-mym.txt") != 0 &&
            strcmp(filename, "set-mym2.txt") != 0 &&
            strcmp(filename, "set-fwp.txt") != 0 &&
            strcmp(filename, "set-tones.txt") != 0 &&
            strcmp(filename, SET_MISC) != 0) &&
            !server_policy_get_d(SERVER_POLICY_LEVELSET_ENABLED_CUSTOMSET))
            return 0;
#endif
    }

    /* Limited offered game dependencies or region only */

    if (set_check_id(filename, "anime")    &&
        !package_superwaifu_game_installed() &&
        !config_cheat())
    {
        if (server_policy_get_d(SERVER_POLICY_EDITION) < 3 &&
            !glext_get_hatsune_miku())
            return 0;

        if (config_get_s(CONFIG_LANGUAGE) &&
            (strcmp(config_get_s(CONFIG_LANGUAGE), "ja") != 0 &&
             strcmp(config_get_s(CONFIG_LANGUAGE), "jp") != 0) &&
            !glext_get_hatsune_miku())
        {
#ifdef __EMSCRIPTEN__
            if (EM_ASM_INT({ return Pennyball.gamecore_geolocation_checkisjapan() || navigator.language.startsWith("ja") || navigator.language.startsWith("jp") ? 0 : 1; }))
#endif
                return 0;
        }
#ifdef __EMSCRIPTEN__
        else if (EM_ASM_INT({ return Pennyball.gamecore_geolocation_checkisjapan() || navigator.language.startsWith("ja") || navigator.language.startsWith("jp") ? 0 : 1; }))
            return 0;
#endif
    }

    /* Limited special offers only */

    if (set_check_id(filename, "valentine") &&
        curr_date_month != 2 &&
        !config_cheat()){
        log_errorf("Valentine is not available outside month February. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "freeland") &&
        curr_date_month != 5 &&
        !config_cheat()){
        log_errorf("Freeland is not available outside month May. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "halloween") &&
        curr_date_month != 10 &&
        !config_cheat()){
        log_errorf("Halloween is not available outside month October. (Current month: %d)\n", curr_date_month);
        return 0;
    }

    if (set_check_id(filename, "christmas") &&
        curr_date_month != 12 &&
        !config_cheat()){
        log_errorf("Christmas is not available outside month December. (Current month: %d)\n", curr_date_month);
        return 0;
    }
#endif

    if (!(fin = fs_open_read(filename)))
    {
        log_errorf("Failure to load set file: %s / %s\n",
                   filename, fs_error());
        return 0;
    }

    memset(s, 0, sizeof (struct set));

    /* Set some same values in case the scores are missing. */

    score_init_hs(&s->time_score, 359999, 0);
    score_init_hs(&s->coin_score, 359999, 0);

#if NB_STEAM_API==1
    score_steam_init_hs(s->id, 1);
#endif

    SAFECPY(s->file, filename);

    if (fs_gets(buf, sizeof (buf), fin))
    {
        strip_spaces(buf);

        fs_seek(fin, 0, SEEK_SET);

        if (strcmp(buf, "version 2") == 0)
        {
            if (!set_load_v2(s, fin))
                goto set_load_fail;
        }
        else
        {
            if (!set_load_v1(s, fin))
                goto set_load_fail;
        }
    }
    else goto set_load_fail;

    if (!s->id)
        s->id = dupe_string(guess_set_id(s->file));

    if (!s->desc)
        s->desc = dupe_string("");

    s->user_scores  = concat_string("Scores/", s->id, ".txt", NULL);
    s->cheat_scores = concat_string("Scores/", s->id, "-cheat.txt", NULL);

    fs_close(fin);
    fin = NULL;

    return 1;

set_load_fail:
    log_errorf("Failure to load set file: %s / %s\n",
               filename, fs_error());

    fs_close(fin);
    fin = NULL;
    set_free(s);

    return 0;
}

static void set_free(struct set *s)
{
    if (!s)
        return;

    free(s->name);
    free(s->desc);
    free(s->id);
    free(s->shot);

#if NB_HAVE_PB_BOTH==1
    s->balls_needed = 0;
    s->star = 0;
#endif

    s->name = NULL;
    s->desc = NULL;
    s->id   = NULL;
    s->shot = NULL;

    free(s->user_scores);
    free(s->cheat_scores);

    s->user_scores = NULL;
    s->cheat_scores = NULL;

    for (int i = 0; i < s->count; i++)
    {
        free(s->level_name_v[i]);
        s->level_name_v[i] = NULL;
    }

    memset(s, 0, sizeof (*s));
}

/*---------------------------------------------------------------------------*/

static int cmp_dir_items(const void *A, const void *B)
{
    const struct dir_item *a = A, *b = B;
    return strcmp(a->path, b->path);
}

static int set_is_loaded(const char *path)
{
    return (set_find(path) >= 0);
}

static int is_unseen_set(struct dir_item *item)
{
    return (str_starts_with(base_name(item->path), "set-") &&
            str_ends_with(item->path, ".txt") &&
            !set_is_loaded(item->path));
}

static int is_unseen_boost(struct dir_item *item)
{
    return (str_starts_with(base_name(item->path), "boost-") &&
            str_ends_with(item->path, ".txt") &&
            !set_is_loaded(item->path));
}

int set_init(int boost_active)
{
    fs_file fin;

    Array items;

    if (sets)
        set_quit();

    sets = array_new(sizeof (struct set));
    curr = 0;

    if (!sets)
        return 0;

    /*
     * First, load the sets listed in the set file, preserving order.
     */

    if ((fin = fs_open_read(boost_active == 1 ? BOOST_FILE : SET_FILE)))
    {
        char *name;

        while (read_line(&name, fin))
        {
            struct set *s = array_add(sets);

            if (s)
            {
                if (!set_load(s, name))
                    array_del(sets);
            }
            else
                log_errorf("Warning: Failed to allocate set slot for '%s'\n", name);

            // Save the filename even, if set wasn't loaded.

            if (bundled_count < ARRAYSIZE(bundled_filenames))
            {
                bundled_filenames[bundled_count++] = name;
            }
            else
            {
                log_printf("Warning: too many filenames in sets.txt\n");
                free(name);
                name = NULL;
            }
        }
        fs_close(fin);
        fin = NULL;
    }

    /*
     * Then, scan for any remaining set description files, and add
     * them after the first group in alphabetic order.
     */

    if ((items = fs_dir_scan("", (boost_active ? is_unseen_boost : is_unseen_set))))
    {
        array_sort(items, cmp_dir_items);

        for (int i = 0; i < array_len(items); i++)
        {
            struct set *s = array_add(sets);

            if (s)
            {
                if (!set_load(s, DIR_ITEM_GET(items, i)->path))
                    array_del(sets);
            }
            else
                log_errorf("Warning: Failed to allocate set slot for '%s'\n",
                           DIR_ITEM_GET(items, i)->path);
        }

        fs_dir_free(items);
    }

    return array_len(sets);
}

void set_quit(void)
{
    int i;

    if (sets)
    {
        int n = array_len(sets);

        for (i = 0; i < n; i++)
            set_free(array_get(sets, i));

        array_free(sets);
        sets = NULL;
    }

    for (i = 0; i < ARRAYSIZE(bundled_filenames); ++i)
        if (bundled_filenames[i])
        {
            free(bundled_filenames[i]);
            bundled_filenames[i] = NULL;
        }

    bundled_count = 0;
}

/*---------------------------------------------------------------------------*/


int set_exists(int i)
{
    return sets ? 0 <= i && i < array_len(sets) : 0;
}

const char *set_file(int i)
{
    return set_exists(i) ? SET_GET(sets, i)->file : NULL;
}

const char *set_id(int i)
{
    return set_exists(i) ? SET_GET(sets, i)->id : NULL;
}

const char *set_name(int i)
{
    return set_exists(i) ? _(SET_GET(sets, i)->name) : NULL;
}

const char *set_name_n(int i)
{
    return set_exists(i) ? N_(SET_GET(sets, i)->name) : NULL;
}

const char *set_desc(int i)
{
    return set_exists(i) ? _(SET_GET(sets, i)->desc) : NULL;
}

const char *set_shot(int i)
{
    return set_exists(i) ? SET_GET(sets, i)->shot : NULL;
}

#if NB_HAVE_PB_BOTH==1
int set_star(int i)
{
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (campaign_used()) return 0;
#endif

    return set_exists(i) ? SET_GET(sets, i)->star : 0;
}

int set_star_curr(int i)
{
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (campaign_used()) return 0;
#endif

    return set_exists(i) ? SET_GET(sets, i)->star_obtained : 0;
}

int set_star_gained(int i)
{
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (campaign_used()) return 0;
#endif

    return set_exists(i) ?
           SET_GET(sets, i)->star_prev < SET_GET(sets, i)->star_obtained : 0;
}

int set_balls_needed(int i)
{
    return set_exists(i) ?
           SET_GET(sets, i)->balls_needed : 0;
}
#endif

const struct score *set_score(int i, int s)
{
    if (set_exists(i))
    {
        if (s == SCORE_TIME) return &SET_GET(sets, i)->time_score;
        if (s == SCORE_COIN) return &SET_GET(sets, i)->coin_score;
    }
    return NULL;
}

int set_bundle_index(const char *filename)
{
    if (!(filename && *filename && filename[0]))
        return -1;

    for (int i = 0; i < bundled_count; ++i)
    {
        if (bundled_filenames[i] && *bundled_filenames[i] && bundled_filenames[i][0] &&
            strcmp(bundled_filenames[i], filename) == 0)
            return i;
    }

    return -1;
}

/*---------------------------------------------------------------------------*/

static void set_load_levels(void)
{
    int default_set_maxtimelimit_hard        = 0,
        default_set_maxtimelimit_medm        = 0,
        default_set_maxtimelimit_easy        = 0,
        default_set_maxtimelimit_limit       = 0,
        default_set_mincoinrequired_hard     = 0,
        default_set_mincoinrequired_medm     = 0,
        default_set_mincoinrequired_easy     = 0,
        default_set_mincoinrequired_required = 0;

    /*
     * Legacy roman numbers doesn't: I V X C D M
     * New roman numbers should work: Ⅰ Ⅱ Ⅲ Ⅳ Ⅴ Ⅵ Ⅶ Ⅷ Ⅸ Ⅹ Ⅺ Ⅻ Ⅼ Ⅽ Ⅾ Ⅿ
     */
    static const char *roman[] = {
        "",
        "I",   "II",   "III",   "IV",   "V",                /* 1 - 5   */
        "VI",  "VII",  "VIII",  "IX",   "X",                /* 6 - 10  */
        "XI",  "XII",  "XIII",  "XIV",  "XV",               /* 11 - 15 */
        "XVI", "XVII", "XVIII", "XIX",  "XX",               /* 16 - 20 */
        "XXI", "XXII", "XXIII", "XXIV", "XXV",              /* 21 - 25 */

        "XXVI",  "XXVII",  "XXVIII",  "XXIX",  "XXX",       /* 26 - 30 */
        "XXXI",  "XXXII",  "XXXIII",  "XXXIV", "XXXV",      /* 31 - 35 */
        "XXXVI", "XXXVII", "XXXVIII", "XIL",   "XL",        /* 36 - 40 */
        "XLI",   "XLII",   "XLIII",   "XLIV",  "XLV",       /* 41 - 45 */
        "XLVI",  "XLVII",  "XLVIII",  "IL",    "L",         /* 46 - 50 */

        "LI",   "LII",   "LIII",   "LIV",   "LV",           /* 51 - 55 */
        "LVI",  "LVII",  "LVIII",  "LIX",   "LX",           /* 56 - 60 */
        "LXI",  "LXII",  "LXIII",  "LXIV",  "LXV",          /* 61 - 65 */
        "LXVI", "LXVII", "LXVIII", "LXIX",  "LXX",          /* 66 - 70 */
        "LXXI", "LXXII", "LXXIII", "LXXIV", "LXXV",         /* 71 - 75 */

        "LXXVI",  "LXXVII",  "LXXVIII",  "LXXIX",  "LXXX",  /* 76 - 80  */
        "LXXXI",  "LXXXII",  "LXXXIII",  "LXXXIV", "LXXXV", /* 81 - 85  */
        "LXXXVI", "LXXXVII", "LXXXVIII", "LXXXIX", "XC",    /* 86 - 90  */
        "XCI",    "XCII",    "XCIII",    "XCIV",   "XCV",   /* 91 - 95  */
        "XCVI",   "XCVII",   "XCVIII",   "XCIX",   "C",     /* 96 - 100 */
    };

    struct set *s = SET_GET(sets, curr);
    int         regular = 1,
                bonus   = 1,
                master  = 1;

    int i;

    int  i_num_indiv_theme = 1;
    char tmp_bgm_path[MAXSTR];
    SAFECPY(tmp_bgm_path, "bgm/");

    /* Atomic Elbow tried to retreat! */
    int i_retreat = 0;

    for (i = 0; i < MAXLVL; i++)
        memset(&level_v[i], 0, sizeof (struct level));

    for (i = 0; i < s->count; i++)
    {
        struct level *l = &level_v[i - i_retreat];

        int lvl_was_offered = level_load(s->level_name_v[i], l);

        l->number       = i - i_retreat;
        l->is_locked    = (i - i_retreat) > 0 && lvl_was_offered;
        l->is_completed = 0;

        if (lvl_was_offered)
        {
            if (l->time > 0 && l->time <= 1000)
                log_errorf("%s: Time limit was compressed to 10 seconds or less! Current: %.2f s\n", s->level_name_v[i], l->time / 100.0f);

            if (strcmp(tmp_bgm_path, l->song) == 0)
                i_num_indiv_theme++;
            else {
                i_num_indiv_theme = 1;
                SAFECPY(tmp_bgm_path, l->song);
            }

            l->num_indiv_theme = i_num_indiv_theme;

            if (l->is_master)
            {
                if (master >= 595) {
                    SAFECPY(l->name, "M ♕♕♕");
                } else if (master >= 496) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M ♕♕ %d", master - 495);
                } else if (master >= 397) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M ♕ %d", master - 396);
                } else if (master >= 298) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M ✯✯✯ %d", master - 297);
                } else if (master >= 199) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M ✯✯ %d", master - 198);
                } else if (master >= 100) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M ✯ %d", master - 99);
                } else {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "M%d", master);
                }

                master++;
            }
            else if (l->is_bonus)
            {
                if (bonus >= 595) {
                    SAFECPY(l->name, "♕♕♕");
                } else if (regular >= 496) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "♕♕ %s", roman[bonus - 495]);
                } else if (regular >= 397) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "♕ %s", roman[bonus - 396]);
                } else if (bonus >= 298) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯✯✯ %s", roman[bonus - 297]);
                } else if (bonus >= 199) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯✯ %s", roman[bonus - 198]);
                } else if (bonus >= 100) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯ %s", roman[bonus - 99]);
                } else SAFECPY(l->name, roman[bonus]);

                bonus++;
            }
            else
            {
                if (regular >= 595) {
                    SAFECPY(l->name, "♕♕♕");
                } else if (regular >= 496) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "♕♕ %d", regular - 495);
                } else if (regular >= 397) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "♕ %d", regular - 396);
                } else if (regular >= 298) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯✯✯ %d", regular - 297);
                } else if (regular >= 199) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯✯ %d", regular - 198);
                } else if (regular >= 100) {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "✯ %d", regular - 99);
                } else {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                    sprintf_s(l->name, sizeof (l->name),
#else
                    sprintf(l->name,
#endif
                            "%d", regular);
                }

                regular++;
            }

            if (!l->is_bonus || l->is_master) {
                if (l->goal)
                    default_set_mincoinrequired_required += l->goal;

                if (l->time > 0 && default_set_maxtimelimit_limit <= 359999)
                    default_set_maxtimelimit_limit = MIN(default_set_maxtimelimit_limit + l->time, 359999);

                /* === BEST TIME MERGER === */

                default_set_maxtimelimit_hard += l->scores[SCORE_GOAL].timer[RANK_HARD];
                default_set_maxtimelimit_medm += l->scores[SCORE_GOAL].timer[RANK_MEDM];
                default_set_maxtimelimit_easy += l->scores[SCORE_GOAL].timer[RANK_EASY];

                /* === END BEST TIME MERGER === */

                /* === MOST COINS MERGER === */

                default_set_mincoinrequired_hard += l->scores[SCORE_COIN].coins[RANK_HARD];
                default_set_mincoinrequired_medm += l->scores[SCORE_COIN].coins[RANK_MEDM];
                default_set_mincoinrequired_easy += l->scores[SCORE_COIN].coins[RANK_EASY];

                /* === END MOST COINS MERGER === */
            }

            if ((i - i_retreat) - 1 >= 0)
                level_v[(i - i_retreat)].prev = &level_v[(i - i_retreat) - 1];

            if ((i - i_retreat) > 0)
                level_v[(i - i_retreat) - 1].next = l;
        }
        else
        {
            i_retreat++;
            memset(l->file, 0, sizeof (l->file));
            log_errorf("Could not load level file: %s / Retreated levels: %d\n", s->level_name_v[i], i_retreat);
        }
    }

    for (int r = 0; r < 3; r++) {
        const int fixed_timehs[] = { default_set_maxtimelimit_hard, default_set_maxtimelimit_medm, default_set_maxtimelimit_easy };
        const int fixed_coinhs[] = { default_set_mincoinrequired_hard, default_set_mincoinrequired_medm, default_set_mincoinrequired_easy };

        /* Most coins and Best Time built-in limitations. */

        if (s->coin_score.coins[r] < fixed_coinhs[r])
            s->coin_score.coins[r] = fixed_coinhs[r];
        if (s->coin_score.timer[r] > default_set_maxtimelimit_limit && default_set_maxtimelimit_limit > 0)
            s->coin_score.timer[r] = default_set_maxtimelimit_limit;
        if (s->time_score.coins[r] < default_set_mincoinrequired_required)
            s->time_score.coins[r] = default_set_mincoinrequired_required;
        if (s->time_score.timer[r] > fixed_timehs[r] && fixed_timehs[r] > 0)
            s->time_score.timer[r] = fixed_timehs[r];
    }
}

void set_goto(int i)
{
    curr = i;

#if ENABLE_MOON_TASKLOADER==0
    set_load_levels();
    set_load_hs();
#endif
}

void set_scan_level_files(void)
{
#if ENABLE_MOON_TASKLOADER!=0
    set_load_levels();
    set_load_hs();
#endif
}

int set_find(const char *file)
{
    if (sets)
        for (int i = 0, n = array_len(sets); i < n; ++i)
            if (strcmp(SET_GET(sets, i)->file, file) == 0)
                return i;

    return -1;
}

/*
 * Find a level in the set given a SOL/SOLX basename.
 */
struct level *set_find_level(const char *basename)
{
    if (sets && curr_set() < array_len(sets))
    {
        struct set *s = SET_GET(sets, curr_set());

        for (int i = 0; i < s->count; ++i)
        {
            if (strcmp(basename, base_name(level_v[i].file)) == 0)
                return &level_v[i];
        }
    }

    return NULL;
}

int curr_set(void)
{
    return curr;
}

struct level *get_level(int i)
{
    return (i >= 0 && i < SET_GET(sets, curr)->count) ?
           (level_v[i].file[0] ? &level_v[i] : NULL) : NULL;
}

/*---------------------------------------------------------------------------*/

#if NB_HAVE_PB_BOTH==1
int set_star_update(int completed)
{
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (campaign_used()) return 0;
#endif

    struct set *s = SET_GET(sets, curr);

    s->star_prev = s->star_obtained;

    if (s->star == s->star_obtained) return 0;

    s->star_obtained = completed ? s->star : 0;

    return completed;
}
#endif

int set_score_update(int timer, int coins, int *score_rank, int *times_rank)
{
#ifdef LEVELGROUPS_INCLUDES_CAMPAIGN
    if (campaign_used()) return 0;
#endif

    struct set *s = SET_GET(sets, curr);
    const char *player = config_get_s(CONFIG_PLAYER);

    score_coin_insert(&s->coin_score, score_rank, player, timer, coins);

#if NB_HAVE_PB_BOTH==1
    if (curr_flawless_runs())
#endif
        score_time_insert(&s->time_score, times_rank, player, timer, coins);

    return (score_rank && *score_rank < RANK_LAST) ||
           (times_rank && *times_rank < RANK_LAST) ? 1 : 0;
}

void set_rename_player(int score_rank, int times_rank, const char *player)
{
    struct set *s = SET_GET(sets, curr);

    SAFECPY(s->coin_score.player[score_rank], player);
    SAFECPY(s->time_score.player[times_rank], player);
}

/*---------------------------------------------------------------------------*/

void level_snap(int i, const char *path)
{
#ifndef NDEBUG
    char *filename;

    /* Convert the level name to a PNG filename. */

    filename = concat_string(path,
                             "/",
                             base_name_sans(level_v[i].file, ".sol"),
                             ".png",
                             NULL);

    /* Initialize the game for a snapshot. */

    if (game_client_init(level_v[i].file))
    {
        /* HACK: Can avoid placing balls before screenshots. */

        game_client_toggle_show_balls(0);

        union cmd cmd = { CMD_GOAL_OPEN };
        game_proxy_enq(&cmd);
        game_client_sync(NULL);

        /* Render the level and grab the screen. */

        video_clear();

        game_client_fly(1.0f);
        game_kill_fade();
        game_disable_fade(1);
        game_client_draw(POSE_LEVEL, 0);
        video_snap(filename);
        video_swap();
    }

    free(filename);
    filename = NULL;
#endif
}

#if !defined(NDEBUG) && !ENABLE_OPENGLES && !defined(__EMSCRIPTEN__)
int level_snap_offscreen(int i, const char *path, struct fbo *snap_fbo)
{
    char *filename;
    int success = 0;

    if (!snap_fbo || !snap_fbo->framebuffer)
    {
        level_snap(i, path);

        filename = concat_string(path,
                                 "/",
                                 str_ends_with(level_v[i].file, ".solx") ? base_name_sans(level_v[i].file, ".solx") : base_name_sans(level_v[i].file, ".sol"),
                                 ".png",
                                 NULL);

        if (game_client_init(level_v[i].file))
        {
            union cmd cmd;
            int saved_dw, saved_dh;
            unsigned char *pixels;

            cmd.type = CMD_GOAL_OPEN;
            game_proxy_enq(&cmd);
            game_client_sync(NULL);

            game_client_fly(1.0f);
            game_kill_fade();

            /* Bind offscreen framebuffer. */

            glBindFramebuffer_(GL_FRAMEBUFFER, snap_fbo->framebuffer);
            glViewport(0, 0, snap_fbo->width, snap_fbo->height);

            /* Temporarily override device dimensions for 4:3 perspective. */

            saved_dw = video.device_w;
            saved_dh = video.device_h;
            video.device_w = snap_fbo->height * 4 / 3;
            video.device_h = snap_fbo->height;

            video_clear();
            game_client_draw(POSE_LEVEL, 0);

            /* Read back pixels. */

            if ((pixels = (unsigned char *) malloc(snap_fbo->width * snap_fbo->height * 4)))
            {
                int out_w = snap_fbo->width;
                int out_h = snap_fbo->height;
                unsigned char *out = pixels;

                glReadPixels(0, 0, snap_fbo->width, snap_fbo->height,
                             GL_RGBA, GL_UNSIGNED_BYTE, pixels);

                int factor = snap_fbo->width / 512;

                if (factor > 1)
                {
                    void *scaled = image_scale(pixels, snap_fbo->width, snap_fbo->height,
                                               4, &out_w, &out_h, 1);

                    if (scaled)
                        out = (unsigned char *) scaled;
                }

                success = image_save_png(filename, out, out_w, out_h);

                if (out != pixels)
                    free(out);

                free(pixels);
                pixels = NULL;
            }

            /* Restore viewport and device dimensions. */

            video.device_w = saved_dw;
            video.device_h = saved_dh;

            glBindFramebuffer_(GL_FRAMEBUFFER, 0);
        }
    }

    free(filename);
    filename = NULL;
    return success;
}
#endif

void set_cheat(void)
{
    for (int i = 0; i < SET_GET(sets, curr)->count; i++)
    {
        level_v[i].is_locked    = 0;
        level_v[i].is_completed = 1;
    }
}

void set_detect_bonus_product(void)
{
    for (int i = 0; i < SET_GET(sets, curr)->count; i++)
        if (level_v[i].is_bonus) {
            level_v[i].is_locked    = 0;
            level_v[i].is_completed = 0;
        }
}

/*---------------------------------------------------------------------------*/
