/* SPDX-License-Identifier: MIT
 * Copyright 2014 Emilie Gillet; C port 2026, Mello-D. Mutable Instruments' reverb (Rings): CHRYSALITH's space. */
#pragma once
#include <stdint.h>

typedef struct {
    float time;         /* the loop's gain: 0.35 .. ~0.98 (Rings: 0.35 + 0.63 x amount) */
    float diffusion;    /* the allpasses' coefficient (Rings: 0.625) */
    float lp;           /* the loop's damping, one-pole coefficient: 0.3 dark .. 0.9 bright */
    float input_gain;   /* (Rings: 0.2) */
} mi_reverb_params_t;

void mi_reverb_init(void);
void mi_reverb_set(const mi_reverb_params_t *p);
void mi_reverb_process(const float *in_l, const float *in_r, float *out_l, float *out_r, uint32_t n);
