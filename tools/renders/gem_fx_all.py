#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Every effect on every gem's three knobs (DESIGN.md §1.3c), for a first pass before listening:
#   tools/renders/gem_fx_all.py OUT [EFFECT ...]          (after ./build.sh --host; default: all of CR_FX)
# For each effect: OUT/<effect>/ (gem_fx.py's WAVs, shape.log, the chart page, rows.json), OUT/<effect>_plain/ (the
# same unshaped: CHRYS_SHAPE_OFF), and OUT/tour-<effect>.wav: per knob (AGE, IMPURITY, HEAT) the plain effect's bar at
# 127, then each gem's (BISMUTH .. PYRITE), 0.4 s apart, 1.5 s between the knobs. OUT/overview.html: every effect x
# gem x knob, how far it moves from the plain effect.
import json, os, re, subprocess, sys, wave
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
R = os.path.join(ROOT, "tools/renders")
GEMS = ["BISMUTH", "OBSIDIAN", "STIBNITE", "TOURMALINE", "SELENITE", "BLACK OPAL", "MALACHITE", "PYRITE"]
KNOBS = ["AGE", "IMPURITY", "HEAT"]
FS = 44100
BAR = round(2.667 * FS)


def load(p):
    w = wave.open(p)
    return np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, 2)


def lag_to(seg, ref, m):
    """seg's offset against ref, samples, within +-m: the bar off before the knob turns (0.6 s before the bar line:
    its own sound there, not ref's)"""
    r = ref[m:BAR - int(0.7 * FS)].astype(np.float64).mean(1)
    c = np.correlate(seg[:BAR - int(0.7 * FS) + m].astype(np.float64).mean(1), r, "valid")
    return int(np.argmax(c)) - m


