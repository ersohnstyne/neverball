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

#if _WIN32
#define NOMINMAX
#include <Windows.h> /* FindClose(), FindFirstFile(), FindNextFile() */
#else
#include <dirent.h> /* opendir(), readdir(), closedir() */
#endif

#include <string.h>
#include <stdlib.h>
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

#include <sys/stat.h>

#include "dir.h"
#include "common.h"
#include "strbuf/joinstr.h"
#include "log.h"

/*
 * HACK: Thank god using FindFirstFileA by Microsoft Elite Developers!
 * On Unix and linux, or using MinGW, include headers will be used as: dirent.h
 * - Ersohn Styne
 */

<<<<<<< HEAD
#if ENABLE_OPENDRIVEAPI!=0
/*
 * https://gitea.stynegame.de/StyneGameHamburg/opendrivepi
 */
#include <opendriveapi.h>
#elif _WIN32
#if !defined(_MSC_VER)
#error Security compilation error: This was already done with FindClose, \
       FindFirstFileA, FindNextFile and GetFileAttributesA or using OpenDriveAPI. \
       Install Visual Studio 2026 Community or later version to build it there. \
       Or download the OpenDriveAPI project: \
       https://gitea.stynegame.de/StyneGameHamburg/opendrivepi
#else
#pragma message(__FILE__ ": Using code compilation: Microsoft Visual Studio")
#endif
#else
#pragma message(__FILE__ ": Using code compilation: GCC + G++")
#endif

struct dir_item *dir_item_new(void)
{
    return calloc(1, sizeof (struct dir_item));
}

void dir_item_free(struct dir_item **item_ptr)
{
    if (item_ptr && *item_ptr)
    {
        struct dir_item *item = (struct dir_item *) *item_ptr;

        if (item->path)
        {
            // That's a bug.
            log_printf("Potential leak: freeing a dir item with a path\n");
        }

        if (item->data)
        {
            // That's also a bug.
            log_printf("Potential leak: freeing a dir item with data\n");
        }

        free(item);
        item = NULL;

        *item_ptr = NULL;
    }
}

/*
=======
struct dir_item *dir_item_new(void)
{
    return calloc(1, sizeof (struct dir_item));
}

void dir_item_free(struct dir_item **item_ptr)
{
    if (item_ptr && *item_ptr)
    {
        struct dir_item *item = *item_ptr;
        
        if (item->path)
        {
            // That's a bug.
            log_printf("Potential leak: freeing a dir item with a path\n");
        }

        if (item->data)
        {
            // That's also a bug.
            log_printf("Potential leak: freeing a dir item with data\n");
        }

        free(item);
        item = NULL;

        *item_ptr = NULL;
    }
}

/*
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
 * Enumerate files in a system directory. Returns a List of allocated dir_items.
 */
List dir_list_files(const char *path)
{
<<<<<<< HEAD
=======
    DIR *dir;
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
    List list = NULL;

#if ENABLE_OPENDRIVEAPI!=0
    OpenDriveAPI_PDIR          dir;
    struct OpenDriveAPI_DirEnt ent;

    if ((dir = opendriveapi_opendir(path, &ent)))
    {
        while ((opendriveapi_readdir(dir, &ent)) != 0)
        {
            char *name;

            if (strcmp(ent.dir_ent_d_name, ".") == 0 || strcmp(ent.dir_ent_d_name, "..") == 0)
                continue;

            struct dir_item *item = dir_item_new();

            if (!item)
                continue;

            item->path = strdup(ent.dir_ent_d_name);

            if (!item->path)
            {
                log_errorf("dir_list_files: strdup failure\n");
                dir_item_free(&item);
                continue;
            }

            STRBUF full = joinstr_3(path, "/", ent.dir_ent_d_name);

            item->mtime = file_mtime(CSTR(full));

            if (!list_push(&list, item))
            {
                free(item->path);
                item->path = NULL;

                dir_item_free(&item);
            }
        }

        opendriveapi_closedir(dir);
    }
#elif _WIN32 && _MSC_VER
    char out_path[MAXSTR];
    sprintf_s(out_path, sizeof (out_path), "%s\\*", path);

    WIN32_FIND_DATAA find_data;
    HANDLE hFind;

    if ((hFind = FindFirstFileA(out_path, &find_data)) != INVALID_HANDLE_VALUE)
    {
        do {
            /* vvv BEFORE REPLACE vvv */

            /*char *name;

            if (strcmp(find_data.cFileName, ".")  == 0 ||
                strcmp(find_data.cFileName, "..") == 0)
                continue;

            struct stat _buf;
            char tmp_real[256];

            sprintf_s(tmp_real, sizeof (tmp_real), "%s\\%s", path, find_data.cFileName);

            if (!(name = strdup(find_data.cFileName)))
                continue;

            if (stat(tmp_real, &_buf) == 0)
                if (!list_push(&list, name))
                    free(name);*/

            /* ^^^ BEFORE REPLACE ^^^ */

            /* vvv AFTER REPLACE vvv */

            if (strcmp(find_data.cFileName, ".") == 0 || strcmp(find_data.cFileName, "..") == 0)
                continue;

            if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                continue;

            struct dir_item *item = dir_item_new();

            if (!item)
                continue;

            item->path = strdup(find_data.cFileName);

            if (!item->path)
            {
                log_errorf("dir_list_files: strdup failure\n");
                dir_item_free(&item);
                continue;
            }

            STRBUF full = joinstr_3(path, "\\", find_data.cFileName);

            item->mtime = file_mtime(CSTR(full));

            if (!list_push(&list, item))
            {
                free(item->path);
                item->path = NULL;

                dir_item_free(&item);
            }

            /* ^^^ AFTER REPLACE ^^^ */
        }
        while (FindNextFileA(hFind, &find_data));

        FindClose(hFind);
        hFind = 0;
    }
#ifndef NDEBUG
    else log_errorf("Win32 C++: Invalid handle!: %s\\*\n", path);
#endif
#else
    DIR *dir;
    if ((dir = opendir(path)))
    {
        struct dirent *ent;

        while ((ent = readdir(dir)))
        {
<<<<<<< HEAD
            /* vvv BEFORE REPLACE vvv */

            /*char *name;

=======
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
                continue;

            struct dir_item *item = dir_item_new();

            if (!item)
                continue;

<<<<<<< HEAD
            if (!list_push(&list, name))
                free(name);*/

            /* ^^^ BEFORE REPLACE ^^^ */

            /* vvv AFTER REPLACE vvv */
            
            struct dir_item *item = dir_item_new();

            if (!item)
                continue;

=======
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
            item->path = strdup(ent->d_name);

            if (!item->path)
            {
<<<<<<< HEAD
                log_errorf("dir_list_files: strdup failure\n");
=======
                log_printf("dir_list_files: strdup failure\n");
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
                dir_item_free(&item);
                continue;
            }

<<<<<<< HEAD
            STRBUF full = joinstr_3(path, "\\", ent->d_name);
=======
            STRBUF full = joinstr_3(path, "/", ent->d_name);
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57

            item->mtime = file_mtime(CSTR(full));

            if (!list_push(&list, item))
            {
                free(item->path);
                item->path = NULL;

                dir_item_free(&item);
            }
<<<<<<< HEAD

            /* ^^^ AFTER REPLACE ^^^ */
=======
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
        }

        closedir(dir);
    }
#endif

    return list;
}

