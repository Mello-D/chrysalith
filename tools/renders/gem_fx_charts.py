#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# A first pass before listening (not a verdict: listening is the user's): how far each gem's shaping moves one effect.
#   CHRYS_SHAPE_LOG=OUT/shape.log tools/renders/gem_fx.py OUT EFFECT          (the gems, shaped, the amounts logged)
#   CHRYS_SHAPE_OFF=1 tools/renders/gem_fx.py PLAIN EFFECT                    (the same, the effect plain)
#   tools/renders/gem_fx_charts.py OUT PLAIN EFFECT    -> OUT/gem_fx_charts.html
# Two measures, each gem x knob:
#   shaping depth: from the log, the shaped amount against the knob's over the bar at 127 (mean |shaped - knob| / knob)
#   audible change: from the audio, the effect alone (the render minus ref.wav, aligned) in 1/64-bar windows, its level
#   against the plain effect's (CHRYS_SHAPE_OFF) the same bar, the mean |dB| difference; and the gem whose change
#   pattern is closest (the correlation of the two difference curves)
import html, json, math, os, sys, wave
import numpy as np

FS = 44100
BAR = round(2.667 * FS)
GEMS = ["BISMUTH", "OBSIDIAN", "STIBNITE", "TOURMALINE", "SELENITE", "BLACK OPAL", "MALACHITE", "PYRITE"]
KNOBS = ["K2 AGE", "K3 IMPURITY", "K4 HEAT"]
SHAPE = [  # DESIGN.md §1.3b's table, short
    ["stairs through each note", "higher notes more", "slow, in eight steps"],
    ["smooth drift, no grid", "rare 1/32 flares", "clean, then shatters past 3/4"],
    ["the note's start only", "bursts of 1/64 jabs", "stays bent till the next chord"],
    ["builds while held", "chord root and fifth more", "the hit's velocity"],
    ["glows after release", "a mirrored swell each bar", "the sound's level, four sheets"],
    ["a pulse each 1/8 triplet", "six patches a bar", "overshoots and wobbles"],
    ["a round swell each note", "alternate bars strong / faint", "grainy jitter each 1/32"],
    ["hard on / off on the 1/8s", "odd notes strong, even faint", "hard hits flare"],
]
DEPTH_LOW, DIFF_LOW, ALIKE = 15.0, 1.5, 0.85
BRI_LOW, WID_LOW = 0.25, 2.0                                  # octaves, dB
RHY_LOW = 0.15                                                # the onsets' 1 - correlation with the plain effect's


def load(path):
    w = wave.open(path)
    return np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, 2).astype(float) / 32768.0


def parts(x):
    p = len(x) // 3 - 4 * FS
    return [x[k * (p + 4 * FS):k * (p + 4 * FS) + p] for k in range(3)]


def lag_to(seg, ref, m=6600):
    """seg's offset against ref, samples, within +-m (0.15 s), on the bar off before the knob turns (0.6 s before the
    bar line)"""
    r = ref[m:BAR - int(0.7 * FS)].mean(1)
    c = np.correlate(seg[:BAR - int(0.7 * FS) + m].mean(1), r, "valid")
    return int(np.argmax(c)) - m


def wet_env(seg, ref, n=64):
    """the effect alone over the bar at 127 (the part's 2nd bar): RMS dB in n windows, its brightness (the spectral
    centroid, Hz) and its width (side against mid, dB)"""
    l = lag_to(seg, ref)
    a2 = seg[BAR + l:2 * BAR + l] - ref[BAR:2 * BAR]
    a = a2.mean(1)
    h = len(a) // n
    e = np.sqrt(np.mean(a[:h * n].reshape(n, h) ** 2, axis=1)) + 1e-5
    m = np.abs(np.fft.rfft(a)) + 1e-9
    f = np.fft.rfftfreq(len(a), 1.0 / FS)
    cen = float(np.sum(m * f) / np.sum(m))
    wid = 10 * math.log10((np.sum((a2[:, 0] - a2[:, 1]) ** 2) + 1e-9) / (np.sum((a2[:, 0] + a2[:, 1]) ** 2) + 1e-9))
    return 20 * np.log10(e), cen, wid


