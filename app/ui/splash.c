/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The power-on splash (the user, 2026-11-23): a short film of the lattice, the whole screen, no panels.
 *   0.0 .. 0.5 s   the lattice fades in, the pattern OFF (the gem's own system), AGE and IMPURITY at 0: the plain net
 *   0.5 .. 2.0 s   AGE 0 -> 100 %: the points, the shapes, the finer net grow
 *   2.0 .. 3.5 s   IMPURITY 0 -> 100 %: the colour split opens
 *   3.4 .. 4.3 s   the name fades in in the middle, white, straight over the lattice; held to 5.2 s
 * (each control stays at 100 once it has swept [guess: cumulative, a crescendo].) The gem: BISMUTH. The platform's still splash (APP_SPLASH, before the boot's work) draws nothing: the screen stays
 * black until app_ui_init starts the film, and app_frame plays it (a frame each, timed by the clock, so a slow frame skips
 * ahead). Any key, button or knob ends it at once (and does what it does). On the host simulator (not the web
 * emulator) it plays only with CHRYS_SPLASH set in the environment (the tests' early shots expect the play page). Drawn
 * with view.c's lattice, 96 rows at a time in the bytes of its packed cache (raw), then coloured and sent a run of rows
 * at a time.
 * Part of app.c's unity build (play.c). */

#define SPL_GEM CRY_BISMUTH
#define SPL_END 5200u                            /* ms */
#define SPL_NAME_Y 104                           /* the name's top row */
#define SPL_PART 72u                             /* the lattice drawn this many rows at a time (VW_PK_N's bytes; a
                                                  * whole number of runs) */

static uint8_t spl_on;
static uint32_t spl_t0;

static float spl_ramp(uint32_t t, uint32_t a, uint32_t b)   /* 0 .. 1 over a .. b ms, smoothed */
{
    float x = t <= a ? 0.0f : t >= b ? 1.0f : (float)(t - a) / (float)(b - a);
    return x * x * (3.0f - 2.0f * x);
}

/* one frame of the film at t ms: the lattice as AGE and IMPURITY are at t, faded by `in`, the name by `nm` */
static void spl_frame(uint32_t t)
{
    float in = spl_ramp(t, 0u, 500u), nm = spl_ramp(t, 3400u, 4300u);
    uint32_t fi = (uint32_t)(256.0f * in), y, h, i;
    int32_t nw = text_w(&APP_BIG_FONT, APP_NAME);
    uint16_t ncol = vw_mix(RGB(0, 0, 0), RGB(255, 255, 255), (uint32_t)(256.0f * nm));   /* white (the user) */
    vw_bgem = SPL_GEM;
    vw_bctl[0] = 0;
    vw_bv[0] = 0.0f;
    vw_bv[1] = 127.0f * spl_ramp(t, 500u, 2000u);
    vw_bv[2] = 127.0f * spl_ramp(t, 2000u, 3500u);
    vw_palette(SPL_GEM);
    h = VW_RUN_BANDS * VW_BAND;
    for (y = 0; y < 240u; y += h) {                       /* coloured and sent, a run of rows at a time */
        uint32_t n = 240u * h, r;
        uint8_t *ink = vw_cv_ink(), first;
        if (y % SPL_PART == 0u) {                         /* the lattice, SPL_PART rows of it, raw in the cache's bytes */
            vw_ink = vw_pk;
            vw_y0 = (int32_t)y;
            vw_hb = 240 - (int32_t)y < (int32_t)SPL_PART ? 240 - (int32_t)y : (int32_t)SPL_PART;
            g_target((uint32_t *)(void *)vw_ink);
            g_fb_rows = vw_hb;
            g_clear();
            vw_base = 1;
            vw_lattice();
#if VW_IMP_MODE == 0
            vw_split(vw_ink, vw_hb, vw_bv[2] * (1.0f / 127.0f));   /* (IMPURITY's split: vw_build's, after the
                                                                    * lattice; left out here when it moved there) */
#endif
            vw_base = 0;
        }
        cv_begin(240, h, C_BLACK);
        cv_oy = -(int32_t)y;
        for (r = 0; r < h; r++) {                         /* faded in (the name over it, nothing behind: the user) */
            uint32_t k = fi;
            const uint8_t *src = vw_pk + (y % SPL_PART + r) * 240u;
            uint8_t *dst = ink + r * 240u;
            for (i = 0; i < 240u; i++)
                dst[i] = (uint8_t)((src[i] * k) >> 8);
        }
        first = ink[0];
        for (i = n; i-- > 1u;)
            cv_px[i] = vw_lut[ink[i]];
        cv_px[0] = vw_lut[first];
        if (nm > 0.0f && (int32_t)(y + h) > SPL_NAME_Y && (int32_t)y < SPL_NAME_Y + 40)
            cv_text((240 - nw) / 2, SPL_NAME_Y, &APP_BIG_FONT, APP_NAME, ncol);
        cv_blit(0, y);
    }
    vw_nspark = 0;                                        /* (the play page's sparks: gathered again there) */
    vw_pk_clear();                                        /* (the cache's bytes drawn over: the play page's built again) */
    vw_cvh = 0xFFFFu;                                     /* (the play page's cache: built again) */
    vw_sig = 0;
}

#ifdef APP_SPLASH
void app_splash(void)                                     /* the platform's still splash: none, the screen left black
                                                           * (lcd_init's) until the film fades in from black. A still
                                                           * frame here showed, then went as the film began at its 0 */
{
}
#endif

static void spl_start(void)
{
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    if (!getenv("CHRYS_SPLASH"))                         /* (the host's tests: only when asked; the web emulator plays it) */
        return;
#endif
    spl_on = 1;
    spl_t0 = plat_ms();
}

/* app_frame's, while the film plays: 1 if it drew (the page waits), 0 once it is over (the page drawn again) */
static int spl_tick(int touched)
{
    uint32_t t;
    if (!spl_on)
        return 0;
    t = plat_ms() - spl_t0;
    if (touched || t >= SPL_END) {
        spl_on = 0;
        view_lost();
        ui.redraw = 1;
        return 0;
    }
    spl_frame(t);
    return 1;
}
