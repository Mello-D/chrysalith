#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Step 7's check (HANDOFF): a few presets of each instrument through CHRYSALITH beside Yehnah's own render of the same
# preset, to hear that they sound as on Yehnah. Yehnah's: its tests/hostsim.c (the user's working copy, JIANT_DIR,
# default ~/JIANT, built into OUTDIR; nothing is written there) with the whole preset (PRESET=1) and four keys held
# (CHORD=4: C4 E4 G4 B4, 0.1 .. 1.5 s of every 2 s), 4 s. CHRYSALITH's: the firmware in the host simulator, the CHORDS
# track on the preset, the same notes as MIDI in, the gem's controls at 0 (the preset as designed, its part effects
# the layers' floors), 4 s.
#   tools/renders/yehnah_ab.py OUTDIR [ENGINE ...]
# writes OUTDIR/ab-<engine>.wav: for each preset Yehnah's 4 s, 0.4 s of silence, CHRYSALITH's 4 s (at 120 BPM as Yehnah,
# raised to Yehnah's loudness: CHRYSALITH's mix sits some 15 dB lower), 1 s of silence;
# OUTDIR/ab-<engine>.txt lists them. DRUM is left out (its kits need hits: tools/renders/drums.py).
import array, math, os, subprocess, sys, wave

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
JIANT = os.environ.get("JIANT_DIR", os.path.expanduser("~/JIANT"))
FS = 44100
NOTES = [60, 64, 67, 71]
EXTRA = {"MINI": [14], "JUNO": [11], "LOFI": [2]}          # (a preset of each that sets the arp)


def presets(out):
    exe = os.path.join(out, "preset_list")
    app = os.path.join(ROOT, "app")
    subprocess.run(["cc", "-O1", "-std=gnu11", "-w", "-I", app + "/synth", "-I", app + "/yh", "-I", app + "/yh/tables",
                    "-I", app + "/plate", "-I", ROOT + "/base/include", os.path.join(ROOT, "tools/renders/preset_list.c"),
                    app + "/plate/mi_reverb.c", "-lm", "-o", exe], check=True)
    rows = []
    for ln in subprocess.run([exe], check=True, capture_output=True, text=True).stdout.splitlines():
        e, ye, p, ty, arp, name = ln.split(" ", 5)
        rows.append((int(e), int(ye), int(p), int(ty), int(arp), name))
    return rows


def yehnah_sim(out):
    exe = os.path.join(out, "hostsim")
    gen = os.path.join(out, "yh_gen")
    os.makedirs(gen, exist_ok=True)
    subprocess.run([sys.executable, os.path.join(JIANT, "tools/gen_tables.py"), os.path.join(gen, "yehnah_tables.h")],
                   check=True, capture_output=True)
    subprocess.run([sys.executable, os.path.join(JIANT, "tools/gen_fm6_patches.py"), os.path.join(gen, "yehnah_fm6.h")],
                   check=True, capture_output=True)
    subprocess.run(["cc", "-O2", "-w", "-I", gen, "-I", os.path.join(JIANT, "build/gen"), "-I", os.path.join(JIANT, "firmware/src"),
                    "-o", exe, os.path.join(JIANT, "tests/hostsim.c"), "-lm"], check=True)
    return exe


def pick(rows, e):
    mine = [r for r in rows if r[0] == e and r[3] != 19]   # (not INIT)
    n = len(mine)
    idx = sorted({int(n * 0.1), int(n * 0.5), int(n * 0.85)})
    chosen = [mine[i] for i in idx if i < n]
    for p in EXTRA.get(ENGINES[e], []):
        chosen += [r for r in rows if r[0] == e and r[2] == p and r not in chosen]
    return chosen


ENGINES = ["ACID", "ANALOG", "ANIMAL", "DIGITAL", "DRIFT", "DRUM", "FM6", "GUITAR", "HYBRID", "JUNO", "KALIMBA", "LOFI",
           "MINI", "MODAL", "NOISE", "OMNI", "PHASE", "PLAITS", "STRINGS", "TERRAIN", "VECTOR", "VOICE", "VPS", "WHEEL",
           "WSEQ"]


