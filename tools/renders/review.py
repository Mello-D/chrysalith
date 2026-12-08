#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Preset review renders (2026-12-02): each WAV is ONE preset as it is (OFF), a gap, then the same preset with the new engine
function(s) switched on (ON), the same figure twice, one gain for the whole file so the level change is kept.
The ON settings go through the host's script commands "par T ID V" (any parameter id; an FX id is 0xA0 + n) and "edit T K V".
Nothing here changes a preset: the table below only proposes.
usage: tools/renders/review.py ABSOLUTE_OUTDIR [NAME ...]   (./build.sh --host first)"""
import os, subprocess, sys, math, struct, wave
HOST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "app", "build", "host", "chrysalith_host")
# parameter ids (core.h): FX ids already + 0xA0
SUB_FENV = 87          # P_LN4: bit 0 = the filter envelope's own on, high byte = SUB level
FA_AD, FA_SR = 85, 86  # P_LN2 = A | D << 8, P_LN3 = S | R << 8
DRIFT, VINT, LRATE, LD_SHP = 73, 125, 9, 15
PME, PMO, RING, PWM, SYNC, RNG = 172, 173, 191, 192, 182, 179
def fenv(a, d, s, r): return [("par", FA_AD, a | d << 8), ("par", FA_SR, s | r << 8), ("par", SUB_FENV, 1)]
def sub(v, on=0): return [("par", SUB_FENV, on | v << 8)]
ARP = [57, 60, 64, 69]; BASS = [36, 36, 48, 36, 39, 36, 43, 36]; LEAD = [60, 60, 65, 65, 60, 60, 67, 65]
B12 = [x + 12 for x in BASS]; B24 = [x + 24 for x in BASS]   # bass presets with TRANS -12 / -24 are played that much higher, so they sound the same as the others
CH = [[57, 60, 64], [53, 57, 60]]; KEYS = [[57, 60, 64], [55, 59, 62]]
# name: (engine, preset, figure, note ms (0 = chords), ON settings)
J = {
 # ANALOG
 "analog-reese": ("ANALOG", "REESE", B24, 250, sub(60) + [("par", DRIFT, 100)]),
 "analog-wobble": ("ANALOG", "WOBBLE", B24, 250, sub(50)),
 "analog-mono-bass": ("ANALOG", "MONO BASS", B24, 250, sub(45) + [("par", DRIFT, 105)]),
 "analog-taurus": ("ANALOG", "TAURUS", B24, 250, sub(45)),
 "analog-acid-303": ("ANALOG", "ACID 303", B12, 250, fenv(0, 40, 0, 20)),
 "analog-trap-pluck": ("ANALOG", "TRAP PLUCK", ARP, 250, fenv(0, 45, 0, 40) + [("par", PME, 30)]),
 "analog-sqr-pluck": ("ANALOG", "SQR PLUCK", ARP, 250, fenv(0, 55, 0, 40) + [("par", PME, 20)]),
 "analog-uni-stab": ("ANALOG", "UNI STAB", CH, 0, fenv(0, 55, 0, 30) + [("par", DRIFT, 105)]),
 "analog-syn-brass": ("ANALOG", "SYN BRASS", CH, 0, fenv(40, 70, 60, 40) + [("par", DRIFT, 105)]),
 "analog-obx-brass": ("ANALOG", "OBX BRASS", CH, 0, fenv(35, 80, 70, 40) + [("par", DRIFT, 105)]),
 "analog-pwm-lead": ("ANALOG", "PWM LEAD", LEAD, 300, [("edit", 1, 6), ("par", PWM, 40)]),
 "analog-proph-lead": ("ANALOG", "PROPH LEAD", LEAD, 300, [("par", PMO, 20), ("par", RNG, 4)]),
 "analog-g-funk-ld": ("ANALOG", "G-FUNK LD", LEAD, 300, [("par", DRIFT, 100)]),
 "analog-warm-pad": ("ANALOG", "WARM PAD", CH, 0, fenv(70, 90, 80, 60) + [("par", DRIFT, 100)]),
 "analog-juno-pad": ("ANALOG", "JUNO PAD", CH, 0, [("par", PWM, 40), ("par", DRIFT, 100)]),
 "analog-dark-str": ("ANALOG", "DARK STR", CH, 0, [("par", DRIFT, 105)]),
 "analog-sine-pad": ("ANALOG", "SINE PAD", CH, 0, [("par", RING, 30), ("par", DRIFT, 105)]),
 # JUNO (its own PWM / VINTAGE; DRIFT is the generic voice one)
 "juno-brass": ("JUNO", "JUNO BRASS", CH, 0, [("par", VINT, 40)]),
 "juno-synth-brass-2": ("JUNO", "SYNTH BRASS 2", CH, 0, [("par", VINT, 40), ("par", LRATE, 30), ("par", LD_SHP, 20)]),
 "juno-poly-keys": ("JUNO", "POLY KEYS", KEYS, 0, [("par", LRATE, 30), ("par", LD_SHP, 30)]),
 "juno-piano": ("JUNO", "JUNO PIANO", KEYS, 0, [("par", LRATE, 40), ("par", LD_SHP, 25)]),
 "juno-organ": ("JUNO", "JUNO ORGAN", KEYS, 0, [("par", LRATE, 50), ("par", LD_SHP, 20)]),
 "juno-saw-lead-106": ("JUNO", "SAW LEAD 106", LEAD, 300, [("par", VINT, 40), ("edit", 2, 40)]),
 "juno-outrun-pad": ("JUNO", "OUTRUN PAD", CH, 0, [("par", VINT, 50), ("par", LRATE, 25), ("par", LD_SHP, 30)]),
 "juno-strings": ("JUNO", "JUNO STRINGS", CH, 0, [("par", VINT, 50)]),
 # the six gap functions
 "lofi-chip-noise": ("LOFI", "CHIP NOISE", BASS, 200, [("edit", 2, 110)]),
 "lofi-zap": ("LOFI", "ZAP", ARP, 200, [("edit", 1, 3), ("edit", 2, 110)]),
 "digital-dx-rhodes-half": ("DIGITAL", "DX RHODES", ARP, 500, [("edit", 7, 2)]),
 "digital-rhodes-abs": ("DIGITAL", "RHODES", ARP, 500, [("edit", 7, 4)]),
 "digital-wurli-abs": ("DIGITAL", "WURLI", ARP, 500, [("edit", 7, 4)]),
 "digital-clav-qrt": ("DIGITAL", "CLAV", ARP, 250, [("edit", 7, 6)]),
 "digital-dx-bass-half": ("DIGITAL", "DX BASS", B12, 250, [("edit", 7, 2)]),
 "digital-fm-bass-abs": ("DIGITAL", "FM BASS", B24, 250, [("edit", 7, 4)]),
 "digital-perc-organ-abs": ("DIGITAL", "PERC ORGAN", KEYS, 0, [("edit", 7, 4)]),
 "digital-fm-brass-half": ("DIGITAL", "FM BRASS", CH, 0, [("edit", 7, 2)]),
 "wheel-house-orgn-v1": ("WHEEL", "HOUSE ORGN", KEYS, 0, [("edit", 7, 3)]),
 "wheel-reggae-org-v2": ("WHEEL", "REGGAE ORG", KEYS, 0, [("edit", 7, 4)]),
 "wheel-reed-organ-v3": ("WHEEL", "REED ORGAN", KEYS, 0, [("edit", 7, 5)]),
 "wheel-soft-flute-v1": ("WHEEL", "SOFT FLUTE", KEYS, 0, [("edit", 7, 3)]),
 "wheel-string-org-v2": ("WHEEL", "STRING ORG", KEYS, 0, [("edit", 7, 4)]),
 "guitar-twang-banjo": ("GUITAR", "TWANG", ARP, 250, [("edit", 0, 4)]),
 "guitar-shamisen-sitar": ("GUITAR", "SHAMISEN", ARP, 400, [("edit", 0, 5)]),
 "guitar-koto-banjo": ("GUITAR", "KOTO", ARP, 400, [("edit", 0, 4)]),
 "plaits-harm-bell-fm": ("PLAITS", "HARM BELL", ARP, 400, [("edit", 0, 4), ("edit", 1, 90), ("edit", 2, 80), ("edit", 3, 0), ("edit", 4, 0)]),
 "plaits-fold-bass-fm": ("PLAITS", "FOLD BASS", BASS, 250, [("edit", 0, 4), ("edit", 1, 40), ("edit", 2, 60), ("edit", 3, 0), ("edit", 4, 0)]),
 # PROPHET: VINTAGE (P_VINT) on presets without it (the 29 hand-written ones that have it already use it)
 "prophet-pwm-lead-vint": ("PROPHET", "PWM LEAD", LEAD, 300, [("par", VINT, 40)]),
 "prophet-glass-pad-vint": ("PROPHET", "GLASS PAD", CH, 0, [("par", VINT, 50)]),
 "prophet-poly-bass-vint": ("PROPHET", "POLY BASS", BASS, 250, [("par", VINT, 35)]),
 "prophet-sync-growl-vint": ("PROPHET", "SYNC GROWL", LEAD, 300, [("par", VINT, 40)]),
}
def play(fig, ms):
    s = []
    if ms == 0:
        for ch in fig:
            s += ["midi 90 %02x 64" % x for x in ch] + ["wait 2000"] + ["midi 80 %02x 0" % x for x in ch] + ["wait 300"]
    else:
        for _ in range(2):
            for x in fig:
                g = int(ms * .9); s += ["midi 90 %02x 64" % x, "wait %d" % g, "midi 80 %02x 0" % x, "wait %d" % (ms - g)]
    return s
def script(n, eng, pre, fig, ms, on):
    s = ["wait 600", "sound 0 %s %s" % (eng, pre), "wait 300", "wav %s.wav" % n] + play(fig, ms) + ["wait 1200"]
    s += ["%s 0 %d %d" % c for c in on] + ["wait 200"] + play(fig, ms) + ["wait 2200", "wavstop", ""]
    return "\n".join(s)
def norm(path):
    w = wave.open(path); n = w.getnframes(); ch = w.getnchannels(); d = list(struct.unpack("<%dh" % (n*ch), w.readframes(n))); w.close()
    rms = math.sqrt(sum(x*x for x in d)/len(d)) or 1.0; pk = max(abs(x) for x in d) or 1
    g = min(3277.0/rms, 29000.0/pk)
    o = wave.open(path, "wb"); o.setnchannels(ch); o.setsampwidth(2); o.setframerate(44100)
    o.writeframes(struct.pack("<%dh" % len(d), *[max(-32768, min(32767, int(x*g))) for x in d])); o.close()
    h = len(d)//2
    r = lambda a: math.sqrt(sum(x*x for x in a)/max(1, len(a)))
    return 20*math.log10(g), r(d[:h]), r(d[h:])
if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    for n, (eng, pre, fig, ms, on) in J.items():
        if len(sys.argv) > 2 and n not in sys.argv[2:]: continue
        f = os.path.join(out, n + ".txt"); open(f, "w").write(script(n, eng, pre, fig, ms, on))
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
        print(n, "gain %+.1f dB  rms OFF-half %.0f  ON-half %.0f" % norm(os.path.join(out, n + ".wav")))
