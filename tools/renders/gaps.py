#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Renders the 2026-12-02 engine-gap settings (LOFI short noise, MODAL/GUITAR models, DIGITAL waves, PLAITS FM, WHEEL vibrato) via the host script command "edit T K V".
# usage: tools/renders/gaps.py ABSOLUTE_OUTDIR   (./build.sh --host first)
import os, subprocess, sys, math, struct, wave
HOST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "app", "build", "host", "chrysalith_host")
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
ARP = [57, 60, 64, 69]; BASS = [45, 45, 57, 45, 48, 45, 52, 45]; TRI = [[57, 60, 64]]
J = [
 ("lofi-noise-long",  "LOFI", "CHIP NOISE", [(1,3),(2,64),(4,0)], BASS, 200),
 ("lofi-noise-short", "LOFI", "CHIP NOISE", [(1,3),(2,110),(4,0)], BASS, 200),
 ("modal-vibes-ref",  "MODAL","VIBES", [], ARP, 400),
 ("modal-tubular",    "MODAL","VIBES", [(0,7)], ARP, 700),
 ("modal-steelpan",   "MODAL","VIBES", [(0,8)], ARP, 400),
 ("modal-pipes",      "MODAL","VIBES", [(0,9)], ARP, 300),
 ("guitar-steel-ref", "GUITAR","STEEL", [], ARP, 500),
 ("guitar-banjo",     "GUITAR","STEEL", [(0,4)], ARP, 250),
 ("guitar-sitar",     "GUITAR","STEEL", [(0,5)], ARP, 600),
 ("digital-sine",     "DIGITAL","DX RHODES", [], ARP, 500),
 ("digital-half",     "DIGITAL","DX RHODES", [(7,2)], ARP, 500),
 ("digital-abs",      "DIGITAL","DX RHODES", [(7,4)], ARP, 500),
 ("digital-qrt",      "DIGITAL","DX RHODES", [(7,6)], ARP, 500),
 ("plaits-fm-ratio2", "PLAITS","FOLD BASS", [(0,4),(1,40),(2,60),(3,0),(4,0)], ARP, 400),
 ("plaits-fm-index",  "PLAITS","FOLD BASS", [(0,4),(1,64),(2,110),(3,0),(4,0)], ARP, 400),
 ("plaits-fm-fb",     "PLAITS","FOLD BASS", [(0,4),(1,64),(2,70),(3,110),(4,60)], ARP, 400),
 ("wheel-rotor-off",  "WHEEL","JAZZ ORGAN", [(7,0)], TRI, 0),
 ("wheel-v1",         "WHEEL","JAZZ ORGAN", [(7,3)], TRI, 0),
 ("wheel-v2",         "WHEEL","JAZZ ORGAN", [(7,4)], TRI, 0),
 ("wheel-v3",         "WHEEL","JAZZ ORGAN", [(7,5)], TRI, 0),
]
def script(n, eng, pre, ed, fig, ms):
    s = ["wait 600", "sound 0 %s %s" % (eng, pre), "wait 100"] + ["edit 0 %d %d" % kv for kv in ed] + ["wait 200", "wav %s.wav" % n]
    if ms == 0:
        for ch in fig:
            s += ["midi 90 %02x 64" % x for x in ch] + ["wait 3000"] + ["midi 80 %02x 0" % x for x in ch] + ["wait 300"]
        s.append("wait 800")
    else:
        for _ in range(2):
            for x in fig:
                g = int(ms * .9); s += ["midi 90 %02x 64" % x, "wait %d" % g, "midi 80 %02x 0" % x, "wait %d" % (ms - g)]
        s.append("wait 2000")
    return "\n".join(s + ["wavstop", ""])
def norm(path):
    w = wave.open(path); n = w.getnframes(); ch = w.getnchannels(); d = list(struct.unpack("<%dh" % (n*ch), w.readframes(n))); w.close()
    rms = math.sqrt(sum(x*x for x in d)/len(d)) or 1.0; pk = max(abs(x) for x in d) or 1
    g = min(3277.0/rms, 29000.0/pk)
    o = wave.open(path, "wb"); o.setnchannels(ch); o.setsampwidth(2); o.setframerate(44100)
    o.writeframes(struct.pack("<%dh" % len(d), *[max(-32768, min(32767, int(x*g))) for x in d])); o.close()
    return 20*math.log10(g), pk, rms
for n, eng, pre, ed, fig, ms in J:
    f = os.path.join(out, n + ".txt"); open(f, "w").write(script(n, eng, pre, ed, fig, ms))
    subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    print(n, "gain %+.1f dB pk %d rms %.0f" % norm(os.path.join(out, n + ".wav")))
