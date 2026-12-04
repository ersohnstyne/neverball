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

#ifndef JOINSTR_H
#define JOINSTR_H 1

#include <string.h>
#include "common.h"
#include "strbuf.h"

static inline STRBUF joinstr_push(STRBUF sb, const char *tail)
{
    const size_t max_len = sizeof (sb.buf) - 1u;
    const size_t head_len = MIN(strlen(sb.buf), max_len);
    const size_t tail_len = tail ? MIN(strlen(tail), max_len - head_len) : 0u;

    if (tail_len > 0)
        memcpy(sb.buf + head_len, tail, tail_len);

    sb.buf[head_len + tail_len] = 0;

    return sb;
}

static inline STRBUF joinstr(const char *head, const char *tail)
{
    STRBUF sb = { "" };

    sb = joinstr_push(sb, head);
    sb = joinstr_push(sb, tail);

    return sb;
}

static inline STRBUF joinstr_3(const char *head, const char *middle, const char *tail)
{
    STRBUF sb = { "" };

    sb = joinstr_push(sb, head);
    sb = joinstr_push(sb, middle);
    sb = joinstr_push(sb, tail);

    return sb;
}

#endif