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

#ifndef DIR_H
#define DIR_H

#include <time.h>

#include "array.h"
#include "list.h"

struct dir_item
{
    char *path;
    time_t mtime;
    void *data;
};

struct dir_item *dir_item_new(void);
void dir_item_free(struct dir_item **);

/*
 * A minor convenience for quick member access, as in "DIR_ITEM_GET(a,
 * i)->member".  Most of the time this macro is not what you want to
 * use.
 */
#define DIR_ITEM_GET(a, i) ((struct dir_item *) array_get((a), (i)))

Array dir_scan(const char *,
               int  (*filter)    (struct dir_item *),
               List (*list_files)(const char *),
               void (*free_files)(List));
void  dir_free(Array);

List dir_list_files(const char *);
void dir_list_free (List);

int dir_exists(const char *);

#if _WIN32 && _MSC_VER
/*
 * 1 - 0: Directory created
 * 0 - 1: Directory already exists
 * 0 - 0 or 1 - 1: Undetermined
 */

#define NOMINMAX
#include <Windows.h>
#define dir_make(path) \
    !(CreateDirectoryA(path, 0) != 0 || GetLastError() == ERROR_ALREADY_EXISTS)
#elif _WIN32 && __MINGW32__
#include <direct.h>
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#define dir_make(path) _mkdir(path)
#else
#define dir_make(path) 0
#endif
/*#elif defined(__EMSCRIPTEN__)
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#define dir_make(path) EM_ASM({ Neverball.mkdir_p(UTF8ToString($0)); }, path)
#else
#define dir_make(path) 0
#endif*/
#else
#include <sys/stat.h>
#if !defined(__NDS__) && !defined(__3DS__) && \
    !defined(__GAMECUBE__) && !defined(__WII__) && !defined(__WIIU__) && \
    !defined(__SWITCH__)
#define dir_make(path) mkdir(path, 0777)
#else
#define dir_make(path) 0
#endif
#endif

#endif
