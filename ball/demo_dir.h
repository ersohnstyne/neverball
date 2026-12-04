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

#ifndef DEMO_SCAN_H
#define DEMO_SCAN_H

#include "demo.h"
#include "array.h"
#include "dir.h"

#define DEMO_GET(a, i) ((struct demo *) DIR_ITEM_GET((a), (i))->data)
#define DEMO_CHECK_GET(fp, a, i) (fp = DEMO_GET(a, i))

Array demo_dir_scan(void);
void  demo_dir_load(Array, int lo, int hi);
void  demo_dir_free(Array);
void  demo_dir_sort(Array items, int order_by);

#endif