def chrys_script(rows, chosen, out):
    """the CHORDS track (power-on: FM6's first preset), PRESET walked to each (the instruments in order, DRUM skipped)"""
    flat = [(r[0], r[2]) for r in rows if ENGINES[r[0]] != "DRUM"]
    at = flat.index((ENGINES.index("FM6"), 0))
    s = ["wait 600", "tap GLO", "wait 30", "turn K1 30", "wait 30", "tap GLO", "wait 30"]   # (120 BPM, Yehnah's: the arp's rate)
    for r in chosen:
        to = flat.index((r[0], r[2]))
        s += ["turn PRESET %d" % (to - at), "wait 300"]
        at = to
        s.append("wav c-%s-%03d.wav" % (ENGINES[r[0]], r[2]))
        for t0 in (0, 2000):
            s.append("wait 100")
            s += ["midi 90 %02X 64" % n for n in NOTES]
            s.append("wait 1400")
            s += ["midi 80 %02X 00" % n for n in NOTES]
            s.append("wait 500")
        s += ["wavstop", "wait 2500"]
    path = os.path.join(out, "ab.txt")
    with open(path, "w") as f:
        f.write("\n".join(s) + "\n")
    subprocess.run([os.path.join(ROOT, "app/build/host/chrysalith_host"), path, out], check=True, capture_output=True)


def read(path):
    with wave.open(path) as w:
        assert w.getnchannels() == 2 and w.getsampwidth() == 2, path
        fr = w.getframerate()
        d = w.readframes(w.getnframes())
    if fr != FS:
        raise SystemExit("%s: %d Hz" % (path, fr))
    return d


def rms(d):
    a = array.array("h", d)
    return math.sqrt(sum(x * x for x in a) / max(len(a), 1))


def scale(d, g):
    a = array.array("h", d)
    return array.array("h", (max(-32768, min(32767, int(x * g))) for x in a)).tobytes()


def main():
    out = os.path.abspath(sys.argv[1])
    os.makedirs(out, exist_ok=True)
    rows = presets(out)
    sim = yehnah_sim(out)
    want = [a.upper() for a in sys.argv[2:]] or [e for e in ENGINES if e != "DRUM"]
    chosen = {e: pick(rows, ENGINES.index(e)) for e in want}
    allc = [r for e in want for r in chosen[e]]
    chrys_script(rows, allc, out)
    env = dict(os.environ, PRESET="1", CHORD="4", SECS="4")
    for e in want:
        data, lines = b"", []
        for r in chosen[e]:
            y = os.path.join(out, "y-%s-%03d.wav" % (e, r[2]))
            subprocess.run([sim, str(r[1]), str(r[2]), "0", y], env=env, check=True)
            c = os.path.join(out, "c-%s-%03d.wav" % (e, r[2]))
            yd, cd = read(y)[:FS * 4 * 4], read(c)[:FS * 4 * 4]
            gy, gc = rms(yd), rms(cd)
            g = gy / gc if gc > 0 else 1.0                 # CHRYSALITH's side at Yehnah's loudness (RMS)
            cd = scale(cd, g)
            data += yd + b"\0" * (FS * 4 * 4 // 10) + cd + b"\0" * (FS * 4)
            lines.append("%s %d %s%s: Yehnah, then CHRYSALITH (raised %+.1f dB to Yehnah's level)" %
                         (e, r[2], r[5], " (sets the arp)" if r[4] else "", 20.0 * math.log10(g) if g > 0 else 0.0))
        with wave.open(os.path.join(out, "ab-%s.wav" % e), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(FS)
            w.writeframes(data)
        with open(os.path.join(out, "ab-%s.txt" % e), "w") as f:
            f.write("\n".join(lines) + "\n")
        print("ab-%s.wav: %s" % (e, "; ".join(l.split(":")[0] for l in lines)))


if __name__ == "__main__":
    main()
