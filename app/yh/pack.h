/* SPDX-License-Identifier: GPL-3.0-only */
/* (2026-11-20, engine efficiency review) read-only tables of fixed-size byte rows, stored bit-packed: each column keeps
 * only its own range (a frame of reference, circular mod 256: min + a field of `bits` bits, 0 bits = a constant), so
 * the unpacked row is byte for byte the table's row. tools/gen_pack.py writes the packed arrays (the _C column table
 * {min, bits} per column, the _D bits, one pad byte at the end); tests/pack_test.c checks them against the plain tables
 * (YEHNAH_PACK_SRC 1). A bit field is at most 8 wide, so two bytes hold it. */
#ifndef YEHNAH_PACK_H
#define YEHNAH_PACK_H
#include <stdint.h>
#ifndef YEHNAH_PACK_SRC
#define YEHNAH_PACK_SRC 0   /* 1: the plain tables are built too (tests/pack_test.c) */
#endif
static void pk_row(const uint8_t *d, const uint8_t (*c)[2], uint32_t nc, uint32_t rowbits, uint32_t r, uint8_t *out)
{
    uint32_t pos = r * rowbits, i;
    for (i = 0; i < nc; i++) {
        uint32_t b = c[i][1], v = 0, q = pos >> 3;
        if (b)
            v = ((uint32_t)(d[q] | (uint32_t)d[q + 1] << 8) >> (pos & 7u)) & ((1u << b) - 1u);
        out[i] = (uint8_t)(c[i][0] + v);
        pos += b;
    }
}
/* one column c of row r */
static uint32_t pk_col(const uint8_t *d, const uint8_t (*cols)[2], uint32_t rowbits, uint32_t r, uint32_t c)
{
    uint32_t pos = r * rowbits, i, b = cols[c][1], v = 0, q;
    for (i = 0; i < c; i++)
        pos += cols[i][1];
    q = pos >> 3;
    if (b)
        v = ((uint32_t)(d[q] | (uint32_t)d[q + 1] << 8) >> (pos & 7u)) & ((1u << b) - 1u);
    return (uint8_t)(cols[c][0] + v);
}
#endif
