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

#include "log.h"
#include "common.h"
#ifndef VERSION
#include "version.h"
#endif
#include "fs.h"

#if _DEBUG && _MSC_VER
#ifndef _CRTDBG_MAP_ALLOC
#pragma message(__FILE__": Missing _CRT_MAP_ALLOC, recreate: _CRTDBG_MAP_ALLOC + crtdbg.h")
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif
#endif

static char    log_header[MAXSTR];
static fs_file log_fp;

#if NB_EOS_SDK==1
#define TEMP_LOG_INFO  "[EOS INFO] %s"
#define TEMP_LOG_ERROR "[EOS ERROR] %s"
#else
#define TEMP_LOG_INFO  "[i] %s"
#define TEMP_LOG_ERROR "[!] %s"
#endif

/*---------------------------------------------------------------------------*/

void log_printf(const char *fmt, ...)
{
    char *str;
    int len;

    va_list ap;

    va_start(ap, fmt);
    len = 1 + vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);

    if ((str = (char *) malloc(len)))
    {
        va_start(ap, fmt);
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        vsnprintf_s(str, len, len, fmt, ap);
#else
        vsnprintf(str, len, fmt, ap);
#endif
        va_end(ap);

        fputs(str, stdout);
        fflush(stdout);

#ifndef __EMSCRIPTEN__
        if (log_fp)
        {
            /* These are printfs to get us CRLF conversion. */

            if (log_header[0])
            {
                fs_printf(log_fp, "%s\n", log_header);
                log_header[0] = 0;
            }

            fs_printf(log_fp, TEMP_LOG_INFO, str);
            fs_flush(log_fp);
        } else
#ifndef _CONSOLE
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        {
            fprintf_s(stdout, TEMP_LOG_INFO, str);
            printf_s(TEMP_LOG_INFO, str);
            fflush(stdout);
        }
#else
        {
            fprintf(stdout, TEMP_LOG_INFO, str);
            printf(TEMP_LOG_INFO, str);
            fflush(stdout);
        }
#endif
#else
#if _WIN32
        fprintf_s(stdout, str);
#else
        fprintf(stdout, str);
#endif
        fflush(stdout);
#endif
#endif

#ifndef NDEBUG
#if _WIN32 && _MSC_VER
#ifndef _CONSOLE
        OutputDebugStringA("[i] NB INFO: ");
        OutputDebugStringA(str);
#else
        OutputDebugStringA(str);
#endif
#endif
#endif

        free(str);
        str = NULL;
    }
}

void log_errorf(const char *fmt, ...)
{
    char *str;
    int len;

    va_list ap;

    va_start(ap, fmt);
    len = 1 + vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);

    if ((str = (char *) malloc(len)))
    {
        va_start(ap, fmt);
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        vsnprintf_s(str, len, len, fmt, ap);
#else
        vsnprintf(str, len, fmt, ap);
#endif
        va_end(ap);

        fputs(str, stderr);
        fflush(stderr);

#ifndef __EMSCRIPTEN__
        if (log_fp)
        {
            /* These are printfs to get us CRLF conversion. */

            if (log_header[0])
            {
                fs_printf(log_fp, "%s\n", log_header);
                log_header[0] = 0;
            }

            fs_printf(log_fp, TEMP_LOG_ERROR, str);
            fs_flush(log_fp);
        } else
#ifndef _CONSOLE
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        {
            fprintf_s(stderr, TEMP_LOG_ERROR, str);
            printf_s(TEMP_LOG_ERROR, str);
            fflush(stderr);
        }
#else
        {
            fprintf(stderr, TEMP_LOG_ERROR, str);
            printf(TEMP_LOG_ERROR, str);
            fflush(stderr);
        }
#endif
#else
#if _WIN32
        fprintf_s(stderr, str);
#else
        fprintf(stderr, str);
#endif
        fflush(stderr);
#endif
#endif

#ifndef NDEBUG
#if _WIN32 && _MSC_VER
#ifndef _CONSOLE
        OutputDebugStringA("[!] NB ERROR: ");
        OutputDebugStringA(str);
#else
        OutputDebugStringA(str);
#endif
#endif
#endif

        free(str);
        str = NULL;
    }
}

/*---------------------------------------------------------------------------*/

void log_init(const char *name, const char *path)
{
#ifndef __EMSCRIPTEN__
    if (!log_fp)
    {
        log_fp = fs_open_write(path);

        if (log_fp)
        {
            /* Printed on first message. */

<<<<<<< HEAD
            const char *curr_date = date_to_str(time(NULL), NULL);

            int date_dd = 1, date_mm = 1, date_yyyy = 1900,
                date_h = 0, date_m = 0, date_s = 0;

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            if (sscanf_s(curr_date,
#else
            if (sscanf(curr_date,
#endif
                "%d.%d.%d %d:%d:%d",
                &date_dd, &date_mm, &date_yyyy, &date_h, &date_m, &date_s) == 6)
            {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(log_header, sizeof (log_header),
#else
                sprintf(log_header,
#endif
                        "%s - %s",
                        curr_date,
                        name);
            }
            else
            {
#if _WIN32 && _MSC_VER
                OutputDebugStringA("[!] NB ERROR: Invalid date format!\n");
#endif
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
                sprintf_s(log_header, sizeof (log_header),
#else
                sprintf(log_header,
#endif
                        "%s", name);
            }
=======
            sprintf(log_header, "%s - %s",
                    date_to_str(time(NULL), NULL),
                    name);
>>>>>>> bdc84a8b77af4ae1062a9a2c689034669fc61b73
        }
        else
        {
#ifndef NDEBUG
#if _WIN32 && _MSC_VER
            OutputDebugStringA("[!] NB ERROR: ");
            OutputDebugStringA("Failure to open ");
            OutputDebugStringA(path);
            OutputDebugStringA("!: ");
            OutputDebugStringA(fs_error());
            OutputDebugStringA("\n");
#endif
#endif
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            fprintf_s(stderr, "Failure to open %s!: %s\n", path, fs_error());
            printf_s("Failure to open %s!: %s\n", path, fs_error());
#else
            fprintf(stderr, "Failure to open %s!: %s\n", path, fs_error());
            printf("Failure to open %s!: %s\n", path, fs_error());
#endif
        }
    }
#endif
}

void log_quit(void)
{
#ifndef __EMSCRIPTEN__
    if (log_fp)
    {
        fs_close(log_fp);
        log_header[0] = 0;
    }
#endif
}

/*---------------------------------------------------------------------------*/
