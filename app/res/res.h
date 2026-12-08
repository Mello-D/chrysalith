/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The resource region (fm1-base's: fm1.toml resources, plat_res): read-only data kept out of the image, written by
 * the installer after an update. Its payload is app/res/mkres.py's: blobs by number (chrys_res.h, generated). Without
 * the region (not yet written, torn, another build's) every blob is 0 and its reader does without: a SMPL kit is
 * silent. Any thread (the audio interrupt too): a few reads of the payload's index. No plat.h here (synth.c's unit
 * includes this: plat.h clashes with dsp.c's clamp). */
#pragma once
#include <stdint.h>
#include "chrys_res.h"

const uint8_t *res_blob(uint32_t id, uint32_t *len);   /* blob id's bytes (len: their count; 0 and 0: missing) */
int res_here(void);                                    /* 1: the region holds this build's payload */
