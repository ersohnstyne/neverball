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

#ifndef COMMON_H
#define COMMON_H

#if _WIN32
#define _CRT_NB_STRFMT_DEPRECATED(_Type, _Params, _Func, _Replaces) \
    __declspec(deprecated(                                        \
        "This function or variable has been superseded by "       \
        "newer string formats functionality. Consider "           \
        "using " #_Replaces " instead."                           \
    )) _Type _Func _Params
#else
#define _CRT_NB_STRFMT_DEPRECATED(_Type, _Params, _Func, _Replaces) \
    _Type _Func _Params                                           \
    __attribute__ ((deprecated(                                   \
        "This function or variable has been superseded by "       \
        "newer string formats functionality. Consider "           \
        "using " #_Replaces " instead."                           \
    )))
#endif

#if _MSC_VER
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "fs.h"

/* Neverball Security Code Compilations */

#ifndef NB_HAVE_PB_BOTH
/*
 * Edit it via the project's properties and set this to either 1 or 0,
 * if you're member of PB+NB.
 *
 *     0 = Neverball only
 *     1 = Pennyball + Neverball
 *
 * If you're not sure, request it's developer to activate!
 */
#define NB_HAVE_PB_BOTH -1
#endif

#if NB_HAVE_PB_BOTH!=0 && NB_HAVE_PB_BOTH!=1
#error Security compilation error: NB_HAVE_PB_BOTH must be set with \
       either 1 or 0 inside the properties in MSVC project!
#endif

/* Neverball Platform API */

#define NEVERBALL_PC_FAMILY_API          0
#define NEVERBALL_XBOX_FAMILY_API        1
#define NEVERBALL_XBOX_360_FAMILY_API    2
#define NEVERBALL_PS_FAMILY_API          3
#define NEVERBALL_STEAMDECK_FAMILY_API   4
#define NEVERBALL_SWITCH_FAMILY_API      5
#define NEVERBALL_HANDSET_FAMILY_API     6
#define NEVERBALL_WII_FAMILY_API         7
#define NEVERBALL_WIIU_FAMILY_API        8
#define NEVERBALL_ENERGIZELAB_FAMILY_API 9

/* Random stuff. */

#ifndef MAX_STR_BLOCKREASON
#define MAX_STR_BLOCKREASON 256
#endif
#ifndef MAXSTR
#define MAXSTR MAX_STR_BLOCKREASON
#endif

#if defined(__GNUC__)
#define NULL_TERMINATED __attribute__ ((__sentinel__))
#else
#define NULL_TERMINATED
#endif

/* Math. */

#ifndef MIN
#ifdef __min
#define MIN __min
#else
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#endif

#ifndef MAX
#ifdef __max
#define MAX __max
#else
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#endif

#ifdef min
#pragma message(__FILE__ "("_CRT_STRINGIZE(__LINE__)")" ": " \
                "min: Preprocessor definitions found! Replacing to parameter defines!")
#undef min
#endif
#ifdef max
#pragma message(__FILE__ "("_CRT_STRINGIZE(__LINE__)")" ": " \
                "max: Preprocessor definitions found! Replacing to parameter defines!")
#undef max
#endif

#ifndef CLAMP
#define CLAMP(min, val, max) MIN(MAX((min), (val)), (max))
#endif

#ifndef SIGN
#define SIGN(n) ((n) < 0 ? -1 : ((n) ? +1 : 0))
#endif
#ifndef ROUND
#define ROUND(f) ((int) ((f) + 0.5f * SIGN(f)))
#endif

#define TIME_TO_MS(t) ROUND((t) * 1000)
#define MS_TO_TIME(m) ((m) * 0.001f)

int rand_between(int low, int high);

/* Arrays and strings. */

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof (a) / sizeof ((a)[0]))
#endif

#ifndef MAXSTRLEN
#define MAXSTRLEN(a) (sizeof (a) - 1)
#endif

#if UNICODE
/**
 * Copy a wstring SRC into a zero-terminated fixed-size array of char DST.
 */
#define WSAFECPY(dst, src) do { \
    size_t _len = wcslen(src); \
    size_t _max = MIN(sizeof (dst) - 1, _len); \
    memcpy((dst), (src), _max); \
    (dst)[_max] = 0; \
} while (0)

/**
 * Append a wstring SRC to a zero-terminated fixed-size array of char DST.
 */
#define WSAFECAT(dst, src) do { \
    size_t _len = wcslen(dst); \
    size_t _max = MIN(sizeof (dst) - 1u - _len, wcslen(src)); \
    memcpy((dst) + _len, (src), _max); \
    (dst)[_len + _max] = 0; \
} while (0)
#endif

#if UNICODE
wchar_t *wcsip_newline(wchar_t *);
wchar_t *wcsip_spaces(wchar_t *);
#if _MSC_VER && !_NONSTDC
#define dupe_wstring _wcsdup
#else
wchar_t *dupe_wstring(const wchar_t *);
#endif
#endif

