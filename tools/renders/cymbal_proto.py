#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline prototypes of synthesised cymbals (2026-12-02), made before any engine code: the recipes of the guides, in numpy, so the
user can hear whether the recipe is worth building into DRUM's synth kits (DRUM-X's one METAL oscillator and noise did not convince).
  FM  Gordon Reid, Sound on Sound Synth Secrets, "Synthesizing Realistic Cymbals" (2002): a 1 kHz pulse FM-ing a 2.5 kHz square at full
      depth; a 'ping' path (band-pass swept down to 1 kHz over 0.2 s) and a 'tail' path (12 dB high-pass 2.64 kHz opened over 200 ms
      and closed over 3.7 s), the tail louder than the ping; an output decay of ~0.75 s (the ride; a crash is longer).
  808 six square oscillators at inharmonic frequencies, two band-pass paths with their own decays, a high-pass on the sum (Cherry Audio's
      TR-808 cymbal notes; Mode Audio, Massive Drum Design 3; James Clark, Nord Modular book 5.3). The TR-808's own six: 205.3 304.4
      369.6 522.7 540.0 800.0 Hz, raised here (x4, x8) to the 1-6 kHz the other guides give.
usage: tools/renders/cymbal_proto.py OUTDIR      (numpy only)"""
import os, sys, wave
import numpy as np

FS = 44100


def biquad(x, kind, f, q, db=0.0):
    """RBJ biquad, the cutoff f a number or an array (per sample)"""
    n = len(x); y = np.zeros(n); f = np.broadcast_to(np.asarray(f, float), (n,)); x1 = x2 = y1 = y2 = 0.0
    for i in range(n):
        w = 2 * np.pi * min(f[i], 0.45 * FS) / FS; c, s = np.cos(w), np.sin(w); a = s / (2 * q)
        if kind == "lp": b0, b1, b2 = (1 - c) / 2, 1 - c, (1 - c) / 2
        elif kind == "hp": b0, b1, b2 = (1 + c) / 2, -(1 + c), (1 + c) / 2
        else: b0, b1, b2 = a, 0.0, -a                                   # bp, constant 0 dB peak
        a0, a1, a2 = 1 + a, -2 * c, 1 - a
        v = (b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0
        x2, x1, y2, y1 = x1, x[i], y1, v; y[i] = v
    return y


def env_ad(n, a, d):
    t = np.arange(n) / FS; return np.minimum(t / max(a, 1e-4), 1.0) * np.exp(-t / d)


def square(f, n, ov=4, pw=0.5):
    """a band-limited-enough square: made at ov x the rate, then low-passed by averaging"""
    t = np.arange(n * ov) / (FS * ov); ph = (t * f) % 1.0
    return np.mean(np.where(ph < pw, 1.0, -1.0).reshape(n, ov), axis=1)


def fm(n, fm_hz=1000.0, fc_hz=2500.0, depth=6.0, ov=4):
    t = np.arange(n * ov) / (FS * ov); ph_m = (t * fm_hz) % 1.0; mod = np.where(ph_m < 0.3, 1.0, -1.0)   # a pulse
    ph = np.cumsum(fc_hz * (1.0 + depth * 0.5 * mod)) / (FS * ov); sq = np.where(ph % 1.0 < 0.5, 1.0, -1.0)
    return np.mean(sq.reshape(n, ov), axis=1)


def sos_cymbal(length, decay, tail_decay, ping=0.5, hp_peak=9000.0, seed=1):
    n = int(length * FS); t = np.arange(n) / FS; src = fm(n)
    # the ping: 24 dB band-pass swept down to 1 kHz over 0.2 s
    sweep = 1000.0 + 6000.0 * np.exp(-t / 0.07)
    p = biquad(biquad(src, "bp", sweep, 2.5), "bp", sweep, 2.5) * env_ad(n, 0.0005, 0.2)
    # the tail: 12 dB high-pass 2.64 kHz opened over 200 ms, closed over the tail time
    open_ = np.where(t < 0.2, t / 0.2, np.exp(-(t - 0.2) / (tail_decay / 3.0)))
    hp = 2640.0 + (hp_peak - 2640.0) * open_
    tl = biquad(src, "hp", hp, 0.8) * env_ad(n, 0.0008, tail_decay / 3.0)
    out = (ping * p + 1.0 * tl) * env_ad(n, 0.0003, decay)
    return out


def six_square(length, base, ratios, decay_lo, decay_hi, mix_hi=0.6, hp=5000.0):
    n = int(length * FS); s = sum(square(base * r, n) for r in ratios) / len(ratios)
    hi = biquad(s, "bp", 7100.0, 1.6) * env_ad(n, 0.0004, decay_hi)          # the brief bright burst
    lo = biquad(s, "bp", 3440.0, 1.2) * env_ad(n, 0.0004, decay_lo)          # the body
    return biquad(mix_hi * hi + lo, "hp", hp, 0.7)


def stick(n, level=0.5, seed=3):
    r = np.random.default_rng(seed); z = r.standard_normal(n); return level * biquad(z, "hp", 5000.0, 0.7) * env_ad(n, 0.0002, 0.012)


def write(path, x):
    x = x / (np.sqrt((x ** 2).mean()) + 1e-9) * 0.1; x = x / max(1.0, np.abs(x).max() / 0.95)
    w = wave.open(path, "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(FS); w.writeframes((x * 32767).astype(np.int16).tobytes()); w.close()


if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    R808 = [205.3, 304.4, 369.6, 522.7, 540.0, 800.0]
    n = int(3.0 * FS)
    V = {
        "ride-sos-fm":     sos_cymbal(3.0, 0.75, 3.7),
        "crash-sos-fm":    sos_cymbal(3.4, 1.6, 3.7, ping=0.3, hp_peak=11000.0) + 0.0,
        "ride-808-x8":     six_square(3.0, 8.0, R808, 0.55, 0.25, 0.5, 3500.0),
        "crash-808-x8":    six_square(3.4, 8.0, R808, 1.5, 0.6, 0.7, 4000.0),
        "crash-808-x4":    six_square(3.4, 4.0, R808, 1.5, 0.6, 0.7, 3000.0),
    }
    for k, x in V.items():
        x = x[: n if "ride" in k else int(3.4 * FS)].copy(); x[: len(stick(len(x)))] += stick(len(x)) * (0.6 if "crash" in k else 0.25)
        write(os.path.join(out, k + ".wav"), x); print(k)
