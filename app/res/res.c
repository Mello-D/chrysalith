/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The resource region's blobs (res.h). Part of app.c's unity build. */
#include "res/res.h"

static uint32_t res_le32(const uint8_t *p)               /* (the host's copy of the payload is not 4-aligned) */
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

const uint8_t *res_blob(uint32_t id, uint32_t *len)
{
    uint32_t n, off, l;
    const uint8_t *p = plat_res(&n);
    if (len)
        *len = 0;
    if (!p || n < 8u || res_le32(p) != CHRYS_RES_MAGIC || res_le32(p + 4) != RES_N || id >= RES_N)
        return 0;
    off = res_le32(p + 8u + 8u * id);
    l = res_le32(p + 12u + 8u * id);
    if (off > n || l > n - off)
        return 0;
    if (len)
        *len = l;
    return p + off;
}

int res_here(void) { return res_blob(0, 0) != 0; }
