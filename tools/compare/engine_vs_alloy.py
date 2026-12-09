#!/usr/bin/env python3
"""Engine-vs-ALLOY comparison (2026-12-09): render one engine's sound and an ALLOY patch with the host build, the same notes, and score how close they are.
Phase-independent: power spectra smoothed in 1/6-octave bands (so a saw's random start phase does not count), the levels matched first, plus the level difference itself.
  tools/compare/engine_vs_alloy.py          (needs app/build/host/chrysalith_host, ./build.sh --host)
A score is the RMS difference in dB between the two band spectra from 60 Hz to 16 kHz (0 = the same spectrum; under ~1.5 dB is hard to hear apart, over ~4 dB is a different sound).
A stack of random-phase saws is not repeatable from run to run: SUPER against itself with other start phases scores 1.2 to 3.4 dB, so that is this comparison's noise floor (render(lead=1) shifts the phases).
Only the steady part of each note is compared; envelopes and movement are not (yet)."""
import subprocess, wave, struct, sys, os, tempfile
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
H = os.path.join(ROOT, 'app/build/host')
B = 4096
NOTES = [0x24, 0x30, 0x3c, 0x48]                      # C1 C2 C3 C4... (MIDI 36 48 60 72)
DUR = 700
GAP = 1800                                             # silence after each note: a release tail must not ring into the next one

def alloy_lines(slots):
    L = []
    for s in range(8):
        d = slots.get(s, (0, 0, 0, 0, 0, 0, 0)); base = 409 + 7 * s
        L += ["par 0 %d %d" % (B + base + f, d[f]) for f in range(7)]
    return L

ENV = ["par 0 1 0", "par 0 2 64", "par 0 3 127", "par 0 4 10"]       # the part's ADSR (P_ATK .. P_REL), the same for both: a long release of the engine's preset would ring into the next note

def render(tmp, name, sound, pars, lead=0):
    L = ["wait 600", "sound 0 %s" % sound, "wait 300", "wav %s.wav" % name] + ENV + pars
    for k in range(lead):                                    # throwaway notes first: the random start phases differ (the noise floor of a comparison)
        L += ["midi 90 30 64", "wait %d" % DUR, "midi 80 30 0", "wait 300"]
    for n in NOTES:
        L += ["midi 90 %x 64" % n, "wait %d" % DUR, "midi 80 %x 0" % n, "wait %d" % GAP]
    path = os.path.join(tmp, name + '.txt'); open(path, 'w').write("\n".join(L) + "\n")
    subprocess.run([H + '/chrysalith_host', path, tmp if False else H], capture_output=True, timeout=300)
    w = wave.open(H + '/%s.wav' % name); n = w.getnframes() * w.getnchannels()
    x = np.array(struct.unpack('<%dh' % n, w.readframes(w.getnframes())), float)[::w.getnchannels()]
    os.remove(H + '/%s.wav' % name)
    return x[int(lead * (DUR + GAP) / 1000.0 * 44100):]

def segs(x):
    out = []
    for i in range(len(NOTES)):
        t0 = int((i * (DUR + GAP) / 1000.0 + 0.15) * 44100); out.append(x[t0:t0 + int(0.4 * 44100)])
    return out

EDGES = 60 * 2 ** (np.arange(0, 8.2, 1 / 6.0))          # 1/6-octave bands from 60 Hz
EDGES = EDGES[EDGES < 16000]
def bands(y):
    n = len(y) - (len(y) % 2); y = y[:n] - np.mean(y[:n]); t = np.arange(n) / n      # (a DC offset is inaudible and leaks into the lowest bands)
    w = 0.35875 - 0.48829 * np.cos(2 * np.pi * t) + 0.14128 * np.cos(4 * np.pi * t) - 0.01168 * np.cos(6 * np.pi * t)
    S = np.abs(np.fft.rfft(y * w)) ** 2; fr = np.fft.rfftfreq(n, 1 / 44100)
    return np.array([10 * np.log10(S[(fr >= a) & (fr < b)].sum() + 1e-9) for a, b in zip(EDGES[:-1], EDGES[1:])])

def rms_db(y): return 20 * np.log10(np.sqrt(np.mean(y ** 2)) + 1e-9)

def score(a, b):
    """per note: (level difference dB, spectral difference dB after level matching)"""
    res = []
    for ya, yb in zip(segs(a), segs(b)):
        lv = rms_db(yb) - rms_db(ya); ba, bb = bands(ya), bands(yb) - lv
        m = (ba > ba.max() - 40) | (bb > bb.max() - 40)         # the bands that carry something audible (within 40 dB of the loudest)
        res.append((lv, float(np.sqrt(np.mean((ba[m] - bb[m]) ** 2)))))
    return res

def compare(label, eng_sound, eng_pars, alloy_slots, alloy_pars=()):
    tmp = tempfile.mkdtemp()
    a = render(tmp, 'cmp_eng', eng_sound, eng_pars)
    b = render(tmp, 'cmp_alloy', 'ALLOY ALLOY INIT', alloy_lines(alloy_slots) + list(alloy_pars))
    r = score(a, b)
    print("%-34s level %s dB   spectrum %s dB   mean %.2f" % (label, " ".join("%+5.1f" % x[0] for x in r), " ".join("%4.2f" % x[1] for x in r), np.mean([x[1] for x in r])))
    return np.mean([x[1] for x in r])

if __name__ == '__main__':
    # (2026-12-09: ALLOY's stack is at most five saws, SUPER's seven: only sides 0 (the centre saw alone) matches exactly; the others differ by the two saws)
    # SUPER (EDIT: 138 SPREAD, 139 SIDES, 140 HPF) against ALLOY's SAWS (+ HIPASS): slot fields (module, route, amount, S1 SAWS, S2 SPREAD, S3 SIDES, S4 DRIFT)
    SAWS, HIPASS = 1, 12
    for sp, si, hp in [(64, 64, 0), (0, 64, 0), (127, 64, 0), (64, 0, 0), (64, 127, 0), (64, 64, 64), (100, 90, 40)]:
        slots = {0: (SAWS, 0, 127, 7, sp, si, 0)}
        if hp: slots[1] = (HIPASS, 0, hp, 0, 0, 0, 0)
        compare("SUPER sp%d si%d hp%d" % (sp, si, hp), 'SUPER SUPER INIT', ["par 0 138 %d" % sp, "par 0 139 %d" % si, "par 0 140 %d" % hp], slots)
