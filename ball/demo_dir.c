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

#include <stdio.h>
#include <stdlib.h>

#include "array.h"
#include "common.h"
#include "demo.h"
#include "demo_dir.h"
#include "fs.h"
#include "config.h"

#if _DEBUG && _MSC_VER
#ifndef _CRTDBG_MAP_ALLOC
#pragma message(__FILE__": Missing _CRT_MAP_ALLOC, recreate: _CRTDBG_MAP_ALLOC + crtdbg.h")
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif
#endif

/*---------------------------------------------------------------------------*/

static void free_item(struct dir_item *item)
{
    if (item->data)
    {
        demo_free(item->data);

        free(item->data);
        item->data = NULL;
    }
}

static void load_item(struct dir_item *item)
{
    if (!item->data)
    {
        struct demo *d;

        if ((d = (struct demo *) malloc(sizeof (*d))))
        {
            if (demo_load(d, item->path))
                item->data = d;
            else
            {
                free(d);
                d = NULL;
            }
        }
    }
}

static int scan_item(struct dir_item *item)
{
#if (_WIN32 && _MSC_VER)
    /* Windows 11 Exclusive! */
    return
        /* Audio Visual Interleave */
        str_ends_with(item->path, ".avi") ||

        /* MP4 Video file */
        str_ends_with(item->path, ".mp4")  ||
        str_ends_with(item->path, ".m4v")  ||
        str_ends_with(item->path, ".mp4v") ||
        str_ends_with(item->path, ".3g2")  ||
        str_ends_with(item->path, ".3gp2") ||
        str_ends_with(item->path, ".3gp")  ||
        str_ends_with(item->path, ".3gpp") ||

        /* QuickTime Movie file */
        str_ends_with(item->path, ".mov") ||

        /* WEBM */
        str_ends_with(item->path, ".webm") ||

        /* WGCL Replay Files */
        str_ends_with(item->path,
                      str_ends_with(item->path, ".nbrx") ?
                      ".nbrx" : ".nbr");
#else
    return str_ends_with(item->path,
                         str_ends_with(item->path, ".nbrx") ?
                         ".nbrx" : ".nbr");
#endif
}

static int cmp_items_by_mtime(const void *A, const void *B)
{
    const struct dir_item *a = A, *b = B;

    if (strcmp(base_name_sans(a->path, ".nbr"), USER_REPLAY_FILE) == 0)
        return -1;
    if (strcmp(base_name_sans(b->path, ".nbr"), USER_REPLAY_FILE) == 0)
        return +1;

    return b->mtime - a->mtime;
}

static int cmp_items_by_path(const void *A, const void *B)
{
    const struct dir_item *a = A, *b = B;

    /* Replay filename: Last.nbr / Last.nbrx */
    if (strcmp(base_name_sans(a->path,
                              str_ends_with(a->path, ".nbrx") ?
                              ".nbrx" : ".nbr"),
               USER_REPLAY_FILE) == 0)
        return -1;
    if (strcmp(base_name_sans(b->path,
                              str_ends_with(b->path, ".nbrx") ?
                              ".nbrx" : ".nbr"),
               USER_REPLAY_FILE) == 0)
        return +1;

    return strcmp(a->path, b->path);
}

/*---------------------------------------------------------------------------*/

Array demo_dir_scan(void)
{
    Array items;

    if ((items = fs_dir_scan("Replays", scan_item)))
        demo_dir_sort(items, config_get_d(CONFIG_REPLAY_ORDER_BY));

    return items;
}

void demo_dir_sort(Array items, int order_by)
{
    if (order_by == 1)
<<<<<<< HEAD
        array_sort(items, cmp_items_by_mtime);
    else
        array_sort(items, cmp_items_by_path);
=======
        array_sort(items, cmp_items_by_path);
    else
        array_sort(items, cmp_items_by_mtime);
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
}

void demo_dir_load(Array items, int lo, int hi)
{
    for (int i = CLAMP(0, lo, array_len(items)); i <= CLAMP(lo, hi, array_len(items) - 1); i++)
        load_item(array_get(items, i));
}

void demo_dir_free(Array items)
{
    if (!items) return;

    for (int i = 0; i < array_len(items); i++)
        free_item(array_get(items, i));

    dir_free(items);
}

/*---------------------------------------------------------------------------*/
