#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PROPHET's presets (2026-12-02): the source of app/yh/prophet_data.h (each preset's packed extras, type letter, trim) and of
PROPHET's rows in app/yh/preset_pack.h. The packed table is decoded from the current preset_pack.h, PROPHET's rows replaced
or appended, and the whole repacked by tools/gen_presets.py (Yehnah's generator), so the other engines' rows come back byte for byte.
usage: tools/prophet_presets.py [--check]   (--check: only repack without PROPHET changes and compare, no writes)"""
import json, os, re, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
YH = os.path.join(ROOT, "app", "yh")
sys.path.insert(0, HERE)
import gen_presets as G

# ---- the track parameter ids (core.h's enum), for the preset's XP pairs ------------------------------------------------
def p_ids():
    src = open(os.path.join(YH, "core.h")).read()
    a = src.index("enum {                          /* per-track parameters */")
    b = src.index("P_COUNT", a)
    body = re.sub(r"/\*.*?\*/", "", src[a + 1:b], flags=re.S)
    body = body[body.index("{") + 1:]
    ids, n = {}, 0
    for tok in body.split(","):
        tok = tok.strip()
        if not tok:
            continue
        m = re.match(r"(P_\w+)\s*=\s*(P_\w+)\s*\+\s*(\d+)$", tok)
        if m:
            n = ids[m.group(2)] + int(m.group(3))
            ids[m.group(1)] = n
        else:
            ids[tok] = n
        n += 1
    return ids

PID = p_ids()

# ---- the presets ------------------------------------------------------------------------------------------------------
# (batches 1 and 2 are written in the first law: legacy() below re-expresses them in the Prophet-600's: A WAVE 0 SAW 1 PLS 2 SAW+PLS, RANGE an index,
#  poly mod amounts of the first law, KTR the old per-semitone law)
# e: A WAVE (0 SAW 1 PLS 2 SAW+PLS), MIX (B's share), NOIS, CUT, RES, KTR, DTN (B's detune, cents), DRV
# env: ATK DEC SUS REL; fenv: the filter envelope's amount -64..63; mono; fx: DIST CHOR DLY REV
# x: (parameter name, value) pairs, at most 4 (glide, the LFO, VINTG ..)
# X: B's RANGE (0..7: +0 -12 +5 +7 +12 +19 +24 -5), WAVE (0 SAW 1 TRI 2 PLS 3 SAW+PLS 4 TRI+PLS 5 SAW+TRI), MODE (0 KEY 1 FIXED 2 LOW),
#    SYNC, PWB (-64..63), PWA (-64..63), the filter envelope A D S R, the poly mod: FE (-64..63), B (0..127), FREQ (0 OFF 1 A 2 B 3 A+B),
#    PW (the same), FLT (0 1)
DEF_X = dict(rng=0, bw=0, bm=0, sync=0, pwb=0, pwa=0, fa=0, fd=60, fs=0, fr=30, pmf=0, pmb=0, pdf=0, pdp=0, pdc=0)
PRESETS = []
def P(name, t, trim, e, env, fenv=0, mono=0, fx=(0, 0, 0, 0), x=(), **X):
    for k in X:
        assert k in DEF_X, k
    d = dict(DEF_X)
    d.update(X)
    PRESETS.append(dict(name=name, t=t, trim=trim, e=e, env=env, fenv=fenv, mono=mono, fx=fx, x=x, X=d))

#   name            type trim  [A, MIX, NOIS, CUT, RES, KTR, DTN, DRV]   env             fenv  mono  fx
P("P5 BRASS", "R", 0, [0, 64, 0, 40, 20, 64, 8, 0], (12, 70, 100, 40), 42, 0, (0, 40, 0, 20),
  x=(("P_VINT", 40),), bw=0, fa=4, fd=70, fs=40, fr=40)
P("P5 BRASS STAB", "R", 6, [0, 64, 0, 36, 24, 64, 10, 0], (0, 50, 0, 20), 46, 0, (0, 30, 10, 25),
  x=(("P_VINT", 40),), bw=0, fa=0, fd=48, fs=0, fr=25)
P("P5 STRINGS", "S", 0, [2, 64, 0, 62, 10, 64, 14, 0], (70, 100, 110, 80), 0, 0, (0, 70, 0, 40),
  x=(("P_VINT", 50), ("P_LRATE", 25), ("P_LD_SHP", 30)), bw=0, fa=0, fd=0, fs=127, fr=0, pwa=10)
P("P5 STRING PAD", "P", 0, [1, 70, 0, 50, 15, 64, 12, 0], (85, 100, 115, 95), 12, 0, (0, 80, 0, 60),
  x=(("P_VINT", 60), ("P_LRATE", 20), ("P_LD_SHP", 35)), bw=3, fa=40, fd=110, fs=60, fr=70, pwa=-10, pwb=14)
P("PWM PAD", "P", 0, [1, 60, 0, 58, 12, 64, 6, 0], (55, 90, 110, 80), 6, 0, (0, 70, 0, 50),
  x=(("P_VINT", 40), ("P_LRATE", 18), ("P_LD_SHP", 40)), bw=2, pwb=-8, pwa=6, fa=30, fd=90, fs=100, fr=60)
P("WARM PAD", "P", 0, [0, 80, 0, 44, 10, 70, 18, 0], (95, 110, 100, 100), 14, 0, (0, 90, 0, 60),
  x=(("P_VINT", 70),), bw=1, fa=60, fd=100, fs=80, fr=90)
P("P5 BASS", "B", 6, [0, 90, 0, 36, 40, 50, 6, 0], (0, 75, 30, 14), 50, 1, (0, 0, 0, 0),
  x=(("P_VINT", 30),), rng=1, bw=0, fa=0, fd=60, fs=0, fr=20)
P("SQUARE BASS", "B", 10, [1, 70, 0, 30, 30, 40, 0, 0], (0, 60, 50, 14), 40, 1, (0, 0, 0, 0),
  x=(("P_GLIDE", 14),), rng=1, bw=2, pwa=-30, pwb=-30, fa=0, fd=50, fs=0, fr=20)
P("POLY BASS", "B", 5, [0, 60, 0, 40, 36, 50, 0, 20], (0, 70, 60, 16), 38, 1, (10, 0, 0, 0),
  rng=1, bw=1, fa=0, fd=45, fs=0, fr=20, pmb=34, pdf=1, pdc=1)
P("SYNC LEAD", "L", 2, [0, 0, 0, 56, 18, 64, 0, 0], (0, 80, 110, 40), 22, 1, (6, 0, 14, 20),
  x=(("P_GLIDE", 10), ("P_VINT", 30)), rng=4, bw=0, sync=1, fa=0, fd=90, fs=0, fr=30, pmf=26, pdf=1)
P("SYNC SWEEP", "L", 2, [0, 0, 0, 70, 20, 64, 0, 0], (0, 100, 127, 40), 10, 1, (8, 0, 16, 22),
  rng=0, bw=0, sync=1, fa=0, fd=110, fs=0, fr=30, pmf=48, pdf=1)
P("P5 LEAD", "L", 4, [0, 64, 0, 60, 24, 64, 7, 0], (4, 60, 110, 30), 20, 1, (0, 0, 14, 24),
  x=(("P_GLIDE", 18), ("P_VINT", 40)), rng=0, bw=0, fa=6, fd=60, fs=60, fr=40)
P("PWM LEAD", "L", 6, [1, 55, 0, 62, 22, 64, 5, 0], (3, 70, 110, 30), 14, 1, (0, 30, 14, 22),
  x=(("P_LRATE", 40), ("P_LD_SHP", 45), ("P_GLIDE", 8)), rng=0, bw=2, pwb=12, fa=0, fd=70, fs=70, fr=40)
P("VIBRATO LEAD", "L", 0, [0, 40, 0, 62, 20, 64, 4, 0], (6, 60, 115, 36), 14, 1, (0, 20, 14, 24),
  x=(("P_GLIDE", 12), ("P_VINT", 30)), rng=0, bw=1, bm=2, fa=0, fd=70, fs=70, fr=40, pmb=8, pdf=3)
P("POLY ZAP", "X", 14, [0, 30, 0, 70, 30, 64, 0, 0], (0, 60, 0, 30), 0, 1, (12, 0, 14, 8),
  rng=0, bw=0, fa=0, fd=60, fs=0, fr=30, pmf=40, pdf=1)
P("LASER", "X", 16, [0, 40, 0, 90, 20, 64, 0, 0], (0, 55, 0, 20), 0, 1, (8, 0, 20, 10),
  rng=4, bw=0, fa=0, fd=36, fs=0, fr=20, pmf=-40, pdf=3)
P("POLY BELL", "E", 6, [0, 0, 0, 90, 0, 64, 0, 0], (0, 78, 0, 55), 0, 0, (0, 0, 0, 40),
  rng=5, bw=1, fa=0, fd=100, fs=0, fr=60, pmf=12, pmb=40, pdf=1)
P("GLASS BELL", "E", 5, [1, 0, 0, 100, 0, 80, 0, 0], (0, 85, 0, 60), 0, 0, (0, 20, 14, 50),
  rng=4, bw=1, pwa=-10, fa=0, fd=105, fs=0, fr=60, pmb=26, pdf=1, pdp=1)
P("METAL HIT", "X", 16, [0, 30, 20, 76, 14, 64, 0, 0], (0, 50, 0, 25), 0, 0, (14, 0, 12, 20),
  rng=3, bw=2, fa=0, fd=40, fs=0, fr=20, pmf=14, pmb=70, pdf=3, pdp=3)
P("P5 PLUCK", "U", 12, [0, 60, 0, 50, 22, 64, 6, 0], (0, 45, 0, 20), 40, 0, (0, 30, 10, 30),
  x=(("P_VINT", 30),), bw=0, fa=0, fd=36, fs=0, fr=20)
P("P5 CLAV", "K", 16, [1, 40, 0, 56, 26, 64, 0, 0], (0, 36, 0, 14), 36, 0, (4, 0, 0, 14),
  bw=2, pwa=-36, pwb=-36, fa=0, fd=28, fs=0, fr=14)
P("P5 KEYS", "K", 8, [2, 55, 0, 52, 12, 64, 6, 0], (0, 70, 30, 30), 26, 0, (0, 30, 8, 30),
  x=(("P_VINT", 30),), bw=1, pwa=-6, fa=0, fd=65, fs=20, fr=40)
P("TRI KEYS", "K", 10, [1, 80, 0, 36, 8, 64, 3, 0], (0, 80, 20, 40), 22, 0, (0, 40, 10, 40),
  bw=1, pwa=-20, fa=0, fd=70, fs=10, fr=40)
P("LFO WOBBLE", "B", 0, [0, 60, 0, 42, 40, 50, 0, 10], (0, 80, 100, 20), 10, 1, (6, 0, 0, 0),
  rng=1, bw=1, bm=2, fa=0, fd=80, fs=90, fr=20, pmb=44, pdc=1)
P("NOISE SWEEP", "X", -6, [0, 0, 110, 30, 50, 0, 0, 0], (60, 100, 90, 70), 40, 0, (0, 30, 20, 60),
  fa=70, fd=110, fs=20, fr=60)
P("WIND", "X", -8, [0, 0, 100, 44, 62, 0, 0, 0], (80, 100, 100, 90), 24, 0, (0, 30, 0, 70),
  x=(("P_LRATE", 14), ("P_LD_FLT", 40)), fa=60, fd=100, fs=70, fr=80)
P("ARP PLUCK", "A", 14, [0, 55, 0, 46, 28, 64, 8, 0], (0, 36, 0, 18), 46, 1, (0, 20, 14, 25),
  x=(("P_VINT", 25),), bw=0, fa=0, fd=26, fs=0, fr=14)
# ---- batch 2 (2026-12-02): song-inspired sounds and the Prophet's techniques; by ear, tuned from the technique, not from any patch sheet
P("LETS GO LEAD", "L", -3, [0, 0, 0, 60, 16, 64, 0, 0], (0, 90, 115, 40), 18, 1, (4, 0, 12, 18),
  x=(("P_GLIDE", 6), ("P_VINT", 25)), bw=0, sync=1, fa=0, fd=75, fs=0, fr=30, pmf=30, pdf=1)
P("HELLO SYNC", "L", -4, [0, 0, 0, 58, 18, 64, 0, 0], (2, 100, 120, 40), 16, 1, (4, 0, 14, 20),
  x=(("P_LRATE", 52), ("P_LD_PIT", 6), ("P_GLIDE", 10), ("P_VINT", 25)), rng=3, bw=0, sync=1, fa=0, fd=100, fs=20, fr=30, pmf=36, pdf=1)
P("BURNING LEAD", "L", 7, [2, 70, 0, 66, 34, 64, 12, 0], (2, 60, 100, 30), 22, 1, (10, 30, 12, 14),
  x=(("P_GLIDE", 8), ("P_VINT", 35)), bw=3, pwa=4, pwb=-4, fa=0, fd=65, fs=60, fr=30)
P("BURNING BASS", "B", 9, [1, 55, 0, 34, 28, 50, 0, 0], (0, 55, 60, 14), 36, 1, (8, 0, 0, 0),
  rng=1, bw=2, pwa=-20, pwb=-10, fa=0, fd=45, fs=0, fr=20)
P("DAVIS EYES", "P", -9, [0, 64, 0, 52, 10, 64, 16, 0], (40, 100, 110, 70), 14, 0, (0, 90, 0, 45),
  x=(("P_VINT", 55),), bw=0, fa=30, fd=100, fs=90, fr=70)
P("AIR TONIGHT", "P", -6, [0, 70, 0, 34, 14, 64, 10, 0], (60, 110, 120, 100), 10, 0, (0, 70, 0, 70),
  x=(("P_VINT", 60),), rng=1, bw=0, fa=40, fd=110, fs=80, fr=90)
P("RUN LIKE LEAD", "L", 4, [0, 60, 0, 64, 22, 64, 9, 0], (4, 60, 110, 40), 24, 1, (8, 20, 18, 20),
  x=(("P_GLIDE", 22), ("P_VINT", 35), ("P_LRATE", 48), ("P_LD_PIT", 4)), bw=0, fa=4, fd=60, fs=60, fr=40)
P("RIGHT PLACE", "K", 26, [1, 40, 0, 40, 10, 64, 0, 0], (8, 90, 60, 50), 14, 0, (0, 50, 0, 40),
  bw=1, pwa=-10, fa=0, fd=70, fs=30, fr=40)
P("TELEKON PAD", "P", -1, [2, 70, 0, 48, 18, 64, 20, 0], (50, 100, 110, 90), 18, 0, (6, 100, 0, 50),
  x=(("P_VINT", 60), ("P_LRATE", 15), ("P_LD_SHP", 25)), bw=3, pwa=4, pwb=10, fa=40, fd=100, fs=70, fr=80)
P("PURPLE KEYS", "K", 5, [1, 50, 0, 54, 16, 64, 6, 0], (0, 80, 50, 40), 24, 0, (0, 60, 10, 30),
  x=(("P_VINT", 25),), bw=2, pwa=-14, pwb=14, fa=0, fd=60, fs=30, fr=40)
P("SYNC RESO", "L", -1, [0, 0, 0, 44, 70, 64, 0, 0], (0, 100, 127, 50), 40, 1, (10, 0, 14, 16),
  rng=4, bw=0, sync=1, fa=0, fd=100, fs=30, fr=30, pmf=22, pdf=1)
P("SYNC GROWL", "L", 2, [1, 0, 0, 52, 30, 64, 0, 20], (0, 70, 100, 20), 20, 1, (12, 0, 10, 14),
  rng=3, bw=0, sync=1, fa=0, fd=60, fs=20, fr=20, pmf=44, pdf=1, pdp=1)
P("SYNC BASS", "B", 0, [0, 0, 0, 40, 34, 50, 0, 10], (0, 60, 70, 14), 30, 1, (6, 0, 0, 0),
  rng=1, bw=0, sync=1, fa=0, fd=50, fs=0, fr=20, pmf=30, pdf=1)
P("BRASS SWELL", "R", -10, [0, 64, 0, 36, 18, 64, 9, 0], (40, 90, 110, 50), 40, 0, (0, 40, 0, 30),
  x=(("P_VINT", 40),), fa=50, fd=90, fs=70, fr=40)
P("BRASS FALL", "R", -3, [0, 64, 0, 44, 16, 64, 8, 0], (0, 80, 80, 30), 30, 0, (0, 30, 10, 25),
  x=(("P_VINT", 40),), fa=0, fd=55, fs=40, fr=30, pmf=-10, pdf=3)
P("OCTAVE BRASS", "R", -9, [0, 70, 0, 42, 16, 64, 5, 0], (10, 80, 100, 40), 36, 0, (0, 40, 0, 20),
  x=(("P_VINT", 40),), rng=1, bw=0, fa=5, fd=70, fs=60, fr=40)
P("STRING ENSEMBLE", "S", -9, [2, 64, 0, 58, 8, 64, 16, 0], (60, 110, 120, 90), 4, 0, (0, 100, 0, 50),
  x=(("P_VINT", 60), ("P_LRATE", 22), ("P_LD_SHP", 28)), bw=3, pwa=8, pwb=-8, fa=0, fd=0, fs=127, fr=0)
P("SLOW STRINGS", "S", -4, [2, 64, 0, 50, 8, 64, 14, 0], (100, 110, 120, 100), 8, 0, (0, 90, 0, 70),
  x=(("P_VINT", 60), ("P_LRATE", 14), ("P_LD_SHP", 30)), bw=3, pwa=6, pwb=-6, fa=60, fd=110, fs=100, fr=90)
P("SOLO STRING", "S", -2, [0, 50, 0, 60, 10, 64, 8, 0], (30, 80, 120, 60), 8, 1, (0, 20, 10, 40),
  x=(("P_LRATE", 52), ("P_LD_PIT", 5), ("P_GLIDE", 10), ("P_VINT", 35)), bw=0, fa=20, fd=80, fs=100, fr=50)
P("GLASS PAD", "P", -14, [1, 0, 0, 60, 14, 64, 0, 0], (60, 100, 110, 90), 6, 0, (0, 80, 0, 60),
  bm=2, bw=1, pdp=1, pmb=30, fa=40, fd=100, fs=80, fr=80)
P("CHOIR", "V", -14, [1, 30, 20, 46, 40, 64, 6, 0], (70, 100, 110, 90), 10, 0, (0, 60, 0, 60),
  x=(("P_LRATE", 38), ("P_LD_FLT", 10), ("P_VINT", 50)), bw=2, pwa=-4, fa=40, fd=100, fs=80, fr=70)
P("SUB BASS", "B", -6, [1, 100, 0, 30, 10, 40, 0, 0], (0, 70, 110, 16), 10, 1, (0, 0, 0, 0),
  rng=1, bw=1, fa=0, fd=40, fs=60, fr=20)
P("SLAP BASS", "B", 14, [0, 70, 0, 28, 36, 60, 6, 10], (0, 40, 40, 10), 55, 1, (6, 0, 0, 0),
  rng=1, bw=0, fa=0, fd=30, fs=0, fr=14)
P("ACID POLY", "B", 10, [0, 60, 0, 30, 70, 50, 0, 30], (0, 55, 40, 12), 50, 1, (14, 0, 0, 0),
  x=(("P_GLIDE", 12),), rng=1, bw=0, fa=0, fd=38, fs=0, fr=14)
P("P5 HARP", "U", 32, [2, 55, 0, 60, 14, 64, 4, 0], (0, 50, 0, 40), 20, 0, (0, 50, 16, 50),
  bw=1, pwa=-10, fa=0, fd=40, fs=0, fr=30)
P("KOTO", "U", 6, [0, 10, 0, 80, 8, 64, 0, 0], (0, 48, 0, 30), 10, 0, (0, 30, 14, 40),
  rng=3, bw=1, fa=0, fd=40, fs=0, fr=30, pmb=24, pdf=1)
P("MARIMBA", "M", 10, [1, 60, 0, 54, 0, 64, 0, 0], (0, 40, 0, 24), 28, 0, (0, 20, 0, 35),
  rng=4, bw=1, fa=0, fd=24, fs=0, fr=20, pmf=8, pdf=1)
P("VIBES", "M", 11, [1, 70, 0, 60, 0, 64, 6, 0], (0, 95, 0, 60), 0, 0, (0, 20, 10, 50),
  x=(("P_LRATE", 36), ("P_LD_AMP", 40)), rng=4, bw=1, fa=0, fd=60, fs=0, fr=30)
P("E PIANO", "K", 9, [0, 40, 0, 70, 0, 64, 3, 0], (0, 80, 0, 45), 14, 0, (0, 60, 0, 30),
  rng=4, bw=1, fa=0, fd=55, fs=0, fr=30, pmb=18, pdf=1)
P("PULSE ORGAN", "O", -14, [1, 60, 0, 100, 0, 64, 2, 0], (0, 10, 127, 10), 0, 0, (0, 60, 0, 20),
  x=(("P_LRATE", 52), ("P_LD_PIT", 3)), rng=4, bw=2, fa=0, fd=60, fs=127, fr=30)
P("POLY SIREN", "X", -13, [0, 0, 0, 80, 20, 64, 0, 0], (5, 50, 127, 40), 0, 1, (0, 0, 14, 30),
  rng=4, bw=1, bm=2, fa=0, fd=60, fs=127, fr=30, pmb=100, pdf=1)
P("SCI FI", "X", -24, [0, 50, 10, 70, 40, 64, 20, 0], (20, 100, 90, 80), 0, 0, (0, 40, 20, 50),
  rng=5, bw=0, fa=0, fd=60, fs=60, fr=40, pmb=90, pdf=3, pdp=3)
P("SWEEP DOWN", "X", -1, [2, 50, 0, 100, 40, 0, 12, 0], (0, 110, 0, 80), -50, 0, (0, 40, 0, 50),
  bw=3, fa=0, fd=100, fs=0, fr=60)
P("POLY KICK", "D", 22, [0, 0, 0, 28, 0, 0, 0, 0], (0, 50, 0, 20), 10, 1, (8, 0, 0, 0),
  fa=0, fd=14, fs=0, fr=14, pmf=60, pdf=1)
P("POLY SNARE", "D", 16, [1, 0, 90, 70, 10, 0, 0, 0], (0, 32, 0, 14), 30, 1, (6, 0, 0, 12),
  pwa=-20, fa=0, fd=20, fs=0, fr=14, pmf=40, pdf=1)
P("NOISE TOM", "D", 12, [0, 0, 40, 40, 30, 64, 0, 0], (0, 50, 0, 30), 0, 1, (0, 0, 0, 14),
  fa=0, fd=36, fs=0, fr=30, pmf=30, pdf=1)
P("ARP SAW", "A", 13, [0, 50, 0, 54, 24, 64, 10, 0], (0, 36, 0, 18), 40, 1, (0, 20, 16, 25),
  fa=0, fd=28, fs=0, fr=20)
P("ARP SYNC", "A", 6, [0, 0, 0, 56, 22, 64, 0, 0], (0, 40, 0, 18), 20, 1, (0, 10, 16, 25),
  rng=0, bw=0, sync=1, fa=0, fd=30, fs=0, fr=20, pmf=30, pdf=1)
P("CHOP BASS", "B", 2, [1, 50, 0, 40, 30, 50, 0, 0], (0, 70, 100, 16), 10, 1, (6, 0, 0, 0),
  rng=1, bw=2, bm=2, fa=0, fd=60, fs=80, fr=20, pmb=80, pdc=1)
P("FLUTE", "W", 37, [1, 0, 15, 40, 10, 64, 0, 0], (25, 60, 100, 40), 0, 1, (0, 20, 10, 40),
  x=(("P_LRATE", 55), ("P_LD_PIT", 4), ("P_VINT", 25)), pwa=-50, fa=0, fd=60, fs=60, fr=30)
P("INIT", "N", 0, [0, 64, 0, 90, 20, 64, 8, 0], (0, 64, 127, 30), 0, 0, (0, 0, 0, 0),
  bw=0, fa=0, fd=60, fs=127, fr=30)
assert len(PRESETS) <= 128


# ---- the first law's presets in the Prophet-600's (the engine's laws since the P600 import) ----------------------------------------
import math
AN_RNG = [0, -12, 5, 7, 12, 19, 24, -5]
A_MAP = {0: 1, 1: 4, 2: 5}
B_MAP = {0: 1, 1: 2, 2: 4, 3: 5, 4: 6, 5: 3}
def legacy(p):
    X = p["X"]
    e = list(p["e"])
    ktr_old, cut_old = e[5], e[3]
    e[0] = A_MAP[e[0]]
    e[5] = round(ktr_old * 0.424)
    e[3] = max(0, cut_old - round(24 * ktr_old / 256))
    pmf, pmb = X["pmf"], X["pmb"]
    pdf, pdp, pdc = X["pdf"], X["pdp"], X["pdc"]
    def st_of(a):                                   # the first law's pitch change in semitones for a factor a on the step
        return 12 * math.log2(max(1 + 2 * a, 0.05))
    if pmf:
        if pdf:
            amt = round(st_of(pmf / 64) * 128 / 60)
        elif pdp:
            amt = round(pmf * 1.111)
        else:
            amt = round(pmf * 0.63)
    else:
        amt = 0
    if pmb:
        if pdf:
            bm = round(st_of(pmb / 128) * 127 / 48)
        elif pdp:
            bm = round(pmb * 0.556)
        else:
            bm = round(pmb * 0.62)
    else:
        bm = 0
    Y = dict(af=24, bf=24 + AN_RNG[X["rng"]], bw=B_MAP[X["bw"]], bm=X["bm"], sync=X["sync"], pdf=pdf, pdp=pdp, pdc=pdc,
             fa=X["fa"], fd=X["fd"], fs=X["fs"], fr=X["fr"], pmb=max(0, min(127, bm)), pwb=X["pwb"], pwa=X["pwa"],
             pmf=max(-128, min(127, amt)), full=0)
    return dict(p, e=e), Y

# ---- Prophet-600 patches (Guru-600's sounds 101..200 and 231..255, tools/prophet_p600.json): the same parameters, field for field --------
FAM_T = {"Pad": "P", "Lead": "L", "Bass": "B", "Bells": "E", "Piano": "K", "Brass": "R", "Natural instruments": "W", "Effects": "X", "Stabs": "K",
         "FX": "X", "Percussion": "D", "Sequence": "A", "Pluck": "U", "": "N"}
def p600_presets():
    out = []
    names = set(p["name"] for p in PRESETS)
    for q in json.load(open(os.path.join(HERE, "prophet_p600.json"))):
        x = q["x"]
        nm = re.sub(r"[^A-Z0-9 &'.!+-]", "", q["full"].upper())[:15].rstrip()
        if nm in names:
            nm = (nm[:12] + " P6")[:15]
        names.add(nm)
        e = q["e"]
        dst = x["pm"][2]
        row = dict(name=nm, t=FAM_T.get(q["fam"], "N"), trim=0, e=[e[0], e[6], 0, e[4], e[5], [0, 64, 127][min(x["kbd"], 2)], round(x["fine"] * 100 / 127), 0],
                   env=tuple(q["env"]), fenv=e[7], mono=q["mono"], fx=(0, 0, 0, 0), x=())
        Y = dict(af=e[1], bf=e[3], bw=e[2], bm=0, sync=1 if x["sync"] else 0, pdf=dst & 1, pdp=(dst >> 2) & 1, pdc=(dst >> 1) & 1,
                 fa=x["fenv"][0], fd=x["fenv"][1], fs=x["fenv"][2], fr=x["fenv"][3], pmb=x["pm"][1], pwb=x["pw"][1] - 64, pwa=x["pw"][0] - 64,
                 pmf=x["pm"][0], full=1, lrate=x["lfo"][0], lwave=x["lfo"][1], ldpit=x["lfod"][0], ldshp=x["lfod"][1], ldflt=x["lfod"][2],
                 ldamp=x["lfoamp"], glide=x["glide"], vint=24, uni=1 if x["unison"] else 0, detune=x["detune"], src=q["src"], n=q["n"])
        out.append((row, Y))
    return out

TRIMS = {}
if os.path.exists(os.path.join(HERE, "prophet_trims.json")):
    TRIMS = json.load(open(os.path.join(HERE, "prophet_trims.json")))

REVIEW = json.load(open(os.path.join(HERE, "prophet_review.json"))) if os.path.exists(os.path.join(HERE, "prophet_review.json")) else {}
import prophet_sheets
def sheet_presets():
    return prophet_sheets.sheet_presets()
def all_presets():
    first = [legacy(p) for p in PRESETS if p["name"] != "INIT"]
    init = [legacy(p) for p in PRESETS if p["name"] == "INIT"]
    items = first + p600_presets() + sheet_presets() + init
    for row, Y in items:
        row["trim"] = TRIMS.get(row["name"], row["trim"])
        for pn, v in REVIEW.get(row["name"], []):                       # the preset review (2026-12-02, tools/apply_review.py): VINT / DRIFT
            x = [t for t in row["x"] if t[0] != pn]
            if len(x) < 4:
                row["x"] = tuple(x) + ((pn, v),)
    return items

# ---- the header's decoder ---------------------------------------------------------------------------------------------
def decode(path):
    src = open(path).read()
    arrs = {}
    for m in re.finditer(r"static const (?:char|uint8_t) (\w+)\[(\d+)\](?: YEHNAH_RES)? = \{(.*?)\};", src, re.S):
        arrs[m.group(1)] = bytes(int(x) for x in m.group(3).replace("\n", " ").split(",") if x.strip())
    out = []
    for m in re.finditer(r"#define (\w+)_NP (\d+)", src):
        sym, n = m.group(1), int(m.group(2))
        pk = arrs[sym + "_PK"]
        rb, nc = pk[0], pk[1]
        cols = [(pk[2 + 2 * i], pk[3 + 2 * i]) for i in range(nc)]
        data = pk[2 + 2 * nc:]
        pool = arrs[G.group(sym)]
        rows = []
        for r in range(n):
            full = G.unpack(cols, rb, data, r)
            off = full[0] | full[1] << 8
            nm = pool[off:pool.index(0, off)]
            rows.append((nm, full[2:]))
        out.append((sym, rows))
    return out

def row_of(p):
    pid = lambda n: PID[n] + 1
    x = [0] * 8
    for i, (n, v) in enumerate(p["x"]):
        x[2 * i], x[2 * i + 1] = pid(n), v
    b = list(p["e"]) + list(p["env"]) + [p["fenv"], p["mono"]] + [v + 1 for v in p["fx"]] + [0] + x
    return p["name"].encode(), [v & 255 for v in b]

def write_bin(recs, path):
    with open(path, "wb") as f:
        for sym, rows in recs:
            f.write(sym.encode().ljust(16, b"\0") + struct.pack("<I", len(rows)))
            for nm, r in rows:
                f.write(nm.ljust(16, b"\0") + bytes(r))

def data_header():
    items = all_presets()
    h = ("/* generated by tools/prophet_presets.py: PROPHET's presets' packed extras (prophet_x_t), sound types and trims, a preset by its position\n"
         " * (the rows themselves, in preset_pack.h). Do not edit. */\n")
    h += "/* (2026-12-12) the rows as bytes, prophet_x_t's order, int8: the first 21 of its 27 (a row 21 B) are the resource region's (app/res/mkres.py TABLES, read through YH_TAB; the region has 110 B left), the last 6 stay in the image: 4.4 KB out of the app slot */\n"
    h += "static const int8_t PROPHET_XB[PROPHET_NP * 21] = {\n"
    keys = ["af", "bf", "bw", "bm", "sync", "pdf", "pdp", "pdc", "fa", "fd", "fs", "fr", "pmb", "pwb", "pwa", "pmf", "full", "lrate", "lwave", "ldpit",
            "ldshp", "ldflt", "ldamp", "glide", "vint", "uni", "detune"]
    tail = ""
    for row, Y in items:
        vals = [Y.get(k, 0) for k in keys]
        assert all(-128 <= v <= 127 for v in vals), (row["name"], vals)
        h += "    %s,   /* %s */\n" % (", ".join(str(v) for v in vals[:21]), row["name"])
        tail += "    %s,\n" % ", ".join(str(v) for v in vals[21:])
    h += "};\nstatic const int8_t PROPHET_XT[PROPHET_NP * 6] = {\n" + tail
    h += "};\nstatic const char PROPHET_PT[] = \"%s\";\n" % "".join(r["t"] for r, _ in items)
    h += "static const int8_t PROPHET_TRIM[PROPHET_NP] = {%s};\n" % ", ".join(str(r["trim"]) for r, _ in items)
    return h

def main():
    hdr = os.path.join(YH, "preset_pack.h")
    recs = [r for r in decode(hdr) if r[0] != "PROPHET"]
    check = "--check" in sys.argv
    if not check:
        recs.append(("PROPHET", [row_of(r) for r, _ in all_presets()]))
    with tempfile.TemporaryDirectory() as d:
        write_bin(recs, d + "/presets.bin")
        G.main(d, d)
        new = open(d + "/preset_pack.h").read()
    if check:
        print("repack identical:", new == open(hdr).read())
        return
    open(hdr, "w").write(new)
    open(os.path.join(YH, "prophet_data.h"), "w").write(data_header())
    print("PROPHET: %d presets" % len(all_presets()))

main()