def onsets(seg, ref):
    """the bar at 127 (aligned to its ref), its onsets: the rises of the 5 ms envelope, dB"""
    l = lag_to(seg, ref)
    a = seg[BAR + l:2 * BAR + l].mean(1)
    h = FS // 200
    e = np.sqrt(np.mean(a[:len(a) // h * h].reshape(-1, h) ** 2, axis=1)) + 1e-5
    d = np.diff(20 * np.log10(e))
    return np.maximum(d, 0.0)


def runs(log):
    a = np.loadtxt(log)
    a = a[a[:, 0] == int(os.environ.get("CHRYS_FX_TRACK", "2"))]   # the track under test (gem_fx.py's)
    a = a[a[:, 3:6].max(1) > 0]
    key = a[:, 1] * 3 + np.argmax(a[:, 3:6] > 0, axis=1)
    brk = np.where((np.diff(key) != 0) | (np.diff(a[:, 2]) > 40))[0]
    out = {}
    for s, e in zip(np.r_[0, brk + 1], np.r_[brk + 1, len(a)]):
        k = int(key[s])
        j = k % 3
        t = (a[s:e, 2] - a[s, 2]) * 32.0 / FS
        out[k] = (t, a[s:e, 3 + j], a[s:e, 6 + j])
    return out


def main():
    out, plain, ef = sys.argv[1], sys.argv[2], sys.argv[3].lower()
    rs = runs(os.path.join(out, "shape.log"))
    ref = load(os.path.join(out, "ref.wav"))
    pref = load(os.path.join(plain, "ref.wav"))
    # each gem against its own plain render (2026-11-25: against BISMUTH's alone, CHORDS' runs, which do not line up
    # alike, read as changes)
    rows, curves = [], []
    diffs = {}
    for g, gn in enumerate(GEMS):
        ps = parts(load(os.path.join(out, "%s-%s.wav" % (ef, gn.lower().replace(" ", "")))))
        pl = parts(load(os.path.join(plain, "%s-%s.wav" % (ef, gn.lower().replace(" ", "")))))
        pw = [wet_env(pl[k], pref) for k in range(3)]
        pon = [onsets(pl[k], pref) for k in range(3)]
        penv = [p[0] for p in pw]
        for k in range(3):
            t, x, s = rs[g * 3 + k]
            full = (t > 0.15) & (t < BAR / FS)
            depth = 100.0 * float(np.mean(np.abs(s[full] - x[full])) / max(np.mean(x[full]), 1e-6))
            env, cen, wid = wet_env(ps[k], ref)
            bri = math.log2(cen / pw[k][1])
            on = onsets(ps[k], ref)
            m = min(len(on), len(pon[k]))
            rhy = 1.0 - float(np.corrcoef(on[:m], pon[k][:m])[0, 1]) if np.std(on[:m]) > 0 and np.std(pon[k][:m]) > 0 else 0.0
            wd = wid - pw[k][2]
            live = np.maximum(env, penv[k]) > np.max(penv[k]) - 40.0
            d = env - penv[k]
            diff = float(np.mean(np.abs(d[live])))
            diffs[(g, k)] = np.where(live, d, 0.0)
            keep = t < 2.0 * BAR / FS                         # the bar at 127 and the sweep's first
            idx = np.linspace(0, keep.sum() - 1, min(500, keep.sum())).astype(int)
            curves.append({"g": g, "k": k, "t": [round(float(v), 3) for v in t[keep][idx]],
                           "x": [round(float(v), 3) for v in x[keep][idx]],
                           "s": [round(float(v), 3) for v in s[keep][idx]]})
            rows.append({"g": g, "k": k, "depth": depth, "diff": diff, "bri": bri, "wid": wd, "rhy": rhy})
    for r in rows:                                            # the closest gem, the same knob
        a = diffs[(r["g"], r["k"])]
        best, bc = None, -2.0
        for g in range(8):
            if g == r["g"]:
                continue
            b = diffs[(g, r["k"])]
            c = float(np.corrcoef(a, b)[0, 1]) if np.std(a) > 0 and np.std(b) > 0 else 0.0
            if c > bc:
                best, bc = g, c
        r["near"], r["nc"] = best, bc
        f = []
        if r["diff"] < DIFF_LOW and abs(r["bri"]) < BRI_LOW and abs(r["wid"]) < WID_LOW and r["rhy"] < RHY_LOW:
            f.append("likely subtle")
        if bc > ALIKE:
            f.append("close to " + GEMS[best])
        r["flag"] = ", ".join(f)
    page(out, ef, rows, curves)
    json.dump([{k: (float(v) if isinstance(v, (float, np.floating)) else v) for k, v in r.items()} for r in rows],
              open(os.path.join(out, "rows.json"), "w"))
    for r in rows:
        print("%-10s %-11s depth %5.1f%%  change %4.1f dB  bright %+5.2f oct  width %+5.1f dB  nearest %-10s %.2f  %s" % (
            GEMS[r["g"]], KNOBS[r["k"]], r["depth"], r["diff"], r["bri"], r["wid"], GEMS[r["near"]], r["nc"], r["flag"]))


def page(out, ef, rows, curves):
    W, H, P = 210, 92, 6
    tmax = max(c["t"][-1] for c in curves)

    def line(c, key):
        pts = " ".join("%.1f,%.1f" % (P + (W - 2 * P) * t / tmax, H - P - (H - 2 * P) * min(v, 1.0))
                       for t, v in zip(c["t"], c[key]))
        return pts
    cells = []
    for c in curves:
        r = next(r for r in rows if r["g"] == c["g"] and r["k"] == c["k"])
        bar1 = P + (W - 2 * P) * (BAR / FS) / tmax
        flag = ('<span class="flag">%s</span>' % html.escape(r["flag"])) if r["flag"] else ""
        cells.append(
            '<figure class="sm" data-i="%d"><figcaption><b>%s</b> %s<br><span class="mut">%s</span></figcaption>'
            '<svg viewBox="0 0 %d %d" role="img" aria-label="%s %s: knob amount and shaped amount over two bars">'
            '<line class="grid" x1="%d" x2="%d" y1="%d" y2="%d"/><line class="grid" x1="%d" x2="%d" y1="%d" y2="%d"/>'
            '<line class="grid dash" x1="%.1f" x2="%.1f" y1="%d" y2="%d"/>'
            '<polyline class="knob" points="%s"/><polyline class="shaped" points="%s"/>'
            '<line class="cross" x1="0" x2="0" y1="%d" y2="%d"/></svg>'
            '<div class="nums">depth %.0f%% · change %.1f dB %s</div></figure>' % (
                len(cells), GEMS[c["g"]], KNOBS[c["k"]], html.escape(SHAPE[c["g"]][c["k"]]), W, H, GEMS[c["g"]],
                KNOBS[c["k"]], P, W - P, H - P, H - P, P, W - P, P, P, bar1, bar1, P, H - P,
                line(c, "x"), line(c, "s"), P, H - P, r["depth"], r["diff"], flag))
    grid = "".join(cells)
    # the change per gem, a bar chart a knob
    bw, bh = 300, 230
    mx = max(r["diff"] for r in rows) * 1.1
    bars = []
    for k in range(3):
        b = ['<svg viewBox="0 0 %d %d" role="img" aria-label="%s: audible change per gem, dB">' % (bw, bh, KNOBS[k])]
        thr = 92 + (bw - 92 - 40) * DIFF_LOW / mx
        b.append('<line class="grid dash" x1="%.1f" x2="%.1f" y1="4" y2="%d"/>' % (thr, thr, bh - 18))
        b.append('<text class="ax" x="%.1f" y="%d" text-anchor="middle">%.1f dB</text>' % (thr, bh - 4, DIFF_LOW))
        for g in range(8):
            r = next(r for r in rows if r["g"] == g and r["k"] == k)
            y = 6 + g * 26
            w = (bw - 92 - 40) * r["diff"] / mx
            b.append('<text class="lab" x="86" y="%d" text-anchor="end">%s</text>' % (y + 14, GEMS[g]))
            b.append('<g class="hit"><title>%s %s: %.1f dB from the plain effect; depth %.0f%%</title>'
                     '<rect class="bar%s" x="92" y="%d" width="%.1f" height="18" rx="3"/>'
                     '<rect x="0" y="%d" width="%d" height="24" fill="transparent"/></g>' % (
                         GEMS[g], KNOBS[k], r["diff"], r["depth"], " low" if r["diff"] < DIFF_LOW else "", y,
                         max(w, 2), y - 3, bw))
            b.append('<text class="val" x="%.1f" y="%d">%.1f</text>' % (92 + max(w, 2) + 4, y + 14, r["diff"]))
        b.append("</svg>")
        bars.append('<figure class="bc"><figcaption><b>%s</b></figcaption>%s</figure>' % (KNOBS[k], "".join(b)))
    trs = "".join("<tr><td>%s</td><td>%s</td><td>%s</td><td class='n'>%.0f%%</td><td class='n'>%.1f</td>"
                  "<td class='n'>%+.2f</td><td class='n'>%+.1f</td><td class='n'>%.2f</td>"
                  "<td>%s (%.2f)</td><td>%s</td></tr>" % (
                      GEMS[r["g"]], KNOBS[r["k"]], html.escape(SHAPE[r["g"]][r["k"]]), r["depth"], r["diff"],
                      r["bri"], r["wid"], r["rhy"],
                      GEMS[r["near"]], r["nc"], html.escape(r["flag"])) for r in rows)
    flagged = [r for r in rows if r["flag"]]
    data = json.dumps(curves, separators=(",", ":"))
    doc = """<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gem shaping check</title>
<style>
:root{--surface:#fcfcfb;--panel:#f3f2ef;--ink:#0b0b0b;--ink2:#52514e;--mute:#8a8984;--grid:#e2e1dc;--s1:#2a78d6;--knob:#9b9a94;--warn:#b25b00}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--surface:#1a1a19;--panel:#232321;--ink:#f0efec;--ink2:#c3c2b7;--mute:#8f8e86;--grid:#383835;--s1:#3987e5;--knob:#77766f;--warn:#f0a35a}}
:root[data-theme="dark"]{--surface:#1a1a19;--panel:#232321;--ink:#f0efec;--ink2:#c3c2b7;--mute:#8f8e86;--grid:#383835;--s1:#3987e5;--knob:#77766f;--warn:#f0a35a}
body{background:var(--surface);color:var(--ink);font:14px/1.45 system-ui,sans-serif;margin:0;padding:20px 16px 40px;max-width:1100px;margin:auto}
h1{font-size:20px;margin:0 0 4px}h2{font-size:16px;margin:28px 0 6px}p{color:var(--ink2);margin:4px 0 10px;max-width:75ch}
.legend{display:flex;gap:16px;font-size:13px;color:var(--ink2);margin:6px 0 10px}.legend i{display:inline-block;width:18px;height:2px;vertical-align:middle;margin-right:6px}
.grid3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}
.sm{margin:0;background:var(--panel);border-radius:6px;padding:8px;position:relative}
.sm figcaption{font-size:12.5px;color:var(--ink)}.mut{color:var(--mute)}.nums{font-size:12px;color:var(--ink2);margin-top:2px}
.flag{color:var(--warn);font-weight:600}
svg{width:100%;height:auto;display:block}
.grid{stroke:var(--grid);stroke-width:1}.dash{stroke-dasharray:3 3}
.knob{fill:none;stroke:var(--knob);stroke-width:1.5;stroke-dasharray:4 3}.shaped{fill:none;stroke:var(--s1);stroke-width:1.5}
.cross{stroke:var(--ink2);stroke-width:1;opacity:0}
.tip{position:absolute;pointer-events:none;background:var(--surface);color:var(--ink);border:1px solid var(--grid);border-radius:4px;padding:3px 6px;font-size:12px;display:none;white-space:nowrap;z-index:2}
.bars{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:14px}.bc{margin:0}
.bc rect.bar0,.bc rect[class^=bar]{fill:var(--s1)}.bc rect.low{fill:var(--knob)}
.lab,.val,.ax{font-size:11px;fill:var(--ink2)}.hit:hover rect[class^=bar]{opacity:.8}
table{border-collapse:collapse;width:100%;font-size:13px}th,td{text-align:left;padding:4px 6px;border-bottom:1px solid var(--grid)}td.n{text-align:right;font-variant-numeric:tabular-nums}
th{color:var(--ink2);font-weight:600}
ul{margin:4px 0 0 18px;padding:0;color:var(--ink2)}
@media (max-width:720px){.grid3,.bars{grid-template-columns:1fr}}
</style></head><body>
<h1>Gem shaping check: @@EF@@</h1>
<p>A first pass to steer listening, not a verdict. LEAD (FM KALIMBA) over the demo loop, the effect on one knob at a time.
<b>Shaping depth</b>: how far the gem moves the amount away from the knob over the bar at 127.
<b>Change</b>: the effect's level, taken from the audio, against the same effect unshaped, mean dB difference over that bar (1/64-bar windows).
<b>Brightness</b> and <b>width</b>: the effect alone against the plain effect's (octaves of spectral centre; side against mid, dB): what the character does (§1.3c).
<b>Timing</b>: how differently the notes land (1 - the correlation of the onsets with the plain effect's; 0 the same).
Flags: change under @@FL@@ dB, brightness under 0.25 octave, width under 2 dB AND timing under 0.15 = likely subtle; a change pattern correlating over @@AL@@ with another gem's = close to it.</p>
<h2>Flagged (@@NF@@ of 24)</h2>
<ul>@@FLAGS@@</ul>
<h2>Shaped amount, two bars from the knob turned to 127</h2>
<div class="legend"><span><i style="border-top:2px dashed var(--knob)"></i>knob amount</span><span><i style="background:var(--s1)"></i>shaped amount</span><span class="mut">dashed line: the sweep down starts</span></div>
<div class="grid3">@@GRID@@</div>
<h2>Audible change from the plain effect, per gem</h2>
<p>Grey bars fall under the @@FL@@ dB line. Hover a bar for its numbers.</p>
<div class="bars">@@BARS@@</div>
<h2>All the numbers</h2>
<table><thead><tr><th>gem</th><th>knob</th><th>shape</th><th>depth</th><th>change dB</th><th>brightness, oct</th><th>width, dB</th><th>timing</th><th>closest gem (r)</th><th>flag</th></tr></thead><tbody>@@TRS@@</tbody></table>
<div class="tip" id="tip"></div>
<script>
const C=@@DATA@@, tip=document.getElementById('tip');
document.querySelectorAll('.sm').forEach(f=>{const c=C[+f.dataset.i],s=f.querySelector('svg'),cr=s.querySelector('.cross'),T=@@TMAX@@;
s.addEventListener('mousemove',e=>{const b=s.getBoundingClientRect(),vx=(e.clientX-b.left)/b.width*@@W@@,t=(vx-@@P@@)/(@@W@@-2*@@P@@)*T;
let i=0;while(i<c.t.length-1&&c.t[i]<t)i++;cr.setAttribute('x1',vx);cr.setAttribute('x2',vx);cr.style.opacity=.5;
const fb=f.getBoundingClientRect();tip.style.display='block';tip.style.left=(e.clientX+12+window.scrollX)+'px';tip.style.top=(e.clientY-10+window.scrollY)+'px';
tip.textContent=c.t[i].toFixed(2)+' s · knob '+Math.round(c.x[i]*100)+'% · shaped '+Math.round(c.s[i]*100)+'%';});
s.addEventListener('mouseleave',()=>{cr.style.opacity=0;tip.style.display='none';});});
</script></body></html>"""
    flags = "".join("<li><b>%s %s</b> (%s): %s; depth %.0f%%, change %.1f dB</li>" % (
        GEMS[r["g"]], KNOBS[r["k"]], html.escape(SHAPE[r["g"]][r["k"]]), html.escape(r["flag"]), r["depth"],
        r["diff"]) for r in flagged) or "<li>none</li>"
    sub = {"EF": ef.upper(), "DL": "%.0f" % DEPTH_LOW, "FL": "%.1f" % DIFF_LOW, "AL": "%.2f" % ALIKE,
           "NF": str(len(flagged)), "FLAGS": flags, "GRID": grid, "BARS": "".join(bars), "TRS": trs, "DATA": data,
           "TMAX": "%.4f" % tmax, "W": str(W), "P": str(P)}
    for k, v in sub.items():
        doc = doc.replace("@@%s@@" % k, v)
    open(os.path.join(out, "gem_fx_charts.html"), "w").write(doc)


if __name__ == "__main__":
    main()
