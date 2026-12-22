/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The template: the smallest complete fm1-base firmware. Copy this directory to start a firmware.
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "CHRYSALITH"
#define APP_SPLASH_RGB RGB(242, 120, 72)
#define APP_BIG_FONT FONT_M             /* the splash's name and the calibration screens: FONT_L left out (9 KB, 2026-11-25) */
#define APP_SPLASH                       /* the first screen: the splash film's first frame (ui/splash.c) */
void app_splash(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 24u + 2u)  /* the canvas: a run of 24 rows (ui/view.c; the lattice's cache packed apart,
                                          * 2026-11-28: SRAM for code); + 2: the ink on a word, 48 rows of it whole */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_BTDEV                        /* Bluetooth MIDI devices (lib/btdev.h) */
#define APP_OVERLOAD                     /* the render over 90 % of its time: a voice fades (synth.c's load guard) */
#include "bench.h"                       /* (the CPU bench: nothing unless tools/bench builds it) */
#if CHRYS_BENCH || (defined PLAT_HOST && !defined PLAT_WEB)
#define APP_HOST_CMD                     /* the bench's script commands, the tests' "sound" (app.c app_host_cmd) */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#endif
void app_overload(void);
#define APP_BLE_AT_BOOT (!template_ble_off())   /* Bluetooth at power-on: as the player left it (REC held) */
int template_ble_off(void);

/* the store: the app's objects, the panel calibration (the platform's) and Bluetooth's address and pairing among
 * them, and their flash offsets. The song's (DESIGN.md §4.1) share a pool (base/device/storage.c): the index of the
 * four projects' arrangements (OBJ_SONGS), the music kept while a song plays (what comes back when it ends: OBJ_LIVE
 * its settings, OBJ_LIVE0 + track its patterns) and the four projects' four sections each (OBJ_SEC0 +
 * project * 5 + section), a sector a copy */
#define APP_NPROJ 4u
#define APP_NSECT 4u
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_SONGS, OBJ_LIVE, OBJ_LIVE0, OBJ_SEC0 = OBJ_LIVE0 + 4,
       OBJ_NOBJ = OBJ_SEC0 + APP_NPROJ * APP_NSECT };
#define APP_STORE_POOL
#define APP_STORE_POOL_BASE 0xC4000u     /* 24 sectors, 0xC4000 .. 0xDBFFF: the pooled objects' 22 and two spare (a
                                          * save keeps the copy before it). (Was 0xAF000 until 2026-11-25: the region
                                          * grew; SNG2 / SEC5 so the old copies left in it load as defaults) */
#define APP_STORE_POOL_N 24u
#define APP_STORE_POOL_OLD 24u           /* (no layout before the pool) */
#define APP_STORE_POOL_OBJ0 OBJ_SONGS
#define APP_STORE_POOL_OBJN (OBJ_NOBJ - OBJ_SONGS)
/* (a pooled object's offset here is not used on the device; the simulator's flash_dump writes it there) */
#define APP_POOL_AT(i) (APP_STORE_POOL_BASE + (i) * 0x1000u)
#define APP_STORE_MAP                                                                                                  \
    {0xFC000u, 0xDC000u, 0xDE000u, APP_POOL_AT(0), APP_POOL_AT(1), APP_POOL_AT(2), APP_POOL_AT(3), APP_POOL_AT(4),   \
     APP_POOL_AT(5), APP_POOL_AT(6), APP_POOL_AT(7), APP_POOL_AT(8), APP_POOL_AT(9), APP_POOL_AT(10), APP_POOL_AT(11),   \
     APP_POOL_AT(12), APP_POOL_AT(13), APP_POOL_AT(14), APP_POOL_AT(15), APP_POOL_AT(16), APP_POOL_AT(17),               \
     APP_POOL_AT(18), APP_POOL_AT(19), APP_POOL_AT(20), APP_POOL_AT(21)}

/* the resource region (app/res; fm1.toml resources): 0x97000 .. 0xC3FFF (45 sectors, 180 KB; 2026-12-15 four sectors from the songs' pool, the fifth section gone: the SMPL samples, the
 * engines' presets and wave tables (2026-11-25), room for the samples DESIGN.md §10 plans); the store's pool above it
 * to 0xDBFFF, then the store's two pairs */
#define APP_RES_BASE 0x97000u
#define APP_RES_SECTORS 45u