#if UNICODE
#ifdef wcsdup
#pragma message(__FILE__ "("_CRT_STRINGIZE(__LINE__)")" ": " \
                "wcsdup: Preprocessor or Posix definitions found! Replacing to dupe_wstring!")
#undef wcsdup
#endif
#if _MSC_VER && !_NONSTDC
#define wcsdup _wcsdup
#else
#define wcsdup dupe_wstring
#endif
#endif

#if UNICODE
#define wcs_starts_with(s, h) \
    (wcsncmp((s), (h), wcslen(h)) == 0)
#define wcs_ends_with(s, t) \
    ((wcslen(s) >= wcslen(t)) && wcscmp((s) + wcslen(s) - wcslen(t), (t)) == 0)
#endif

/**
 * Copy a string SRC into a zero-terminated fixed-size array of char DST.
 */
#define SAFECPY(dst, src) do { \
    size_t _len = strlen(src); \
    size_t _max = MIN(sizeof (dst) - 1, _len); \
    memcpy((dst), (src), _max); \
    (dst)[_max] = 0; \
} while (0)

/**
 * Append a string SRC to a zero-terminated fixed-size array of char DST.
 */
#define SAFECAT(dst, src) do { \
    size_t _len = strlen(dst); \
    size_t _max = MIN(sizeof (dst) - 1u - _len, strlen(src)); \
    memcpy((dst) + _len, (src), _max); \
    (dst)[_len + _max] = 0; \
} while (0)

int   read_line(char **, fs_file);
char *strip_newline(char *);
char *strip_spaces(char *);
#if _MSC_VER && !_NONSTDC
#define dupe_string _strdup
#else
char *dupe_string(const char *);
#endif
char *concat_string(const char *first, ...) NULL_TERMINATED;

#ifdef strdup
#pragma message(__FILE__ "(" _CRT_STRINGIZE(__LINE__) "): " \
                "strdup: Preprocessor or Posix definitions found! Replacing to dupe_string!")
#undef strdup
#endif
#if _MSC_VER && !_NONSTDC
#define strdup _strdup
#else
#define strdup dupe_string
#endif
#define str_starts_with(s, h) \
    (strncmp((s), (h), strlen(h)) == 0)
#define str_ends_with(s, t) \
    ((strlen(s) >= strlen(t)) && strcmp((s) + strlen(s) - strlen(t), (t)) == 0)

/*
 * Declaring vsnprintf with the C99 signature, even though we're
 * claiming to be ANSI C. This is probably bad but is not known to not
 * work.
 */
/*#ifndef __APPLE__
extern int vsnprintf(char *, size_t, const char *, va_list);
#endif*/

/* Time. */

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
/**
 * HACK: Optimized function for Windows 11 26H2
 */
#define DATE_TO_STR_V3(_out_str, _pTime) \
    do { \
        struct tm _output_tm; \
        localtime_s(&_output_tm, _pTime); \
        asctime_s(_out_str, sizeof (_out_str), &_output_tm); \
    } while (0)
#define DATE_TO_STR_V2(_out_str, _pTime) \
    do { \
        struct tm _output_tm; \
        localtime_s(&_output_tm, _pTime); \
        strftime(_out_str, sizeof (_out_str), "%d.%m.%Y %H:%M:%S", &_output_tm); \
    } while (0)
#else
#if _WIN32
/**
 * HACK: Optimized function for Windows 11 26H2
 */
#define DATE_TO_STR_V3(_out_str, _pTime) \
    do { \
        struct tm _output_tm; \
        localtime_s(&_output_tm, _pTime); \
        asctime_s(_out_str, sizeof (_out_str), &_output_tm); \
    } while (0)
#endif
#define DATE_TO_STR_V2(_out_str, _pTime) \
    strftime(_out_str, sizeof (_out_str), "%d.%m.%Y %H:%M:%S", localtime(_pTime))
#endif

time_t make_time_from_utc(struct tm *);
<<<<<<< HEAD

#if _WIN32
_CRT_NB_STRFMT_DEPRECATED(const char *, (time_t, const char *), date_to_str, DATE_TO_STR_V2);
#else
const char *date_to_str(time_t, const char *);
#endif
=======
const char *date_to_str(time_t, const char *);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73

/* Files. */

int  file_exists(const char *);
int  file_rename(const char *, const char *);
int  file_size(const char *path);
void file_copy(FILE *fin, FILE *fout);

time_t file_mtime(const char *path);

/* Paths. */

int path_is_sep(int);
int path_is_abs(const char *);

char *path_join(const char *, const char *);
char *path_normalize(char *);

const char *path_last_sep(const char *);
const char *path_next_sep(const char *);

const char *base_name(const char *name);
const char *base_name_sans(const char *name, const char *suffix);
const char *dir_name(const char *name);

/* Environment */

int set_env_var(const char *, const char *);

#endif
