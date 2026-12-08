#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Cymbal sample candidates for DRUM's SMPL machine (2026-12-02; a candidate study, nothing is built into the firmware).
Source: Karoryfer Samples' Big Rusty Drums, CC0 (github.com/sfzinstruments/karoryfer.big-rusty-drums, LICENSE: CC0-1.0), the same library as
the kick / snare / hat / tom already in app/yh/drum_smpl_data.h. Each FLAC (close mic, one velocity layer, the first round robin) is mixed to
mono, low-passed and decimated by an exact factor (44.1 kHz / 2 = 22.05 kHz, / 3 = 14.7 kHz), cut to LEN seconds with a cosine fade over its last
FADE seconds, scaled to peak 0.9, encoded as IMA ADPCM as drum_smpl_data.h has it (4 header bytes: predictor int16 LE, step index, 0; then the
nibbles, low first), and decoded again with drum_smpl.c's own arithmetic: the WAV is what the device would play.
usage: tools/cymbal_samples.py FLAC_DIR OUT_DIR      (needs numpy and soundfile)"""
import glob, os, sys, wave
import numpy as np
import soundfile as sf

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
        157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411,
        1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493,
        10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]


def decimate(x, k, fs=44100):
    """FFT low-pass at 0.45 of the new rate, then every k-th sample"""
    n = len(x); X = np.fft.rfft(x); f = np.fft.rfftfreq(n, 1.0 / fs); cut = 0.45 * fs / k
    X[f > cut] = 0
    return np.fft.irfft(X, n)[::k]


def encode(y):
    """16-bit samples -> drum_smpl_data.h's IMA ADPCM bytes (the decoder's own predictor, so no drift)"""
    pred = int(y[0]); idx = 0; out = bytearray([pred & 255, (pred >> 8) & 255, idx, 0]); nib = []
    for s in y[1:]:
        st = STEP[idx]; d = int(s) - pred; c = 0
        if d < 0: c = 8; d = -d
        if d >= st: c |= 4; d -= st
        if d >= st >> 1: c |= 2; d -= st >> 1
        if d >= st >> 2: c |= 1
        df = st >> 3
        if c & 4: df += st
        if c & 2: df += st >> 1
        if c & 1: df += st >> 2
        pred += -df if c & 8 else df; pred = max(-32768, min(32767, pred)); idx = max(0, min(88, idx + IDX[c])); nib.append(c)
    if len(nib) & 1: nib.append(0)
    for i in range(0, len(nib), 2): out.append(nib[i] | nib[i + 1] << 4)
    return bytes(out)


def decode(b, n):
    pred = int.from_bytes(b[0:2], "little", signed=True); idx = b[2]; y = [pred]
    for i in range(n - 1):
        c = (b[4 + (i >> 1)] >> 4) if i & 1 else (b[4 + (i >> 1)] & 15)
        st = STEP[idx]; df = st >> 3
        if c & 4: df += st
        if c & 2: df += st >> 1
        if c & 1: df += st >> 2
        pred += -df if c & 8 else df; pred = max(-32768, min(32767, pred)); idx = max(0, min(88, idx + IDX[c])); y.append(pred)
    return np.array(y, dtype=np.int16)


def build(path, k, length, fade):
    x, fs = sf.read(path); x = x.mean(1) if x.ndim > 1 else x
    x = x[: int(length * fs) + 4410]; y = decimate(x, k, fs); rate = fs // k; n = int(length * rate); y = y[:n]
    nf = int(fade * rate); w = np.ones(n); w[n - nf:] = 0.5 * (1 + np.cos(np.linspace(0, np.pi, nf))); y = y * w
    y = y / np.abs(y).max() * 0.9; y16 = np.round(y * 32767).astype(np.int16); b = encode(y16)
    return rate, y16, b, decode(b, len(y16))


def wav(path, rate, y):
    w = wave.open(path, "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes(y.tobytes()); w.close()


if __name__ == "__main__":
    src, out = sys.argv[1], sys.argv[2]; os.makedirs(out, exist_ok=True)
    for f in sorted(sorted(glob.glob(os.path.join(src, "*.flac")) + glob.glob(os.path.join(src, "*.wav")))):
        nm = os.path.splitext(os.path.basename(f))[0]
        for k, length, fade in ((2, 2.2, 1.2), (2, 1.5, 0.8), (3, 2.2, 1.2)):
            rate, y16, b, dec = build(f, k, length, fade); tag = "%s-%dk-%.1fs" % (nm, round(rate / 1000), length)
            wav(os.path.join(out, tag + ".wav"), rate, dec); print("%-34s %6d B ADPCM" % (tag, len(b)))
