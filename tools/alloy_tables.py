#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ALLOY's wavetable (2026-12-09, stage 3): app/yh/alloy_table.h. Our own table, built additively from eight key spectra (the numpy sketch of
tools/sketches/wavetable_sketch.py: sine, triangle, saw, a vowel-like pair of humps, hollow odd-only, a comb, a bright hump, a thin pulse), 8 frames (the key spectra) of 256
samples, int16, in two band-limited copies (at most 48 and 12 harmonics) for the low and the high notes. usage: tools/alloy_tables.py"""
import os, numpy as np
NF, MIPS, LENS = 8, (24, 12, 6), (256, 128, 64)
KEYP = (0.00, 0.14, 0.28, 0.42, 0.56, 0.70, 0.84, 1.00)               # one frame a key spectrum: linear between frames is linear between the spectra
def amps(p, K):
    k = np.arange(1, K + 1, dtype=float)
    keys = [(0.00, (k == 1) * 1.0), (0.14, np.where(k % 2 == 1, 1 / k**2, 0)), (0.28, 1 / k),
            (0.42, (1 / k) * (1 + 5 * np.exp(-((k - 5) / 1.2)**2) + 4 * np.exp(-((k - 9) / 1.4)**2))),
            (0.56, np.where(k % 2 == 1, 1 / k, 0.0)), (0.70, np.where(k % 3 == 1, 1 / k**0.7, 0.04 / k)),
            (0.84, (1 / k) * (0.6 + 7 * np.exp(-((k - 14) / 3.0)**2))), (1.00, 1 / k**0.45)]
    for (a, A), (b, B) in zip(keys, keys[1:]):
        if a <= p <= b:
            t = (p - a) / (b - a); r = (1 - t) * A + t * B; return r / np.sqrt((r**2).sum())
    return keys[-1][1]
def table(K, L):
    ph = np.arange(L) / L * 2 * np.pi; k = np.arange(1, K + 1); T = np.zeros((NF, L))
    for f in range(NF):
        T[f] = (amps(KEYP[f], K)[:, None] * np.sin(np.outer(k, ph))).sum(0)
    return T

# bank 2 (2026-12-11): VOCAL (three vowel frames), DIGITAL (two stepped, PPG-like frames), METAL (a bell-like cluster) and SYNC (two hard-sync saws), eight frames, in the same three band-limited copies.
# Each frame is a complex harmonic spectrum c[k] (k = 1..24); the copy for K harmonics keeps k <= K.
def spec_add(a, ph=None):
    k = np.arange(1, 25); c = np.zeros(25, complex)
    A = a(k.astype(float)); c[1:] = A * np.exp(1j * (0 if ph is None else ph(k.astype(float))))
    return c
def hump(k, centres, widths, gains, floor):
    r = floor * np.ones_like(k)
    for c, w, g in zip(centres, widths, gains):
        r = r + g * np.exp(-((k - c) / w)**2)
    return r
def spec_time(fn):
    n = 4096; x = fn(np.arange(n) / n); X = np.fft.rfft(x) / n * 2
    c = np.zeros(25, complex); c[1:] = X[1:25] * 1j      # (sin-phase convention of the additive frames: sum Re(c e^{ik ph}))
    return c
def sync(r):
    return lambda u: 2 * ((u * r) % 1.0) - 1 + 0 * u
FR2 = [spec_add(lambda k: hump(k, (1, 2, 3), (0.5, 0.6, 0.7), (1.0, 0.9, 0.35), 0.004)),                                  # OO: three low harmonics, hollow and round
       spec_add(lambda k: (1 / k**0.5) * hump(k, (5, 9), (0.8, 1.0), (7, 5), 0.03)),                                      # AH: two sharp formant peaks, nasal
       spec_add(lambda k: hump(k, (2, 3, 16, 18), (0.6, 0.6, 1.2, 1.2), (1.0, 0.5, 1.0, 0.9), 0.01)),                    # EE: a low pair and a bright pair, the middle hollow
       spec_add(lambda k: np.where(k % 2 == 1, 1.0, 0.0) / k**0.15),                                                      # DIGITAL 1: odd harmonics, nearly flat: a buzzy square
       spec_add(lambda k: hump(k, (1, 13, 14, 15), (0.5, 0.7, 0.7, 0.7), (1.0, 0.8, 1.0, 0.8), 0.0)),                    # DIGITAL 2: the fundamental and a band of highs, hollow between
       spec_add(lambda k: hump(k, (5, 6, 7, 11, 13), (0.4,) * 5, (1.0, 0.9, 1.0, 0.8, 0.7), 0.0) + 0.0 * k),             # METAL: a bell-like cluster, no fundamental
       spec_time(sync(2.5)), spec_time(sync(5.5))]                                                                         # SYNC
def bank2(out):
    for m, (K, ln) in enumerate(zip(MIPS, LENS)):
        ph = np.arange(ln) / ln * 2 * np.pi; T = np.zeros((NF, ln))
        for f, c in enumerate(FR2):
            for k in range(1, K + 1):
                T[f] += (c[k] * np.exp(1j * k * ph)).real
        for f in range(NF):
            r = np.sqrt((T[f]**2).mean()); T[f] *= min(0.30 / r, 0.95 / abs(T[f]).max())
        out.append("static const int16_t AL_TAB%d[%d][%d] = {\n" % (3 + m, NF, ln))
        for f in range(NF):
            out.append("{" + ",".join(str(int(round(v * 32767))) for v in T[f]) + "},\n")
        out.append("};\n")
def spec_time_w(fn, K):
    n = 8192; x = fn(np.arange(n) / n); X = np.fft.rfft(x) / n * 2
    c = np.zeros(K + 1, complex); c[1:] = X[1:K + 1] * 1j
    return c
def bank2_wide():
    # (2026-12-15) bank 1's low-note copy: 512 samples, 48 harmonics for the two SYNC frames (a saw's 1/k spectrum), the six recipe frames as they are (24 harmonics at most)
    K, ln = 48, 512
    ph = np.arange(ln) / ln * 2 * np.pi; T = np.zeros((NF, ln))
    for f, c in enumerate(FR2):
        if f >= 6:
            c = spec_time_w(sync(2.5 if f == 6 else 5.5), K)
        for k in range(1, K + 1):
            if k < len(c):
                T[f] += (c[k] * np.exp(1j * k * ph)).real
    for f in range(NF):
        r = np.sqrt((T[f]**2).mean()); T[f] *= min(0.30 / r, 0.95 / abs(T[f]).max())
    o = ["/* generated by tools/alloy_tables.py: bank 1's 512-sample copy (48 harmonics in the SYNC frames), read from the image, not the resource region. Do not edit. */\n",
         "static const int16_t AL_TAB8[%d][512] = {\n" % NF]
    for f in range(NF):
        o.append("{" + ",".join(str(int(round(v * 32767))) for v in T[f]) + "},\n")
    o.append("};\n")
    return o
def main():
    out = ["/* generated by tools/alloy_tables.py: ALLOY's wavetable, %d frames (the key spectra), int16, three band-limited copies: at most 24, 12 and 6 harmonics, of 256, 128 and 64 samples. Do not edit. */\n" % NF,
           "#define AL_TNF %d\n" % NF]
    for m, (K, ln) in enumerate(zip(MIPS, LENS)):
        T = table(K, ln)
        for f in range(NF):                                       # equal RMS (0.30 of full scale) a frame, held under a peak of 0.95
            r = np.sqrt((T[f]**2).mean()); T[f] *= min(0.30 / r, 0.95 / abs(T[f]).max())
        out.append("static const int16_t AL_TAB%d[%d][%d] = {\n" % (m, NF, ln))
        for f in range(NF):
            out.append("{" + ",".join(str(int(round(v * 32767))) for v in T[f]) + "},\n")
        out.append("};\n")
    T = table(48, 512)                                            # (2026-12-15) bank 0's low-note mip: 48 harmonics of 512 samples, for notes under 437 Hz (the 24-harmonic copy stopped a 110 Hz note at 2.6 kHz)
    for f in range(NF):
        r = np.sqrt((T[f]**2).mean()); T[f] *= min(0.30 / r, 0.95 / abs(T[f]).max())
    out.append("static const int16_t AL_TAB6[%d][512] = {\n" % NF)
    for f in range(NF):
        out.append("{" + ",".join(str(int(round(v * 32767))) for v in T[f]) + "},\n")
    out.append("};\n")
    T = table(96, 1024)                                           # (2026-12-15) bank 0's lowest copy: 96 harmonics of 1024 samples, for notes under 219 Hz
    for f in range(NF):
        r = np.sqrt((T[f]**2).mean()); T[f] *= min(0.30 / r, 0.95 / abs(T[f]).max())
    out.append("static const int16_t AL_TAB7[%d][1024] = {\n" % NF)
    for f in range(NF):
        out.append("{" + ",".join(str(int(round(v * 32767))) for v in T[f]) + "},\n")
    out.append("};\n")
    bank2(out)
    path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "app", "yh", "alloy_table.h")
    open(os.path.join(os.path.dirname(path), "alloy_table2.h"), "w").write("".join(bank2_wide()))
    open(path, "w").write("".join(out)); print("alloy_table.h: %d B of tables" % (2 * sum(NF * ln * 2 for ln in LENS)))
main()