/* backup and restore over USB (fm1.toml backup = true, needed by the resource region's transfer): the settings and
 * the four projects (their arrangements and sections; 2026-11-27: the CPU's test sections are a backup,
 * tools/bench/testsong.py). Not the music kept while a song plays (OBJ_LIVE*: the pool keeps it), nor the panel's
 * calibration or Bluetooth's keys */
#define APP_BACKUP_OBJS                                                                                               \
    {OBJ_SETTINGS, OBJ_SONGS, OBJ_SEC0 + 0, OBJ_SEC0 + 1, OBJ_SEC0 + 2, OBJ_SEC0 + 3, OBJ_SEC0 + 4, OBJ_SEC0 + 5,      \
     OBJ_SEC0 + 6, OBJ_SEC0 + 7, OBJ_SEC0 + 8, OBJ_SEC0 + 9, OBJ_SEC0 + 10, OBJ_SEC0 + 11, OBJ_SEC0 + 12,             \
     OBJ_SEC0 + 13, OBJ_SEC0 + 14, OBJ_SEC0 + 15}
_Static_assert(APP_NPROJ * APP_NSECT == 16u, "APP_BACKUP_OBJS lists every section");
#define APP_BACKUP_MAGIC 0x53524843u     /* "CHRS" */
#define APP_BACKUP_VERSION 3u            /* (2: the projects too; a version-1 backup, the settings alone, refused) */
#define APP_BACKUP_WHAT "replaces the settings and the four projects"
#define APP_BACKUP_BUF seq_scratch    /* UNDO's patterns (app/seq/seq.c, 4112 B; the song's stage too, never while
                                       * stopped): lent, the undo forgotten */
int app_backup_playing(void);
void app_backup_flush(void);
void app_backup_hold(int on);
void app_backup_restored(void);

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the host simulator's checks (host/plat_host.c "expect"): octave, wave, note (-1 none), dirty, turnsN */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);

/* THE THEME (GLO > LOOK): dark, as designed, or light: every colour drawn has its lightness turned over, its hue and
 * saturation kept (an accent held dark enough to read on white). Applied where the canvas is drawn (gfx.c CV_THEME) and
 * to the lattice's palette (view.c). th_light is the instrument's own, kept with the globals */
static uint8_t th_light;
static uint32_t th_key;                              /* (the last colour turned: a run of pixels asks for one) */
static uint16_t th_out;
static uint8_t th_l;                                 /* (its lightness as designed) */
static __attribute__((noinline)) uint16_t th_col(uint16_t c)
{
    int32_t v[3], mx, mn, l, l2, i;
    if (!th_light)
        return c;
    if (th_key == (1u << 16 | c))
        return th_out;
    v[0] = c >> 8 & 0xF8;
    v[1] = c >> 3 & 0xFC;
    v[2] = c << 3 & 0xF8;
    mx = v[0] > v[1] ? v[0] : v[1], mx = mx > v[2] ? mx : v[2];
    mn = v[0] < v[1] ? v[0] : v[1], mn = mn < v[2] ? mn : v[2];
    l = (mx + mn) / 2;
    th_l = (uint8_t)l;
    l2 = 245 - l * 230 / 255;
    if (mx - mn > 80 && l > 64 && l < 200)          /* (a bright accent; a dim fill or a pale white turns over) */
        l2 = l2 < 72 ? 72 : l2 > 108 ? 108 : l2;
    for (i = 0; i < 3; i++) {
        v[i] += l2 - l;                               /* (the channels' differences kept: the hue) */
        v[i] = v[i] < 0 ? 0 : v[i] > 255 ? 255 : v[i];
    }
    th_key = 1u << 16 | c;
    th_out = (uint16_t)((v[0] >> 3) << 11 | (v[1] >> 2) << 5 | v[2] >> 3);
    return th_out;
}
#define CV_THEME(c) th_col(c)

/* text on light: what still reads faint after turning is darkened, hue kept, an eighth at a time to about 4.5:1 on the
 * white (dim inks 3:1, so they stay dim). Luminance: the 565 channels squared and weighted */
static __attribute__((noinline)) uint16_t th_ink(uint16_t c)
{
    uint32_t t = th_col(c), r, g, b;
    if (th_light && th_l >= 70)                       /* (below: black on a filled box, already white) */
        for (;;) {
            r = t >> 11, g = t >> 5 & 63u, b = t & 31u;
            if (14u * r * r + 11u * g * g + 5u * b * b <= (th_l < 96 ? 18500u : 11500u))
                break;
            t -= t >> 3 & 0x18E3u;
        }
    return (uint16_t)t;
}
#define CV_INK(c) th_ink(c)

