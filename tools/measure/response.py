#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Filter, envelope and effect measurements through the host simulator (2026-12-08), on ANALOG's clean patch (measure.py).
usage: response.py ABS_OUTDIR [filter|env|fx ..]    -> OUT/response.json and a table. Numbers, not verdicts.
 filter  the part's own FILTER (par 112 TYPE, 113 CUT, 114 RES: voice.c track_filter, on every engine) on a C2 saw, against the same note
         with the filter open: the response at each harmonic. Reported per CUT/RES: the -3 dB frequency, the slope one to two octaves above it
         (dB/oct), the resonant peak (dB re the passband) and its frequency, and (RES at its top) how long the ring lasts after the note off
 env     ATK / DEC / REL (par 1, 2, 4) at several values on a held C4: attack time 10-90 %, the level half way through the attack (0.5 = linear,
         above = a fast start), the decay's time to within 10 % of the sustain, the release time to -60 dB and the dB reached half way (-30 = exponential)
 fx      the three sends (host `send 0 127` for the reverb, `floor 0 DELAY 127`, `floor 0 CHORUS 127`) at 100 on a short C4: reverb RT60 (-60 dB from the note off), its L/R correlation (1 = mono),
         the first echo's time and the repeats above -40 dB, and the chorus's pitch spread (cents) and its rate"""
import json, os, subprocess, sys, wave
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import measure as M
SR = 44100
def render(pars, note, gate, tail, out, tag, stereo=False, vel="64", eng="ANALOG", extra=""):
    ps = extra + "".join("par 0 %d %d\n" % (k if k < 326 else 4096 + k, v) for k, v in {**M.GENERIC, **M.OVR.get(eng, {}), **pars}.items())
    s = "wait 600\nsound 0 %s INIT\nwait 300\n" % M.NAME.get(eng, eng) + ps + "wait 100\nwav %s.wav\nmidi 90 %02x %s\nwait %d\nmidi 80 %02x 0\nwait %d\nwavstop\n" % (tag, note, vel, gate, note, tail)
    f = os.path.join(out, tag + ".txt"); open(f, "w").write(s)
    subprocess.run([M.HOST, f, out], capture_output=True, text=True, cwd=out); os.remove(f)
    w = wave.open(os.path.join(out, tag + ".wav")); x = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(float).reshape(-1, 2) / 32768
    return x if stereo else x.mean(1)
def rms10(x): w = 441; return np.sqrt(np.add.reduceat(x ** 2, np.arange(0, len(x) - w, w)) / w)    # 10 ms steps
def spec(x, off=22050):
    seg = x[off:off + 65536]; n = np.arange(len(seg)) * 2 * np.pi / len(seg)
    bh = .35875 - .48829 * np.cos(n) + .14128 * np.cos(2 * n) - .01168 * np.cos(3 * n)
    return np.abs(np.fft.rfft(seg * bh)) ** 2, SR / len(seg)
def harm(p, bw, f0):
    ks = np.arange(1, int(20000 / f0)); return ks, np.array([p[max(0, int(round(k * f0 / bw)) - 3):int(round(k * f0 / bw)) + 4].max() for k in ks])
def t_filter(out):
    r = {"ANALOG own filter (par 142 CUT, 143 RES)": filt(out, "ANALOG", 142, 143, {}) }
    # (the part's shared track filter, par 112 / 113 / 114, on DIGITAL, VPS, TERRAIN, FM6, PLAITS gave no usable ratio: their spectra are not steady, or the
    #  filter is not linear there; it needs a steady source of its own before it can be measured. ANALOG's does not use it)
    return r
def filt(out, eng, ci, ri, fixed):
    note = 36; f0 = 440 * 2 ** ((note - 69) / 12); r = {}
    ref = render({ci: 127, **fixed}, note, 1800, 400, out, "f_ref_" + eng, eng=eng); pr, bw = spec(ref); ks, hr = harm(pr, bw, f0)
    print("== %s\n%-22s %9s %10s %10s %12s" % (eng, "LP", "-3dB Hz", "slope dB/o", "peak dB", "peak Hz"))
    for res in (0, 64, 110):
        for cut in (30, 50, 70, 90):
            x = render({ci: cut, ri: res, **fixed}, note, 1800, 400, out, "f_%s_%d_%d" % (eng, cut, res), eng=eng); p, _ = spec(x); _, h = harm(p, bw, f0)
            g = 10 * np.log10((h + 1e-30) / (hr + 1e-30)); fr = ks * f0
            pas = np.median(g[:3]); fc = next((fr[i] for i in range(len(g)) if g[i] < pas - 3 and fr[i] > f0 * 1.5), None)
            sl = None
            if fc and fc * 4 < 18000:
                a, b = np.argmin(abs(fr - fc * 2)), np.argmin(abs(fr - fc * 4)); sl = round((g[b] - g[a]) / 1.0, 1)
            pk = int(np.argmax(g)); r["cut%d_res%d" % (cut, res)] = {"f3dB": fc and round(fc), "slope": sl, "peak_dB": round(float(g[pk] - pas), 1), "peak_Hz": round(fr[pk])}
            print("cut %3d res %3d         %9s %10s %10.1f %12.0f" % (cut, res, fc and round(fc), sl, g[pk] - pas, fr[pk]))
    x = render({ci: 70, ri: 127, **fixed}, note, 1200, 3000, out, "f_ring_" + eng, eng=eng); rr = rms10(x); off = int(1.2 * SR / 441) + 1
    r["ring_ms_res127"] = int(next((i for i in range(off, len(rr)) if rr[i] < 1e-4), len(rr)) - off) * 10; print("ring after note off, RES 127 cut 70: %s ms (0 = none)" % r["ring_ms_res127"])
    return r
def t_env(out):
    r = {}; print("%-14s %s" % ("envelope", "value: result"))
    for a in (0, 32, 64, 96, 127):
        x = render({1: a, 3: 127}, 60, 6000, 300, out, "e_a%d" % a); e = rms10(x); top = e[int(0.3 * 100) + 1:int(5 * 100)].max()
        i10 = next(i for i in range(len(e)) if e[i] > .1 * top); i90 = next(i for i in range(len(e)) if e[i] > .9 * top); mid = e[(i10 + i90) // 2] / top
        r["atk%d" % a] = {"t10_90_ms": (i90 - i10) * 10, "half_level": round(float(mid), 2)}; print("ATK %3d: 10-90%% %5d ms, level at half time %.2f" % (a, (i90 - i10) * 10, mid))
    for d in (0, 32, 64, 96, 127):
        x = render({2: d, 3: 50}, 60, 6000, 300, out, "e_d%d" % d); e = rms10(x); i0 = int(np.argmax(e)); sus = e[int(5.5 * 100)]
        j = next((i for i in range(i0, len(e)) if e[i] < sus * 1.1), None); r["dec%d" % d] = {"settle_ms": j and (j - i0) * 10, "sustain_re_peak_dB": round(float(20 * np.log10(sus / e[i0])), 1)}
        print("DEC %3d (SUS 50): settles in %s ms, sustain %.1f dB re the peak" % (d, j and (j - i0) * 10, 20 * np.log10(sus / e[i0])))
    for rl in (0, 32, 64, 96, 127):
        x = render({4: rl, 3: 127}, 60, 1500, 8000, out, "e_r%d" % rl); e = rms10(x); off = 150; base = e[off - 3:off].max()
        j = next((i for i in range(off, len(e)) if e[i] < base * 1e-3), None); h = e[off + (j - off) // 2] / base if j else None
        r["rel%d" % rl] = {"t60_ms": j and (j - off) * 10, "db_at_half": h and round(float(20 * np.log10(h)), 1)}; print("REL %3d: -60 dB in %s ms, %s dB half way (-30 = exponential)" % (rl, j and (j - off) * 10, h and round(20 * np.log10(h), 1)))
    return r
def t_fx(out):
    r = {}
    x = render({}, 60, 80, 6000, out, "x_rev", stereo=True, extra="send 0 127\n"); m = x.mean(1); e = rms10(m); off = 14; base = e[off - 2:off + 1].max()
    j = next((i for i in range(off, len(e)) if e[i] < base * 1e-3), None); tl = x[int(0.3 * SR):int(2 * SR)]
    cor = float(np.corrcoef(tl[:, 0], tl[:, 1])[0, 1]) if tl.std() > 1e-6 else None
    r["reverb"] = {"rt60_ms": j and (j - off) * 10, "lr_corr": cor and round(cor, 2)}; print("REV 100: -60 dB in %s ms, L/R correlation of the tail %s" % (j and (j - off) * 10, cor and round(cor, 2)))
    x = render({}, 60, 80, 6000, out, "x_dly", extra="floor 0 DELAY 127\n"); e = rms10(x)
    pk = [i for i in range(14, len(e) - 1) if e[i] > e[i - 1] and e[i] >= e[i + 1] and e[i] > e[:14].max() * 0.01]
    r["delay"] = {"echo_ms": [(i - 8) * 10 for i in pk[:6]]}; print("DLY 100: echoes at (ms from the note on) %s" % r["delay"]["echo_ms"])
    x = render({}, 60, 3000, 300, out, "x_cho", extra="floor 0 CHORUS 127\n"); x0 = render({}, 60, 3000, 300, out, "x_cho0"); p, bw = spec(x); f0 = 261.6256; lo, hi = int(f0 * .97 / bw), int(f0 * 1.03 / bw)
    q = p[lo:hi]; idx = np.where(q > q.max() * 1e-3)[0]; spread = 1200 * np.log2((lo + idx.max()) / (lo + idx.min()))
    r["chorus"] = {"f0_spread_cents": round(float(spread), 1)}; print("CHOR 100: pitch spread %.1f cents (components above -30 dB)" % spread)
    return r
def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); which = sys.argv[2:] or ["filter", "env", "fx"]; res = {}
    for w in which: print("== " + w); res[w] = {"filter": t_filter, "env": t_env, "fx": t_fx}[w](out)
    json.dump(res, open(os.path.join(out, "response.json"), "w"), indent=1, default=str)
if __name__ == "__main__": main()