/*
 * Free the allocated filenames and the List cells.
 */
void dir_list_free(List list)
{
    while (list)
    {
<<<<<<< HEAD
        /* vvv BEFORE REPLACE vvv */

        /*free(list->data);
        list->data = NULL;
        list = list_rest(list);*/

        /* ^^^ BEFORE REPLACE ^^^ */

        /* vvv AFTER REPLACE vvv */

=======
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
        if (list->data)
        {
            struct dir_item *item = list->data;

            free(item->path);
            item->path = NULL;

            dir_item_free(&item);

            list->data = NULL;
        }

        list = list_rest(list);
<<<<<<< HEAD

        /* ^^^ AFTER REPLACE ^^^ */
=======
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
    }
}

/*
 * Add a struct dir_item to the given Array.
 */
static struct dir_item *add_item(Array items, const char *dir, struct dir_item *i_item)
{
    struct dir_item *o_item;

    if (!items || !i_item)
        return NULL;

    o_item = array_add(items);

    if (!o_item)
        return NULL;

<<<<<<< HEAD
    o_item->path = path_join(dir && *dir ? dir : "", i_item->path);
=======
    o_item->path = path_join(dir ? dir : "", i_item->path);
>>>>>>> 88da5e547fd360d6e8bad7aecbd2eb3906dfba57
    o_item->mtime = i_item->mtime;
    o_item->data = NULL;

    return o_item;
}

/*
 * Remove a struct dir_item from the given array.
 */
static void del_item(Array items)
{
    struct dir_item *item;

    if (!items || array_len(items) <= 0)
        return;

    item = array_get(items, array_len(items) - 1);

    if (item)
    {
        if (item->path)
        {
            free((void *) item->path);
            item->path = NULL;
        }
        item->data = NULL;
    }

    array_del(items);
}

/*
 * Enumerate files in a directory. Returns an Array of struct dir_item.
 *
 * By passing `list_files`, an arbitrary list may be turned into an Array
 * of struct dir_item. By passing `filter`, any struct dir_item may be
 * excluded from the final Array.
 */
Array dir_scan(const char *path,
               int  (*filter)    (struct dir_item *),
               List (*list_files)(const char *),
               void (*free_files)(List))
{
    List files, file;
    Array items = NULL;

#ifndef NDEBUG
    assert((list_files && free_files) || (!list_files && !free_files));
#endif

    if (!list_files) list_files = dir_list_files;
    if (!free_files) free_files = dir_list_free;

    items = array_new(sizeof (struct dir_item));

    if (items && (files = list_files(path)))
    {
        for (file = files; file; file = file->next)
        {
            struct dir_item *item;

            item = add_item(items, path, file->data);

            if (item)
            {
                if (filter && !filter(item))
                    del_item(items);
            }
        }

        free_files(files);
    }

    return items;
}

/*
 * Free the Array of struct dir_item.
 */
void dir_free(Array items)
{
    if (!items)
        return;

    while (array_len(items))
        del_item(items);

    array_free(items);
}

/*
 * Test existence of a system directory.
 */
int dir_exists(const char *path)
{
#if ENABLE_OPENDRIVEAPI!=0
    return opendriveapi_dir_exists(path);
#else
#if _WIN32 && _MSC_VER
    DWORD file_attr = GetFileAttributesA(path);

    if (file_attr & FILE_ATTRIBUTE_OFFLINE             ||
        file_attr & FILE_ATTRIBUTE_NOT_CONTENT_INDEXED ||
        file_attr & FILE_ATTRIBUTE_NO_SCRUB_DATA)
        return 0;

    return file_attr & FILE_ATTRIBUTE_DIRECTORY ? 1 : 0;
#else
    DIR *dir;

    if ((dir = opendir(path)))
    {
        closedir(dir);
        return 1;
    }
    return 0;
#endif
#endif
}