def chord_at(ref):
    """the chord on the bar at 127 in ref (no effect: clean onsets): the biggest rise of the 10 ms envelope within
    0.6 s before the recording's bar line .. 0.3 s after (CHORDS' loop lands 0.1 .. 0.3 s from it)"""
    h = FS // 100
    a = ref.astype(np.float64).mean(1)
    e = np.sqrt(np.mean(a[:len(a) // h * h].reshape(-1, h) ** 2, axis=1)) + 1.0
    d = np.diff(20 * np.log10(e))
    lo, hi = (BAR - int(0.6 * FS)) // h, (BAR + int(0.3 * FS)) // h
    return (lo + int(np.argmax(d[lo:hi])) + 1) * h - h // 2


def bar2(x, k, ref=None):
    """part k's bar at 127; with ref (CHORDS): from its chord's start, the part lined up on ref by its bar off"""
    p = len(x) // 3 - 4 * FS
    seg = x[k * (p + 4 * FS):k * (p + 4 * FS) + p]
    t0 = BAR if ref is None else chord_at(ref) + lag_to(seg, ref, int(0.15 * FS))
    return seg[t0:t0 + BAR]


def tour(out, ef):                                   # (needs gem_fx.py's full WAVs: before they are removed)
    tag = ef.lower().replace(" ", "")
    plain = load(os.path.join(out, tag + "_plain", "%s-bismuth.wav" % slug(ef)))   # (the tour's plain: BISMUTH's run)
    gems = [load(os.path.join(out, tag, "%s-%s.wav" % (slug(ef), g.lower().replace(" ", "")))) for g in GEMS]
    gap, kg = np.zeros((int(0.4 * FS), 2), np.int16), np.zeros((int(1.5 * FS), 2), np.int16)
    parts = []
    for k in range(3):
        ref = load(os.path.join(out, tag + "_plain", "ref.wav")) if ef in CHORD_FX and \
            os.environ.get("CHRYS_FX_TRACK", "0") == "0" else None
        parts += [bar2(plain, k, ref), gap]
        for x in gems:
            parts += [bar2(x, k, ref), gap]
        parts.append(kg)
    with wave.open(os.path.join(out, "tour-%s.wav" % tag), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes(np.concatenate(parts).tobytes())


def slug(ef):
    return ef.lower().replace(" ", "")


NOTE_FX = {"HARMONY", "VOICING", "NOTE REPEATS", "NOTE SCATTER", "STRUM", "NOTE LENGTH", "PITCH DRIFT", "LOOSE TIMING"}
CHORD_FX = NOTE_FX | {"FREEZE"}            # (on CHORDS: FREEZE holds a sound, LEAD's plucks give it ~a click)


def score(r):
    """how far from the plain effect, 0 .. ~1+: the strongest of loudness, brightness, width, timing"""
    return max(r["diff"] / 4.0, abs(r["bri"]) / 0.5, abs(r["wid"]) / 5.0, r.get("rhy", 0.0) / 0.3)


def overview(out, effects):
    data = {}
    for ef in effects:
        data[ef] = json.load(open(os.path.join(out, slug(ef), "rows.json")))
    ramp = ["#cde2fb", "#9ec5f4", "#6da7ec", "#3987e5", "#256abf", "#184f95", "#0d366b"]
    head = "".join("<th class='gk' colspan='3'>%s</th>" % g for g in GEMS)
    sub = "".join("<th class='kn'>%s</th>" % k[0] for _ in GEMS for k in KNOBS)
    body, n_sub = [], 0
    for ef in effects:
        cells = []
        for g in range(8):
            for k in range(3):
                r = next(r for r in data[ef] if r["g"] == g and r["k"] == k)
                sc = score(r)
                i = min(len(ramp) - 1, int(sc * (len(ramp) - 1) / 1.2))
                sub_ = "likely subtle" in r["flag"]
                n_sub += sub_
                tip = "%s, %s %s: change %.1f dB, brightness %+.2f oct, width %+.1f dB, timing %.2f%s" % (
                    ef, GEMS[g], KNOBS[k], r["diff"], r["bri"], r["wid"], r.get("rhy", 0.0),
                    "; likely subtle" if sub_ else "")
                cells.append("<td style='background:%s' class='%s' title='%s'>%s</td>" % (
                    ramp[i], "lt" if i < 3 else "dk", tip, "&middot;" if sub_ else ""))
        body.append("<tr><th class='ef'>%s%s</th>%s</tr>" % (ef, " (CHORDS)" if ef in CHORD_FX else "", "".join(cells)))
    html = """<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gem character overview</title><style>
:root{--surface:#fcfcfb;--ink:#0b0b0b;--ink2:#52514e;--grid:#e2e1dc}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--surface:#1a1a19;--ink:#f0efec;--ink2:#c3c2b7;--grid:#383835}}
:root[data-theme="dark"]{--surface:#1a1a19;--ink:#f0efec;--ink2:#c3c2b7;--grid:#383835}
body{background:var(--surface);color:var(--ink);font:14px/1.45 system-ui,sans-serif;margin:0 auto;padding:20px 16px 40px;max-width:1200px}
h1{font-size:20px;margin:0 0 4px}p{color:var(--ink2);max-width:80ch}
.wrap{overflow-x:auto}table{border-collapse:separate;border-spacing:2px;font-size:12px}
th{color:var(--ink2);font-weight:600}th.ef{text-align:right;padding-right:8px;white-space:nowrap}th.gk{font-size:11px}
th.kn{font-size:10px;font-weight:500}td{width:22px;height:18px;border-radius:3px;text-align:center;font-weight:700}
td.lt{color:#0d366b}td.dk{color:#fff}
.key{display:flex;gap:2px;align-items:center;font-size:12px;color:var(--ink2);margin:8px 0}.key i{display:inline-block;width:22px;height:12px;border-radius:2px}
</style></head><body><h1>Gem character: every effect</h1>
<p>LEAD (FM KALIMBA) over the demo loop; each cell one effect on one knob of one gem at 127, against the same effect unshaped.
The note effects (marked CHORDS) on CHORDS (TINE EP) instead, where they act.
Darker = further from the plain effect (the strongest of loudness change / 4 dB, brightness / 0.5 octave, width / 5 dB, timing / 0.3).
A dot: likely subtle (change under 1.5 dB, brightness under 0.25 octave, width under 2 dB and timing under 0.15). Hover a cell for its numbers.
A measure to steer listening, not a verdict.</p>
<div class="key">closer<i style="background:#cde2fb"></i><i style="background:#9ec5f4"></i><i style="background:#6da7ec"></i><i style="background:#3987e5"></i><i style="background:#256abf"></i><i style="background:#184f95"></i><i style="background:#0d366b"></i>further</div>
<p><b>%d of %d</b> cells likely subtle.</p>
<div class="wrap"><table><thead><tr><th></th>%s</tr><tr><th></th>%s</tr></thead><tbody>%s</tbody></table></div>
</body></html>""" % (n_sub, 24 * len(effects), head, sub, "".join(body))
    open(os.path.join(out, "overview.html"), "w").write(html)
    return n_sub


def main():
    out = os.path.abspath(sys.argv[1])
    src = open(os.path.join(ROOT, "app/crystal/crystal.c")).read()
    names = re.findall(r'\{"([^"]+)", CR_HV_', src)
    effects = [e.upper() for e in sys.argv[2:]] or names
    import concurrent.futures as cf
    with cf.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 2)) as ex:   # (2026-11-25: one at a time took ~35 min)
        for ef in ex.map(lambda e: one(out, e), effects):
            print(ef, flush=True)
    print("subtle:", overview(out, effects))


def one(out, ef):
    if True:
        env = dict(os.environ, CHRYS_FX_TRACK=os.environ.get("CHRYS_FX_TRACK") or ("0" if ef in CHORD_FX else "2"))
        d, dp = os.path.join(out, slug(ef)), os.path.join(out, slug(ef) + "_plain")
        os.makedirs(d, exist_ok=True)
        if not os.path.exists(os.path.join(d, "rows.json")):
            subprocess.run([sys.executable, os.path.join(R, "gem_fx.py"), d, ef], check=True, capture_output=True,
                           env=dict(env, CHRYS_SHAPE_LOG=os.path.join(d, "shape.log")))
            subprocess.run([sys.executable, os.path.join(R, "gem_fx.py"), dp, ef], check=True, capture_output=True,
                           env=dict(env, CHRYS_SHAPE_OFF="1"))
            subprocess.run([sys.executable, "-I", os.path.join(R, "gem_fx_charts.py"), d, dp, slug(ef)], check=True,
                           capture_output=True, env=env)
            tour(out, ef)
            for dd in (d, dp):                       # (the full-length WAVs and the log: gone, the tour and the
                for f in os.listdir(dd):             # numbers kept; ~170 MB an effect otherwise)
                    if f.endswith(".wav") or f == "shape.log":
                        os.remove(os.path.join(dd, f))
    return ef


if __name__ == "__main__":
    main()
