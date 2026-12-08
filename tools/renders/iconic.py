#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Renders the iconic-sound presets (2026-12-01) through the host simulator, the firmware itself: the preset by name, a plain
figure at a fixed pitch (not the song's notes), each WAV scaled to -20 dBFS RMS (peak under -1 dBFS) so they sit alike.
usage: tools/renders/iconic.py OUTDIR [NAME ...]   (./build.sh --host first)"""
import math, os, struct, subprocess, sys, wave

RIFF = [69, 66, 62, 66, 69, 66, 62, 66]          # A4 F#4 D4 F#4, eighths
ARP = [57, 60, 64, 69]                           # A3 C4 E4 A4 sixteenths
BASS = [36, 36, 48, 36, 39, 36, 43, 36]         # C2 octave figure, eighths
LEAD = [60, 60, 65, 65, 60, 60, 67, 65]         # C4 F4 in fourths-ish
TRI = [[57, 60, 64], [53, 57, 60], [55, 59, 62], [52, 55, 59]]   # Am F G Em triads
# (file, engine, preset, kind, note-ms)
SOUNDS = {
    "take-on-me": ("JUNO", "TAKE ON ME", RIFF, 220),
    "voyager-chord": ("JUNO", "VOYAGER CHORD", TRI, 0),
    "nightcall-arp": ("JUNO", "NIGHTCALL ARP", ARP, 125),
    "final-countdown": ("JUNO", "FINAL COUNTDWN", TRI, 0),
    "jump-brass": ("ANALOG", "JUMP BRASS", TRI, 0),
    "da-funk-lead": ("ANALOG", "DA FUNK LEAD", LEAD, 300),
    "flat-beat": ("ANALOG", "FLAT BEAT", BASS, 250),
    "baby-im-yours": ("ANALOG", "BABY IM YOURS", BASS, 250),
    "protovision-bass": ("ANALOG", "PROTOVISION BASS", BASS, 250),
    "proto-opt-1": ("ANALOG", "PROTO OPT 1", BASS, 250),
    "nightcall-bass": ("ANALOG","NIGHTCALL BASS",BASS,250),
    "nightcall-pad": ("ANALOG","NIGHTCALL PAD",TRI,0),
    "proto-sub-bass": ("ANALOG","PROTO SUB BASS",BASS,250),
    "poly-zap": ("ANALOG", "POLY ZAP", BASS, 250),
    "poly-bell": ("ANALOG", "POLY BELL", ARP, 300),
    "ring-bell": ("ANALOG", "RING BELL", ARP, 300),
    "pwm-pad": ("ANALOG", "PWM PAD", TRI, 0),
    "proto-opt-2": ("JUNO", "PROTO OPT 2", BASS, 250),
}
# PROPHET (2026-12-02): every preset, a figure by its type (bass / lead / chords / arp), named prophet-<preset>
for _n, _f, _ms in [("P5 BRASS", TRI, 0), ("P5 BRASS STAB", TRI, 0), ("P5 STRINGS", TRI, 0), ("P5 STRING PAD", TRI, 0), ("PWM PAD", TRI, 0),
                    ("WARM PAD", TRI, 0), ("P5 BASS", BASS, 250), ("SQUARE BASS", BASS, 250), ("POLY BASS", BASS, 250),
                    ("SYNC LEAD", LEAD, 300), ("SYNC SWEEP", LEAD, 300), ("P5 LEAD", LEAD, 300), ("PWM LEAD", LEAD, 300),
                    ("VIBRATO LEAD", LEAD, 300), ("POLY ZAP", BASS, 250), ("LASER", LEAD, 300), ("POLY BELL", ARP, 300),
                    ("GLASS BELL", ARP, 300), ("METAL HIT", BASS, 400), ("P5 PLUCK", ARP, 200), ("P5 CLAV", ARP, 150),
                    ("P5 KEYS", TRI, 0), ("TRI KEYS", TRI, 0), ("LFO WOBBLE", BASS, 250), ("NOISE SWEEP", TRI, 0), ("WIND", TRI, 0),
                    ("ARP PLUCK", ARP, 125), ("INIT", LEAD, 300),
                    ("LETS GO LEAD", LEAD, 300), ("HELLO SYNC", LEAD, 300), ("BURNING LEAD", LEAD, 300),
                    ("BURNING BASS", BASS, 250), ("DAVIS EYES", TRI, 0), ("AIR TONIGHT", TRI, 0),
                    ("RUN LIKE LEAD", LEAD, 300), ("RIGHT PLACE", TRI, 0), ("TELEKON PAD", TRI, 0),
                    ("PURPLE KEYS", TRI, 0), ("SYNC RESO", LEAD, 300), ("SYNC GROWL", LEAD, 300),
                    ("SYNC BASS", BASS, 250), ("BRASS SWELL", TRI, 0), ("BRASS FALL", TRI, 0),
                    ("OCTAVE BRASS", TRI, 0), ("STRING ENSEMBLE", TRI, 0), ("SLOW STRINGS", TRI, 0),
                    ("SOLO STRING", TRI, 0), ("GLASS PAD", TRI, 0), ("CHOIR", TRI, 0),
                    ("SUB BASS", BASS, 250), ("SLAP BASS", BASS, 250), ("ACID POLY", BASS, 250),
                    ("HARP PLUCK", ARP, 300), ("KOTO", ARP, 300), ("MARIMBA", ARP, 300),
                    ("VIBES", ARP, 300), ("E PIANO", TRI, 0), ("PULSE ORGAN", TRI, 0),
                    ("SIREN", LEAD, 600), ("SCI FI", LEAD, 600), ("SWEEP DOWN", LEAD, 600),
                    ("POLY KICK", BASS, 300), ("POLY SNARE", BASS, 300), ("NOISE TOM", BASS, 300),
                    ("ARP SAW", ARP, 125), ("ARP SYNC", ARP, 125), ("CHOP BASS", BASS, 250),
                    ("FLUTE", TRI, 0)]:
    SOUNDS["prophet-" + _n.lower().replace(" ", "-")] = ("PROPHET", _n, _f, _ms)
# the rest of PROPHET's presets (the Prophet-600 conversions): a figure by the type letter in prophet_data.h
import re as _re
_hdr = open(os.path.join(os.path.dirname(__file__), "../../app/yh/prophet_data.h")).read()
_names = _re.findall(r"/\* (.*?) \*/", _hdr)[:]
_types = _re.search(r'PROPHET_PT\[\] = "([^"]*)"', _hdr).group(1)
_fig = {"B": (BASS, 250), "L": (LEAD, 300), "A": (ARP, 125), "D": (BASS, 300), "X": (LEAD, 600), "U": (ARP, 300), "E": (ARP, 300)}
for _n, _t in zip(_names, _types):
    _k = "prophet-" + _n.lower().replace(" ", "-")
    if _k not in SOUNDS:
        _f, _ms = _fig.get(_t, (TRI, 0))
        SOUNDS[_k] = ("PROPHET", _n, _f, _ms)
# new presets for the unused models (2026-12-02): tools/add_presets.py
SOUNDS.update({
    "ref-vibes": ("MODAL", "VIBES", [60, 64, 67, 72, 67, 64], 700), "ref-marimba": ("MODAL", "MARIMBA", [67, 72, 76, 72], 250),
    "ref-nylon": ("GUITAR", "NYLON", [57, 57, 60, 62, 64, 62, 60, 57], 500), "ref-twang": ("GUITAR", "TWANG", [55, 59, 62, 67, 62, 59, 55, 59], 200),
    "ref-foldbass": ("PLAITS", "FOLD BASS", BASS, 250), "ref-tides": ("PLAITS", "TIDES LEAD", LEAD, 300),
    "ref-fmbass": ("DIGITAL", "FM BASS", BASS, 250), "ref-fmlead": ("DIGITAL", "FM LEAD", LEAD, 400), "ref-perc": ("DIGITAL", "PERC ORGAN", TRI, 0),
    "new-tubular-bells": ("MODAL", "TUBULAR BELLS", [60, 64, 67, 72, 67, 64], 700),
    "new-steel-pan": ("MODAL", "STEEL PAN", [67, 72, 76, 72, 79, 76, 72, 67], 250),
    "new-bamboo-pipes": ("MODAL", "BAMBOO PIPES", [62, 65, 69, 74, 69, 65, 62, 57], 300),
    "new-sitar": ("GUITAR", "SITAR", [57, 57, 60, 62, 64, 62, 60, 57], 500),
    "new-fm-growl": ("PLAITS", "FM GROWL", BASS, 250),
    "new-fm-scream": ("PLAITS", "FM SCREAM", LEAD, 300),
    "new-abs-bass": ("DIGITAL", "ABS BASS", BASS, 250),
    "new-half-reed": ("DIGITAL", "HALF REED", LEAD, 400),
    "new-qrt-pipe": ("DIGITAL", "QRT PIPE", TRI, 0),
})
HOST = os.path.join(os.path.dirname(__file__), "../../app/build/host/chrysalith_host")


def script(name, eng, pre, fig, ms):
    s = ["wait 600", "sound 0 %s %s" % (eng, pre), "wait 200", "wav %s.wav" % name]
    if ms == 0:                                  # chords: 2 s each, a gap of 0.2 s
        for ch in fig:
            s += ["midi 90 %02x 64" % n for n in ch] + ["wait 2000"] + ["midi 80 %02x 0" % n for n in ch] + ["wait 200"]
        s.append("wait 2500")
    else:
        reps = 2
        for _ in range(reps):
            for n in fig:
                gate = int(ms * 0.9) if ms >= 200 else 100
                s += ["midi 90 %02x 64" % n, "wait %d" % gate, "midi 80 %02x 0" % n, "wait %d" % (ms - gate)]
        s.append("wait 2500")
    return "\n".join(s + ["wavstop", ""])


def normalise(path):
    w = wave.open(path); n = w.getnframes(); ch = w.getnchannels(); d = list(struct.unpack("<%dh" % (n * ch), w.readframes(n))); w.close()
    rms = math.sqrt(sum(x * x for x in d) / len(d)) or 1.0
    pk = max(abs(x) for x in d) or 1
    g = min(3277.0 / rms, 29000.0 / pk)                      # -20 dBFS RMS, peak under -1 dBFS
    o = wave.open(path, "wb"); o.setnchannels(ch); o.setsampwidth(2); o.setframerate(44100)
    o.writeframes(struct.pack("<%dh" % len(d), *[max(-32768, min(32767, int(x * g))) for x in d])); o.close()
    return 20 * math.log10(g)


def main():
    out = os.path.abspath(sys.argv[1]); os.makedirs(out, exist_ok=True)
    for name in (sys.argv[2:] or SOUNDS):
        eng, pre, fig, ms = SOUNDS[name]
        f = os.path.join(out, name + ".txt")
        open(f, "w").write(script(name, eng, pre, fig, ms))
        subprocess.run([os.path.abspath(HOST), f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
        print(name, "gain %+.1f dB" % normalise(os.path.join(out, name + ".wav")))


main()
