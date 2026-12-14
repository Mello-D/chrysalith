#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ALLOY RANDOM's GENRE check (2026-12-14): roll seeds of a GENRE on the host, hold a note, measure what comes out and compare it with the genre's targets.
Measured per roll: BRIGHT (spectral centroid, Hz, the held note), HARSH (the share of the energy above 4 kHz), LOW (the share below 250 Hz), ATTACK (ms to 90 % of the peak level),
TAIL (dB of the level 300 ms after the key is let go against the held level), MOVE (std of the centroid over 200 ms windows / its mean). (Not measured: WIDTH, since the host renders the same signal left and right, so a genre's stereo spread is for the unit.)
The TARGETS are conventions of the genres written down here as ranges: they are a starting point to argue with, not a truth (edit them below, or say which are wrong); the listening is the user's.
usage: tools/alloy_genre_check.py [N seeds per genre, default 24] [TYPE 0..7, default 0 = ANY] [GENRE 0..10 only]"""
import os, subprocess, sys, wave, struct, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); H = R + "/app/build/host"
SR = 44100
GN = ["ANY", "FRENCH", "DISCO", "AMBIENT", "TECHNO", "SYNTH", "TRANCE", "DUBSTEP", "HIP-HOP", "ELECTRO", "DNB"]
# genre: {metric: (lo, hi)}; a missing side is open. The ids: TYPE 4602, GENRE 4609 (P_COUNT + FX_ALY, FX_ALGN).
TARGETS = {
    "FRENCH":  {"bright": (500, 3500), "attack": (0, 80), "move": (0.04, 9)},
    "DISCO":   {"bright": (400, 2800), "attack": (0, 50), "harsh": (0, 0.08)},
    "AMBIENT": {"bright": (0, 2600), "attack": (120, 9999), "move": (0.05, 9), "tail": (-12, 9)},
    "TECHNO":  {"bright": (700, 6000), "attack": (0, 25), "harsh": (0.06, 1)},
    "SYNTH":   {"bright": (700, 3800), "attack": (0, 150)},
    "TRANCE":  {"bright": (1500, 7000), "attack": (0, 120), "low": (0, 0.22)},
    "DUBSTEP": {"bright": (1200, 9000), "harsh": (0.07, 1), "move": (0.08, 9)},
    "HIP-HOP": {"bright": (0, 3200), "harsh": (0, 0.05), "attack": (0, 50)},
    "ELECTRO": {"bright": (900, 6000), "attack": (0, 25), "harsh": (0.05, 1)},
    "DNB":     {"bright": (300, 4500), "attack": (0, 40), "low": (0.12, 1)},
}
def measure(ty, gn, seed, note, hold=2400):
    size = 3 + seed * 7 % 6
    name = "gc_%d_%d_%d.wav" % (ty, gn, seed)
    L = ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300", "par 0 4609 %d" % gn, "par 0 4602 %d" % ty, "par 0 353 %d" % size, "par 0 352 %d" % seed, "wait 100",
         "wav " + name, "midi 90 %x 64" % note, "wait %d" % hold, "midi 80 %x 0" % note, "wait 600"]
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(L) + "\n")
        subprocess.run([H + "/chrysalith_host", d + "/s.txt", H], capture_output=True, timeout=180)
    return analyse(H + "/" + name, hold, note)
def analyse(path, hold, note):
    w = wave.open(path); n = w.getnframes(); ch = w.getnchannels()
    x = np.array(struct.unpack("<%dh" % (n * ch), w.readframes(n)), float).reshape(-1, ch); w.close(); os.remove(path)
    l = x[:, 0]; r = x[:, 1] if ch > 1 else x[:, 0]
    m = (l + r) / 2; sd = (l - r) / 2
    on = int(0.1 * SR)                                                # (the clip starts at the wav command: the key goes down 0 ms in)
    seg = m[on:on + int(hold / 1000 * SR)]
    if len(seg) < SR or seg.std() < 1: return None
    win = int(0.01 * SR); env = np.sqrt([np.mean(m[i:i + win] ** 2) for i in range(0, int((hold / 1000) * SR), win)])
    pk = env.max(); attack = (np.argmax(env >= 0.9 * pk)) * 10.0
    held = np.sqrt(np.mean(seg[int(0.5 * SR):] ** 2)); rel = m[int((hold + 300) / 1000 * SR):int((hold + 400) / 1000 * SR)]
    tail = 20 * np.log10(max(np.sqrt(np.mean(rel ** 2)) if len(rel) else 1e-3, 1e-3) / max(held, 1e-3))
    cs = []
    for i in range(0, len(seg) - 8820, 8820):
        y = seg[i:i + 8820] * np.hanning(8820); S = np.abs(np.fft.rfft(y)); f = np.fft.rfftfreq(8820, 1 / SR)
        cs.append((S * f).sum() / max(S.sum(), 1e-9))
    y = seg[int(0.3 * SR):int(0.3 * SR) + 32768] * np.hanning(32768); P = np.abs(np.fft.rfft(y)) ** 2; f = np.fft.rfftfreq(32768, 1 / SR)
    tot = max(P.sum(), 1e-9)
    side = np.sqrt(np.mean(sd[on:on + int(hold / 1000 * SR)] ** 2)) / max(np.sqrt(np.mean(seg ** 2)), 1e-9)
    return dict(bright=float((P * f).sum() / tot) if False else float(np.mean(cs)), harsh=float(P[f > 4000].sum() / tot), low=float(P[f < 250].sum() / tot), attack=float(attack),
                tail=float(tail), move=float(np.std(cs) / max(np.mean(cs), 1)))
def ok(v, lim):
    return lim[0] <= v <= lim[1]
def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 24
    ty = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    only = int(sys.argv[3]) if len(sys.argv) > 3 else None
    note = 0x2d if ty == 1 else 0x39
    gl = [only] if only is not None else range(11)
    keys = ["bright", "harsh", "low", "attack", "tail", "move"]
    print("TYPE %s, note %02x, %d seeds a genre.  medians; then, for the genre's targets, the share of rolls inside each (and all of them)" % (["ANY", "BASS", "LEAD", "PAD", "KEYS", "PLUCK", "FX", "ARP"][ty], note, n))
    print("%-8s %7s %6s %6s %7s %6s %6s" % ("GENRE", "BRIGHT", "HARSH", "LOW", "ATTACK", "TAIL", "MOVE"))
    for g in gl:
        with ThreadPoolExecutor(4) as ex:
            rs = [r for r in ex.map(lambda s: measure(ty, g, s, note), range(1, n + 1)) if r]
        if not rs:
            print("%-8s no sound" % GN[g]); continue
        med = {k: float(np.median([r[k] for r in rs])) for k in keys}
        print("%-8s %7.0f %6.3f %6.3f %7.0f %6.1f %6.3f" % (GN[g], med["bright"], med["harsh"], med["low"], med["attack"], med["tail"], med["move"]))
        T = TARGETS.get(GN[g])
        if T:
            T = dict(T)
            if ty == 3:                                                   # (a pad's envelope is the type's: only a slow attack is asked of any genre)
                T["attack"] = (100, 9999)
            if ty == 1 and GN[g] == "AMBIENT":                            # (a long drone)
                T["attack"] = (60, 9999); T["tail"] = (-15, 9)
            parts = []
            for k, lim in T.items():
                parts.append("%s %d%%" % (k, 100 * sum(ok(r[k], lim) for r in rs) // len(rs)))
            allin = 100 * sum(all(ok(r[k], lim) for k, lim in T.items()) for r in rs) // len(rs)
            print("         targets: " + ", ".join(parts) + "  | all %d%%  (%d rolls)" % (allin, len(rs)))
if __name__ == "__main__":
    main()
