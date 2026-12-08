#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The two cymbal samples of DRUM's SMPL machine (key-mapped kit, phase 2): tools/cymbals/crash.wav and ride.wav -> IMA ADPCM arrays SM_CRASH and
SM_RIDE at the end of app/yh/drum_smpl_data.h (the samples mkres.py puts in the resource region). Sources, both CC0: the crash is Virtuosity Drums'
overhead crash, velocity layer 3, round robin 1 (48 kHz / 2 = 24 kHz, 2.0 s, a 0.8 s fade); the ride is Big Rusty's ride (overhead mic, velocity
layer 6, 1.5 s at 22.05 kHz, a 0.6 s fade); both made by tools/cymbal_samples.py (build(path, 2, length, fade)), decoded with drum_smpl.c's own arithmetic
into these WAVs (what the device plays; the FLACs are not kept), then encoded again here. Run it again to rewrite the two arrays.
usage: tools/cymbal_data.py"""
import os, re, wave
import numpy as np
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
        157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411,
        1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493,
        10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]
HERE = os.path.dirname(os.path.abspath(__file__)); HDR = os.path.join(HERE, "../app/yh/drum_smpl_data.h")


def encode(y):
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


def array(name, wavpath):
    w = wave.open(wavpath); y = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16)
    b = encode(y); rows = ["    " + ", ".join("0x%02x" % v for v in b[i:i + 16]) + "," for i in range(0, len(b), 16)]
    return "static const uint8_t %s[%d] = {\n%s\n};\n#define %s_N %d   /* samples, %d Hz */\n" % (name, len(b), "\n".join(rows), name, len(y), w.getframerate())


text = open(HDR).read()
text = text[:text.index("static const uint8_t SM_CRASH[")] if "static const uint8_t SM_CRASH[" in text else text
text += array("SM_CRASH", os.path.join(HERE, "cymbals/crash.wav")) + array("SM_RIDE", os.path.join(HERE, "cymbals/ride.wav"))
open(HDR, "w").write(text); print("wrote SM_CRASH and SM_RIDE into drum_smpl_data.h")
