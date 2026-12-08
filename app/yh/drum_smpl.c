/* SPDX-License-Identifier: GPL-3.0-only
 * DRUM's MACHINE SMPL (chord-harp fork, 2026-11-20): acoustic kits from seven CC0 samples (tools/smpl/README.md: two
 * kicks, two snares, one tight hat, a tom at 11 kHz, a loose hat at 22 kHz; Karoryfer Samples), stored as 4-bit IMA ADPCM in flash (drum_smpl_data.h, 52.4 KB) and played
 * back at any pitch. Each of DRUM's 8 lanes plays ONE sample of the kit with its own pitch, pitch envelope, drive, low-pass
 * and decay (SM_KITS: the same stored sample gives many sounds, none costs flash); DRUM's TUNE / DECAY / TONE move them
 * (the lane's pitch: TUNE; DECAY: a decay on the sample, longer or shorter; TONE: the low-pass). Velocity, LEVEL, IMAGE and SEND
 * are DRUM's. It takes HORT's place in the MACHINE list (the seven DXK_HORT.. ids, the ht_* hooks eng_drum.c calls) when
 * YEHNAH_SMPL is 1 and YEHNAH_HORT is 0. In float (the core's FPU; fastmath.h), as LCD-4. */
#if YEHNAH_SMPL
#if YH_SMPL_RES                                        /* (CHRYSALITH: the samples in the resource region, res.h) */
#include "res/res.h"
#define SM_DATA(S) YH_FAR(res_blob)((S)->d, 0)
#else
#include "drum_smpl_data.h"
#define SM_DATA(S) ((S)->d)
#endif
#define HT_NKIT 23u
#define SM_NINST 8u
#define SM_NL 8u                                       /* (DRUM's lanes) */
enum { SM_K1, SM_K2, SM_S1, SM_S2, SM_H1, SM_T1, SM_H2, SM_CR, SM_RD, SM_NS };   /* (SM_CR, SM_RD: the crash and the ride, slots 8 and 9) */
#if YH_SMPL_RES
typedef struct { uint16_t d, n, rate; } sm_smp_t;       /* (CHRYSALITH: d the resource's blob) */
#else
typedef struct { const uint8_t *d; uint16_t n, rate; } sm_smp_t;
#endif
static const sm_smp_t SM_SMP[SM_NS] = {
    {SM_KICK1, SM_KICK1_N, 22050}, {SM_KICK2, SM_KICK2_N, 22050}, {SM_SNARE1, SM_SNARE1_N, 22050},
    {SM_SNARE2, SM_SNARE2_N, 22050}, {SM_HAT1, SM_HAT1_N, 44100}, {SM_TOM1, SM_TOM1_N, 11025}, {SM_HAT2, SM_HAT2_N, 22050},
    {SM_CRASH, SM_CRASH_N, 24000}, {SM_RIDE, SM_RIDE_N, 22050},
};
static const int8_t SM_IDX[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
static const uint16_t SM_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411,
    1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493,
    10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

/* a lane of a kit: the sample, its semitones, the pitch envelope (semitones at the hit, ms to fall), DRIVE (0..100 %), the
 * low-pass (x 100 Hz, 0 off), a decay (ms, 0: the sample's own) and the lane's level (%: a sample peaks near 29k; measured on the host
 * through DRUM at velocity 110: kicks ~35k, snares ~38k, hats ~14k, as the other machines) */
typedef struct { uint8_t smp; int8_t st, pe; uint8_t pems, drive, lp, gain; uint16_t dec; } sm_lane_t;
#define SML(s, st, pe, pems, drv, lp, dec, g) {s, st, pe, pems, drv, lp, g, dec}
/* the lanes: KICK SNARE CLAP HATCL HATOP TOM RIM BELL. Kick, snare and hat are the recorded drums; the open hat (a loose closed hat) and the tom (tom_mlow, 11 kHz,
 * pitched over the TOM keys' -7..+12 st) are recorded too; the clap, the rim and the bell are the same samples played another way (a snare high and short, the hat up) */
static const sm_lane_t SM_KITS[HT_NKIT][SM_NL] = {
    /* STUDIO: as recorded */
    {SML(SM_K1, 0, 0, 0, 0, 0, 0, 79), SML(SM_S1, 0, 0, 0, 0, 0, 0, 84), SML(SM_S2, 5, 0, 0, 0, 80, 160, 48), SML(SM_H1, 0, 0, 0, 0, 0, 0, 31),
     SML(SM_H2, 0, 0, 0, 0, 0, 0, 34), SML(SM_T1, 0, 0, 0, 0, 0, 0, 55), SML(SM_S1, 9, 0, 0, 0, 0, 90, 53), SML(SM_H1, 8, 0, 0, 0, 0, 250, 65)},
    /* TIGHT: high, short */
    {SML(SM_K1, 3, 0, 0, 0, 0, 250, 79), SML(SM_S2, 4, 0, 0, 0, 0, 0, 84), SML(SM_S1, 7, 0, 0, 0, 60, 120, 48), SML(SM_H1, 0, 0, 0, 0, 0, 120, 31),
     SML(SM_H2, 2, 0, 0, 0, 0, 450, 36), SML(SM_T1, 2, 0, 0, 0, 0, 700, 57), SML(SM_S2, 10, 0, 0, 0, 0, 80, 53), SML(SM_H1, 6, 0, 0, 0, 0, 200, 65)},
    /* DEEP: down */
    {SML(SM_K1, -4, 0, 0, 0, 0, 0, 79), SML(SM_S1, -3, 0, 0, 0, 0, 0, 84), SML(SM_S2, 2, 0, 0, 0, 70, 180, 48), SML(SM_H1, -2, 0, 0, 0, 0, 0, 31),
     SML(SM_H2, -2, 0, 0, 0, 0, 0, 41), SML(SM_T1, -2, 0, 0, 0, 0, 0, 55), SML(SM_S1, 6, 0, 0, 0, 0, 100, 53), SML(SM_H1, 5, 0, 0, 0, 0, 250, 65)},
    /* MARCH: the marching kick, the 12 inch snare */
    {SML(SM_K2, 0, 0, 0, 0, 0, 0, 76), SML(SM_S2, 0, 0, 0, 0, 0, 0, 84), SML(SM_S1, 5, 0, 0, 0, 80, 160, 48), SML(SM_H1, 0, 0, 0, 0, 0, 0, 31),
     SML(SM_H2, 0, 0, 0, 0, 0, 0, 34), SML(SM_T1, 0, 0, 0, 0, 0, 0, 55), SML(SM_S2, 9, 0, 0, 0, 0, 90, 53), SML(SM_H1, 9, 0, 0, 0, 0, 250, 65)},
    /* THUMP: the marching kick with a pitch drop */
    {SML(SM_K2, -2, 7, 40, 0, 0, 0, 76), SML(SM_S2, 0, 0, 0, 40, 0, 0, 80), SML(SM_S2, 5, 0, 0, 40, 0, 150, 48), SML(SM_H1, 3, 0, 0, 0, 0, 0, 31),
     SML(SM_H2, 3, 0, 0, 0, 0, 0, 40), SML(SM_T1, 0, 5, 40, 0, 0, 0, 55), SML(SM_S2, 8, 0, 0, 0, 0, 90, 53), SML(SM_H1, 8, 0, 0, 0, 0, 250, 65)},
    /* DARK: driven and dull */
    {SML(SM_K2, -3, 0, 0, 60, 18, 0, 72), SML(SM_S1, 0, 0, 0, 0, 30, 200, 80), SML(SM_S1, 4, 0, 0, 0, 25, 150, 48), SML(SM_H1, 0, 0, 0, 0, 90, 120, 34),
     SML(SM_H2, -1, 0, 0, 0, 80, 0, 40), SML(SM_T1, -1, 0, 0, 40, 25, 0, 48), SML(SM_S1, 8, 0, 0, 0, 40, 90, 53), SML(SM_H1, 4, 0, 0, 0, 60, 200, 70)},
    /* SUB: the lowest */
    {SML(SM_K2, -7, 0, 0, 0, 0, 0, 76), SML(SM_S1, -3, 0, 0, 0, 0, 0, 84), SML(SM_S2, 0, 0, 0, 0, 60, 200, 48), SML(SM_H1, -2, 0, 0, 0, 0, 0, 31),
     SML(SM_H2, -3, 0, 0, 0, 0, 0, 40), SML(SM_T1, -3, 0, 0, 0, 0, 0, 55), SML(SM_S1, 4, 0, 0, 0, 0, 100, 53), SML(SM_H1, 3, 0, 0, 0, 0, 250, 65)},
    /* BOX: cardboard box */
    {SML(SM_K2, 5, 0, 0, 40, 35, 130, 84), SML(SM_S1, 4, 0, 0, 60, 30, 110, 78),
     SML(SM_S2, 6, 0, 0, 50, 28, 70, 39), SML(SM_H1, -3, 0, 0, 0, 40, 50, 43),
     SML(SM_H2, -3, 0, 0, 0, 32, 160, 55), SML(SM_T1, -2, 0, 0, 40, 30, 400, 46),
     SML(SM_S1, 10, 0, 0, 50, 35, 60, 48), SML(SM_H1, 2, 0, 0, 0, 30, 150, 103)},
    /* TOY: plastic toy kit */
    {SML(SM_K1, 7, 8, 40, 50, 70, 160, 74), SML(SM_S1, 9, -2, 60, 60, 90, 100, 77),
     SML(SM_S2, 13, 0, 0, 70, 90, 60, 38), SML(SM_H1, 9, 0, 0, 40, 110, 40, 32),
     SML(SM_H2, 8, 0, 0, 40, 100, 200, 31), SML(SM_T1, 5, -3, 150, 50, 70, 450, 45),
     SML(SM_H1, 14, 0, 0, 60, 0, 30, 50), SML(SM_H2, 14, 0, 0, 20, 0, 250, 59)},
    /* TINY: practice pad */
    {SML(SM_K2, 5, 3, 30, 0, 0, 180, 88), SML(SM_S1, 6, 0, 0, 0, 120, 110, 95),
     SML(SM_S1, 10, 0, 0, 0, 90, 70, 49), SML(SM_H1, 5, 0, 0, 0, 0, 50, 35),
     SML(SM_H2, 5, 0, 0, 0, 0, 200, 41), SML(SM_T1, 4, 0, 0, 0, 80, 350, 53),
     SML(SM_S1, 14, 0, 0, 0, 0, 50, 55), SML(SM_H1, 12, 0, 0, 0, 0, 150, 79)},
    /* LOFI: dusty tape */
    {SML(SM_K1, -1, 2, 60, 20, 14, 0, 69), SML(SM_S1, -1, 0, 0, 70, 45, 230, 76),
     SML(SM_S1, 3, 0, 0, 90, 40, 150, 37), SML(SM_H1, -3, 0, 0, 60, 60, 100, 31),
     SML(SM_H2, -3, 0, 0, 60, 50, 0, 29), SML(SM_T1, -2, 0, 0, 20, 13, 0, 44),
     SML(SM_S2, 6, 0, 0, 80, 45, 90, 45), SML(SM_H1, 1, 0, 0, 40, 45, 200, 63)},
    /* INDUST: industrial */
    {SML(SM_K2, -5, 12, 30, 100, 0, 200, 74), SML(SM_S2, -4, 0, 0, 100, 0, 200, 77),
     SML(SM_H2, -5, 0, 0, 100, 0, 120, 37), SML(SM_H1, 5, 0, 0, 80, 0, 70, 29),
     SML(SM_H1, 0, 0, 0, 100, 0, 300, 29), SML(SM_T1, -5, 6, 80, 100, 0, 0, 23),
     SML(SM_S1, 12, 0, 0, 100, 0, 70, 46), SML(SM_K1, 10, -12, 100, 100, 0, 350, 53)},
    /* ROOM: big room */
    {SML(SM_K1, -5, 4, 80, 20, 0, 0, 68), SML(SM_S2, -6, 0, 0, 0, 0, 0, 83),
     SML(SM_S2, -3, 0, 0, 0, 90, 0, 40), SML(SM_H1, -4, 0, 0, 0, 0, 0, 30),
     SML(SM_H2, -5, 0, 0, 0, 0, 0, 34), SML(SM_T1, -6, 0, 0, 0, 0, 0, 51),
     SML(SM_S2, 3, 0, 0, 0, 0, 0, 48), SML(SM_H2, 0, 0, 0, 0, 0, 0, 62)},
    /* WATER: underwater */
    {SML(SM_K2, -6, 3, 90, 0, 12, 0, 57), SML(SM_S1, -4, 0, 0, 0, 18, 250, 95),
     SML(SM_S2, -1, 0, 0, 0, 15, 180, 53), SML(SM_H1, -5, 0, 0, 0, 25, 130, 45),
     SML(SM_H2, -5, 0, 0, 0, 20, 0, 55), SML(SM_T1, -4, 0, 0, 0, 14, 0, 53),
     SML(SM_S1, 3, 0, 0, 0, 22, 100, 59), SML(SM_H1, -1, 0, 0, 0, 18, 250, 115)},
    /* ZAP: pitch dive */
    {SML(SM_K1, 5, 18, 45, 0, 0, 300, 80), SML(SM_S2, 12, -14, 70, 30, 0, 0, 74),
     SML(SM_S1, 12, -12, 100, 0, 0, 120, 49), SML(SM_H1, 7, 12, 50, 0, 0, 90, 53),
     SML(SM_H2, 5, -10, 250, 0, 0, 0, 34), SML(SM_T1, 7, 16, 100, 0, 0, 0, 51),
     SML(SM_S2, 16, -8, 60, 0, 0, 60, 62), SML(SM_H1, 12, -12, 200, 0, 0, 300, 61)},
    /* JAZZ: small and soft */
    {SML(SM_K2, 2, 0, 0, 0, 0, 260, 88), SML(SM_S1, 1, 0, 0, 0, 110, 0, 83),
     SML(SM_S1, 6, 0, 0, 0, 70, 90, 49), SML(SM_H1, 2, 0, 0, 0, 100, 80, 37),
     SML(SM_H2, 5, 0, 0, 0, 110, 0, 43), SML(SM_T1, 3, 0, 0, 0, 90, 600, 53),
     SML(SM_S1, 11, 0, 0, 0, 80, 70, 55), SML(SM_H2, 8, 0, 0, 0, 120, 400, 77)},
    /* BIGBAND: big and open */
    {SML(SM_K1, -2, 0, 0, 0, 0, 0, 76), SML(SM_S2, 1, 0, 0, 0, 0, 0, 83),
     SML(SM_S1, 4, 0, 0, 0, 90, 150, 45), SML(SM_H1, -1, 0, 0, 0, 0, 110, 33),
     SML(SM_H2, -2, 0, 0, 0, 0, 0, 39), SML(SM_T1, -2, 0, 0, 0, 0, 0, 51),
     SML(SM_S2, 9, 0, 0, 0, 0, 80, 58), SML(SM_H2, 3, 0, 0, 0, 0, 0, 61)},
    /* HEAVY: heavy metal */
    {SML(SM_K2, 2, 3, 15, 35, 0, 220, 78), SML(SM_S1, 2, 0, 0, 50, 0, 0, 73),
     SML(SM_S2, 5, 0, 0, 50, 100, 120, 38), SML(SM_H1, 3, 0, 0, 20, 0, 70, 31),
     SML(SM_H2, 3, 0, 0, 20, 0, 350, 31), SML(SM_T1, -3, 2, 30, 30, 0, 0, 39),
     SML(SM_S1, 8, 0, 0, 40, 0, 70, 46), SML(SM_H2, 10, 0, 0, 20, 0, 500, 57)},
    /* BLUES: loose and warm */
    {SML(SM_K1, -2, 0, 0, 0, 0, 0, 76), SML(SM_S2, -2, 0, 0, 0, 120, 0, 83),
     SML(SM_S2, 3, 0, 0, 0, 70, 150, 50), SML(SM_H1, -2, 0, 0, 0, 120, 140, 33),
     SML(SM_H2, -2, 0, 0, 0, 100, 0, 42), SML(SM_T1, -1, 0, 0, 0, 0, 0, 51),
     SML(SM_S2, 7, 0, 0, 0, 120, 90, 58), SML(SM_H2, 2, 0, 0, 0, 100, 500, 70)},
    /* ROOTS: dry and woody */
    {SML(SM_K2, 1, 0, 0, 0, 80, 280, 87), SML(SM_S1, -1, 0, 0, 0, 110, 230, 92),
     SML(SM_S1, 4, 0, 0, 0, 70, 150, 45), SML(SM_H1, -1, 0, 0, 0, 90, 90, 35),
     SML(SM_H2, 1, 0, 0, 0, 90, 350, 38), SML(SM_T1, 1, 0, 0, 0, 80, 800, 52),
     SML(SM_S1, 9, 0, 0, 0, 90, 80, 54), SML(SM_H1, 7, 0, 0, 0, 100, 250, 71)},
    /* RNB: tight and punchy */
    {SML(SM_K1, -1, 3, 50, 0, 0, 450, 85), SML(SM_S1, 3, 0, 0, 0, 0, 140, 94),
     SML(SM_S2, 6, 0, 0, 0, 120, 130, 49), SML(SM_H1, 2, 0, 0, 0, 0, 55, 36),
     SML(SM_H2, 3, 0, 0, 0, 0, 220, 41), SML(SM_T1, -2, 2, 40, 0, 0, 0, 44),
     SML(SM_S1, 10, 0, 0, 0, 0, 60, 56), SML(SM_H2, 9, 0, 0, 0, 0, 300, 77)},
    /* FUNK: dry and tight */
    {SML(SM_K2, 0, 2, 20, 0, 0, 200, 92), SML(SM_S1, 3, 0, 0, 0, 0, 120, 96),
     SML(SM_S1, 7, 0, 0, 0, 90, 100, 47), SML(SM_H1, 1, 0, 0, 0, 0, 65, 34),
     SML(SM_H2, 1, 0, 0, 0, 0, 260, 35), SML(SM_T1, 2, 0, 0, 0, 0, 500, 52),
     SML(SM_S2, 10, 0, 0, 0, 0, 70, 59), SML(SM_H1, 10, 0, 0, 0, 0, 160, 70)},
    /* ROCK: big and straight */
    {SML(SM_K1, -1, 2, 30, 0, 0, 0, 76), SML(SM_S2, -1, 0, 0, 0, 0, 0, 83),
     SML(SM_S2, 4, 0, 0, 0, 110, 170, 48), SML(SM_H1, 0, 0, 0, 0, 0, 130, 32),
     SML(SM_H2, 0, 0, 0, 0, 0, 0, 34), SML(SM_T1, -2, 0, 0, 0, 0, 0, 51),
     SML(SM_S2, 8, 0, 0, 0, 0, 90, 57), SML(SM_H2, 4, 0, 0, 0, 0, 600, 63)},
};
static uint8_t ht_kit;
typedef struct {
    const uint8_t *d;
    ld_voice_t *owner;
    float pos, base, pe, peg, drive, dnorm, lpc, lp, env, envg, g, rate;
    int32_t pred, idx, s0, s1, last, prev;
    uint32_t k, n, age, fade;
    uint8_t on, fresh, end;
} sm_inst_t;
static sm_inst_t sm_inst[SM_NINST] __attribute__((section(".pool")));
static uint32_t sm_age;

#define ht_block() ((void)0)
static void ht_reset(void)
{
    uint32_t i;
    for (i = 0; i < SM_NINST; i++)
        sm_inst[i].on = 0;
}
static void ht_select(uint32_t mach)
{
    if ((uint32_t)(mach - DXK_HORT) < HT_NKIT)
        ht_kit = (uint8_t)(mach - DXK_HORT);
}
static void ht_sends(uint32_t mach, uint8_t *snd) { (void)mach; (void)snd; }   /* (no lane sends of its own) */
static uint32_t ht_pick(uint32_t lane, uint32_t note, int32_t gm, int32_t *rest)
{
    (void)lane; (void)note;
    *rest = gm;
    return 0;
}
static sm_inst_t *ht_get(ld_voice_t *h)
{
    uint32_t i, best = 0;
    if (h->rsv && sm_inst[h->rsv - 1u].owner == h && sm_inst[h->rsv - 1u].on)
        return &sm_inst[h->rsv - 1u];
    for (i = 0; i < SM_NINST; i++)
        if (!sm_inst[i].on) {
            best = i;
            goto got;
        }
    for (i = 1; i < SM_NINST; i++)                      /* the oldest is stolen */
        if (sm_inst[i].age < sm_inst[best].age)
            best = i;
    if (sm_inst[best].owner) {
        sm_inst[best].owner->on = 0;
        sm_inst[best].owner->rsv = 0;
    }
got:
    sm_inst[best].owner = h;
    h->rsv = (uint8_t)(best + 1u);
    return &sm_inst[best];
}
static void ht_release(ld_voice_t *h)
{
    if (h->rsv && sm_inst[h->rsv - 1u].owner == h)
        sm_inst[h->rsv - 1u].on = 0;
    h->rsv = 0;
    h->on = 0;
}
static void ht_stop(ld_voice_t *h) { ht_release(h); h->trig = 0; }
static void ht_choke(ld_voice_t *h)                     /* the closed hat ends the open one */
{
    if (h->on)
        ht_release(h);
}
static int32_t ht_env256(const ld_voice_t *h)
{
    int32_t a;
    if (!h->on || !h->rsv)
        return 0;
    a = sm_inst[h->rsv - 1u].last >> 7;
    return a < 0 ? (-a > 256 ? 256 : -a) : (a > 256 ? 256 : a);
}
static int32_t sm_next(sm_inst_t *x)                    /* the next ADPCM sample (k: its index, from 1) */
{
    uint32_t i = x->k - 1u;
    uint32_t c = (i & 1u) ? (uint32_t)(x->d[4u + (i >> 1)] >> 4) : (uint32_t)(x->d[4u + (i >> 1)] & 15u);
    int32_t st = SM_STEP[x->idx], df = st >> 3;
    if (c & 4u) df += st;
    if (c & 2u) df += st >> 1;
    if (c & 1u) df += st >> 2;
    x->pred += (c & 8u) ? -df : df;
    x->pred = x->pred > 32767 ? 32767 : x->pred < -32768 ? -32768 : x->pred;
    x->idx += SM_IDX[c];
    x->idx = x->idx < 0 ? 0 : x->idx > 88 ? 88 : x->idx;
    x->k++;
    return x->pred;
}
/* the slots past DRUM's 8 lanes (key-mapped kit, docs/DRUM-KEYMAP-PLAN.md): slot 8 the crash (as recorded; the other crashes, the splashes
 * are this slot pitched by the key map), slot 9 the ride. The same in every kit for now */
#define SM_NX 2u
/* a SAMPLE sound of a DRUM-X / LCD-4 kit (var HT_HYB, phase 5): the STUDIO KIT's lane (kit 0, as recorded), any slot */
#define HT_HYB 0xFFu
static const sm_lane_t SM_EXTRA[SM_NX] = {SML(SM_CR, 0, 0, 0, 0, 0, 0, 29), SML(SM_RD, 0, 0, 0, 0, 0, 0, 45)};
/* a hit of lane `lane` now (if trig), then n (<= CTL) samples into y (Q15) */
static void ht_run(ld_voice_t *h, uint32_t lane, uint32_t var, int32_t st16, int32_t dofs, int32_t tofs, int32_t *y, uint32_t n)
{
    uint32_t j, l = lane, kit;
    const sm_lane_t *KL;
    sm_lane_t alt;
    sm_inst_t *x;
    float s0, s1, pos, step, e0, e1, de, lp, lpc;
    for (j = 0; j < n; j++)
        y[j] = 0;
    kit = var == HT_HYB ? 0u : ht_kit % HT_NKIT;
    KL = l < SM_NL ? &SM_KITS[kit][l] : &SM_EXTRA[l - SM_NL < SM_NX ? l - SM_NL : SM_NX - 1u];
    if (l >= SM_NL + SM_NX) {                           /* kick 2, snare 2, closed hat 2: the kit's lane with its other sample */
        static const uint8_t SRC[3] = {0, 1, 3}, ALT[SM_NS] = {SM_K2, SM_K1, SM_S2, SM_S1, SM_H2, SM_T1, SM_H1, SM_CR, SM_RD};
        const uint32_t d = l - SM_NL - SM_NX < 3u ? l - SM_NL - SM_NX : 2u;
        alt = SM_KITS[kit][SRC[d]];
        alt.smp = ALT[alt.smp];
        if (d == 2u && (!alt.dec || alt.dec > 220u))    /* (the loose hat as a closed one: short) */
            alt.dec = 220;
        KL = &alt;
    }
    if (h->trig && !SM_DATA(&SM_SMP[KL->smp]))
        h->trig = 0;                                    /* (CHRYSALITH: no sample (the region missing): no hit) */
    if (h->trig) {
        const sm_lane_t *L = KL;
        const sm_smp_t *S = &SM_SMP[L->smp];
        const uint8_t *sd = SM_DATA(S);                 /* (CHRYSALITH: S->d through SM_DATA) */
        float dec = (float)L->dec, fc = (float)L->lp * 100.0f;
        x = ht_get(h);
        x->prev = x->on ? x->last : 0;                  /* a hit on a voice still sounding: its last sample joins the new hit */
        x->d = sd;
        x->n = S->n;
        x->rate = (float)S->rate * (1.0f / 44100.0f);
        x->pred = (int16_t)(sd[0] | sd[1] << 8);
        x->idx = sd[2];
        x->k = 1;
        x->s0 = x->pred;
        x->s1 = sm_next(x);
        x->pos = 0;
        x->end = 0;
        x->base = (float)(L->st * 16 + st16) * (1.0f / 16.0f);   /* semitones */
        x->pe = (float)L->pe;
        x->peg = L->pems ? 1000.0f / ((float)L->pems * 44100.0f) : 0;   /* the drop's rate a sample (an exponent) */
        x->drive = (float)L->drive * 0.01f;
        x->dnorm = x->drive > 0 ? 1.0f / fm_tanhf(1.0f + x->drive * 6.0f) : 1;
        /* DECAY (-64..63): the lane's decay times 2^(dofs/32); a lane with the sample's own decay shortens it only */
        if (dec > 0)
            dec *= fm_exp2f((float)dofs * (1.0f / 32.0f));
        else if (dofs < 0)
            dec = 700.0f * fm_exp2f((float)dofs * (1.0f / 24.0f));
        x->envg = dec > 0 ? 6.9f * 1000.0f / (dec * 44100.0f) : 0;      /* (an exponent a sample: -60 dB in dec ms) */
        /* TONE (-64..63): the low-pass (a lane with none gets one only below 0) */
        if (fc > 0)
            fc *= fm_exp2f((float)tofs * (1.0f / 16.0f));
        else if (tofs < 0)
            fc = 18000.0f * fm_exp2f((float)tofs * (1.0f / 12.0f));
        x->lpc = fc > 0 && fc < 19000.0f ? 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / 44100.0f)) : 1.0f;
        x->lp = 0;
        x->env = 1;
        x->g = (float)L->gain * (32768.0f / 100.0f);
        x->fade = (uint32_t)((float)S->rate * 0.04f);   /* the last 40 ms fade out: a long pitch-down never ends in a click */
        x->age = ++sm_age;
        x->fresh = 1;
        x->on = 1;
        x->owner = h;
        h->trig = 0;
        h->on = 1;
    }
    if (!h->on || !h->rsv)
        return;
    x = &sm_inst[h->rsv - 1u];
    s0 = (float)x->s0;
    s1 = (float)x->s1;
    pos = x->pos;
    step = x->rate * fm_exp2f((x->base + x->pe) * (1.0f / 12.0f));
    e0 = x->env;
    e1 = e0 * fm_expf(-x->envg * (float)n);
    de = (e1 - e0) * (1.0f / (float)n);
    lp = x->lp;
    lpc = x->lpc;
    for (j = 0; j < n; j++) {
        float v = (s0 + (s1 - s0) * pos) * (1.0f / 32768.0f);
        pos += step;
        while (pos >= 1.0f) {
            pos -= 1.0f;
            s0 = s1;
            if (x->k < x->n) {
                s1 = (float)sm_next(x);
            } else {
                s1 = 0;
                x->end = 1;
            }
        }
        if (x->drive > 0)
            v = fm_tanhf(v * (1.0f + x->drive * 6.0f)) * x->dnorm;
        lp += lpc * (v - lp);
        v = lp * e0;
        e0 += de;
        if (x->n - x->k < x->fade)
            v *= (float)(x->n - x->k) * (1.0f / (float)x->fade);
        y[j] = (int32_t)(v * x->g);
    }
    x->s0 = (int32_t)s0;
    x->s1 = (int32_t)s1;
    x->pos = pos;
    x->env = e1;
    x->lp = lp;
    x->pe *= fm_expf(-x->peg * (float)n);
    if (x->fresh) {                                     /* the hit's first block ramps in from the last sample of a hit still sounding */
        for (j = 0; j < n; j++)
            y[j] = (y[j] * (int32_t)(j + 1u) + x->prev * (int32_t)(CTL - 1u - j)) / (int32_t)CTL;
        x->fresh = 0;
    }
    x->last = y[n - 1u];
    if (x->end)                                         /* the sample is over (its last 40 ms are already faded) */
        ht_release(h);
}
#endif
