/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* (2026-11-25) Yehnah's tables read from the resource region (app/res/mkres.py TABLES): included by yh_compat.h after
 * core.h (its preset_pack.h). Her headers stay as copied; their arrays go unused and the compiler leaves them out.
 *   YH_RES_OK()       1: the region holds this build's payload (else: no presets but INIT, the wave engines silent:
 *                     the chord-harp fork's fallbacks, eng_vector.c etc.)
 *   YH_TAB(NAME)      table NAME's blob, typed as NAME's first element's pointer (0: the region missing). Read where
 *                     a block, a note or a preset starts, never a sample
 *   YH_PK(pk)         an engine's .pk (a token: chrys_res_pk.h) as its rows (0: missing)
 *   YH_POOL(pool)     preset_pack.h's name pool PKP_RES / PKP_FL (0: missing) */
#pragma once
#include <stdint.h>
#include "res/res.h"

#define YH_RES_OK() (res_here() != 0)
#define YH_TAB(name) ((__typeof__(&(name)[0]))res_blob(RES_##name, 0))
#define YH_PK(pk) res_blob((uint32_t)(uintptr_t)(pk) - 1u, 0)
#define YH_POOL(pool) ((const char *)res_blob((pool) == PKP_FL ? RES_PKN_FL : RES_PKN_RES, 0))
#include "chrys_res_pk.h"        /* the engines' .pk: ANALOG_PK .. as tokens (generated) */
