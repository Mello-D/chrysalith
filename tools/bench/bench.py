#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The CPU bench (CPU-AUDIT.md Phase 0): where the audio's time goes, scene by scene, on the host.
#
#   tools/bench/bench.py [SCENE ...] [--runs N] [--cpu C] [--no-build] [--save NAME] [--vs NAME] [--level 1|2|both]
#
# SCENE: S1 .. S7 (default all; CPU-AUDIT.md says what each is). It builds the host simulator twice from a copy of app/
# (build/bench/app1, app2: a bench_cfg.h beside it turns app/bench.h's timers on: 1 the stages, 2 inside them too),
# plays each scene's script (written to build/bench/scenes/) N times pinned to one CPU (taskset), keeps each row's
# least, takes the timers' own cost off (a lap timed against itself, x each row's count and those inside it), and
# prints the rows in TSC ticks a sample (~ the host's cycles; the host varies +-10 % run to run, so 4 runs and the
# least). The totals come from the level 1 build (few timers); the stages inside the voices and the effects from level
# 2 (each row's own cost; their sums a little high). --save NAME keeps the results in tools/bench/results/NAME.json;
# --vs NAME prints the change against them.
#
# The host runs the second core's job inline: core 0 here is the audio half less that job, core 1 the job. The
# device's readout is the busier core's (a chunk at a time); the totals here are the window's sums.
import argparse, json, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "build", "bench")
RESULTS = os.path.join(ROOT, "tools", "bench", "results")
BAR = 2667                                   # demo.txt: 90 BPM, a bar in ms
LAYERS = ["WOBBLE", "SAT", "WEAR", "CRACKLE", "CRUSH", "LOWPASS", "CHORUS", "PAN", "DRIVE", "DELAY", "RES", "SHIMMER",
          "GRAINS", "FREEZE", "RING", "PHASER", "FOLD", "PATTERN", "DOWNS", "AMP", "RADIO", "PHONE", "FORMANT",
          "SPUTTER", "GLITCH", "TAPESTOP", "WARP", "COLOUR", "SUBOCT", "OCTUP"]   # (bench_syn.c's, not RESLEN / CHAOS)


# ------------------------------------------------------------------------------------------------- the scenes ---
def demo_loop():
    """demo.txt up to its knob renders: CHORDS, BASS and LEAD recorded over 4 bars, stopped, LEAD selected"""
    demo = open(os.path.join(ROOT, "app/tests/demo.txt")).read().splitlines()
    cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-age"))
    return [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"
            and not l.startswith("expect nev")]      # (the demo's event counts are its own test, not the bench's)


def drum_beat():
    """DRUMS (track 4, STUDIO KIT) recorded over the loop (tools/renders/gem_fx.py's beat); then stopped, LEAD
    selected"""
    K = {"BD": 7, "SD": 9, "CH": 12, "OH": 14, "TM": 16, "RS": 18}
    BEAT = [{"BD": 115, "CH": 90}, {"CH": 55}, {"CH": 80}, {"CH": 55}, {"SD": 110, "CH": 85}, {"CH": 55},
            {"BD": 95, "CH": 80}, {"CH": 55}, {"BD": 110, "CH": 90}, {"CH": 55}, {"BD": 90, "CH": 80}, {"CH": 55},
            {"SD": 110, "CH": 85}, {"CH": 55}, {"OH": 85}, {"TM": 80, "RS": 70}]
    s = ["turn ALGO 1", "wait 30", "expect track 3", "tap REC", "wait %d" % BAR]
    for _ in range(4):
        for i, step in enumerate(BEAT):
            s += ["key %d down %d" % (K[n], v) for n, v in step.items()] + ["wait 20"]
            s += ["key %d up" % K[n] for n in step] + ["wait %d" % (BAR // 16 - 20 + (1 if i % 3 == 0 else 0))]
    return s + ["tap REC", "wait 50", "tap PLAY", "wait 2000", "turn ALGO -1", "wait 30", "expect track 2"]


def sixteenths(track, frm, keys, gate=BAR // 32):
    """TRACK recorded from stop (a bar counted in), 4 bars of 16ths held GATE ms (half a step, as fingers play):
    keys[bar][i % len] each step, velocities 85..110 (a dict {key: vel} a step plays several); then stopped. frm: the
    track selected before"""
    s = select(frm, track) + ["tap REC", "wait %d" % BAR]
    for bar in range(4):
        ks = keys[bar % len(keys)]
        for i in range(16):
            step = ks[i % len(ks)]
            step = step if isinstance(step, dict) else {step: 110 if i % 4 == 0 else 85 + 5 * (i % 3)}
            s += ["key %d down %d" % (k, v) for k, v in step.items()] + ["wait %d" % gate]
            s += ["key %d up" % k for k in step] + ["wait %d" % (BAR // 16 - gate + (1 if i % 3 == 0 else 0))]
    return s + ["tap REC", "wait 50", "tap PLAY", "wait 2000"]


def dense_tracks():
    """S2D: the four power-on tracks, each recorded alone with 16ths on every step (the user's device S2,
    2026-11-26); DRUMS selected after"""
    s = ["wait 600", "expect track 0"]
    s += sixteenths(0, 0, [[0], [4], [2], [3]])                       # CHORDS: C F Dm Em, a chord every 16th
    s += sixteenths(1, 0, [[0, 0, 7, 0], [3, 3, 7, 3], [1, 1, 5, 1], [2, 2, 6, 2]])   # BASS: roots and fifths
    s += sixteenths(2, 1, [[7, 9, 11, 12, 11, 9], [10, 12, 14, 12], [8, 9, 11, 9, 8, 7], [9, 11, 12, 14]])  # LEAD
    D = {"BD": 7, "SD": 9, "CH": 12, "OH": 14}
    beat = [{D["BD"]: 115, D["CH"]: 90}, {D["CH"]: 60}, {D["CH"]: 80}, {D["CH"]: 60},
            {D["SD"]: 110, D["CH"]: 85}, {D["CH"]: 60}, {D["BD"]: 95, D["CH"]: 80}, {D["OH"]: 80}]
    return s + sixteenths(3, 2, [beat])


def select(frm, to):
    return ([] if frm == to else ["turn ALGO %d" % (to - frm), "wait 30"]) + ["expect track %d" % to]


def knobs_up(tracks, frm):
    """K2..K4 to 100 % on each track (2 a detent: 64 detents), from track frm selected; the last one selected"""
    s, sel = [], frm
    for t in tracks:
        s += select(sel, t) + ["turn K2 64 2", "turn K3 64 2", "turn K4 64 2", "wait 30"]
        sel = t
    return s, sel


def mute(tracks, sel):
    """TRACKS' K2 MUTE on each (tools/renders/gem_fx.py's way), back on the page"""
    s = ["expect page 0", "turn SELECT 2", "wait 30"]
    for t in tracks:
        s += select(sel, t) + ["turn K2 1", "wait 20"]
        sel = t
    return s + ["turn SELECT -2", "wait 30", "expect page 0"], sel


def scene(name):
    """the scene's script lines"""
    if name == "S1":       # the user's case: CHORDS (FM6 TINE EP, SELENITE: power-on's) chords, K2..K4 100 %
        s = ["# S1: CHORDS (TINE EP, SELENITE) chords, K2..K4 100 %: 4 x (C F Dm Em, each 2 s, strummed)",
             "wait 600", "expect track 0", "turn K2 64 2", "turn K3 64 2", "turn K4 64 2", "wait 500", "bench start"]
        for _ in range(4):
            for k in (0, 4, 2, 3):
                s += ["key %d down 100" % k, "wait 300", "strum 7 15 40", "wait 1700", "key %d up" % k]
        return s + ["bench stop S1"]
    if name == "S2":       # the worst case: the four power-on tracks playing the loop, every one's K2..K4 100 %
        s = ["# S2: demo.txt's loop (CHORDS BASS LEAD) and a drum beat playing, all four tracks' K2..K4 100 %"]
        s += demo_loop() + drum_beat()
        k, sel = knobs_up([2, 1, 0, 3], 2)
        return s + k + ["tap PLAY", "wait 1500", "bench start", "wait %d" % (8 * BAR), "bench stop S2"]
    if name == "S2D":      # the device's S2: the four power-on tracks, 16ths on every one, every K2..K4 100 %
        s = ["# S2D: the four power-on tracks (their sounds and gems), 16ths on every track, all K2..K4 100 %"]
        k, sel = knobs_up([3, 2, 1, 0], 3)
        return s + dense_tracks() + k + ["tap PLAY", "wait 1500", "bench start", "wait %d" % (8 * BAR),
                                         "bench stop S2D"]
    if name == "S3":       # everyday: CHORDS and DRUMS playing (BASS, LEAD muted), the knobs as at power-on
        s = ["# S3: the loop's CHORDS and the drum beat playing (BASS and LEAD muted), the knobs at power-on's"]
        m, sel = mute([1, 2], 2)
        return s + demo_loop() + drum_beat() + m + ["tap PLAY", "wait 1500", "bench start", "wait %d" % (8 * BAR),
                                                    "bench stop S3"]
    if name == "S4":       # each engine alone: its first preset, a chord of four held on part 0, no effects
        s = ["# S4: each engine on part 0 (its first preset), C3 G3 C4 E4 held, no effects (floors 0 too)",
             "wait 600"]
        for e in engines():
            s += ["bench sound 0 %s 0" % e, "bench fx 0 none 0", "wait 300", "bench notes 0 100 48 55 60 64",
                  "wait 300", "bench start", "wait 2000", "bench stop %s" % e, "bench up 0", "wait 1500"]
        return s
    if name == "S5":       # each effect alone at full on part 0 (TINE EP), a chord re-struck for each
        s = ["# S5: part 0 (TINE EP), C3 G3 C4 E4 held, each effect alone at 1.0 (floors 0), and none",
             "wait 600"]
        for L in ["none"] + LAYERS:
            s += ["bench fx 0 %s %s" % (L, "0" if L == "none" else "1"), "bench notes 0 100 48 55 60 64",
                  "wait 600", "bench start", "wait 1500", "bench stop %s" % L, "bench up 0", "wait 300"]
        return s
    if name == "S6":       # idle: power-on's project, nothing playing
        return ["# S6: power-on, nothing playing", "wait 2000", "bench start", "wait 6000", "bench stop S6"]
    if name == "S7":       # the sequencer and arps busy: the loop playing, CHORDS and LEAD arpeggiated (HOLD)
        s = ["# S7: the loop playing; CHORDS' and LEAD's arps on (UP, 1/16, HOLD), a chord held into CHORDS' arp"]
        s += demo_loop()
        sel = 2
        for t in (0, 2):
            s += select(sel, t) + ["tap ARP", "wait 80", "expect page 30", "turn K1 1", "wait 30", "expect arpon 1",
                                   "turn SELECT 1", "wait 80", "expect page 30", "expect erow 1", "turn K3 1", "wait 30",
                                   "turn SELECT -1", "wait 30", "tap ARP", "wait 80"]
            sel = t
        s += select(sel, 0) + ["key 0 down 100", "wait 200", "key 0 up", "tap PLAY", "wait 1500", "bench start",
                               "wait %d" % (8 * BAR), "bench stop S7"]
        return s
    if name in ("TA", "TB", "TC", "TD") or (len(name) == 2 and name[0] in "YZ" and name[1] in "ABCDE"):
        # the test projects (tools/bench/testsong.py: T, testsong2.py: Y, testsong3.py: Z): the section loaded, played
        sec = "ABCDE".index(name[1])
        bak = os.path.join(ROOT, "tools/bench/chrysalith-cpu-tests%s.bak" % {"T": "", "Y": "2", "Z": "3"}[name[0]])
        if not os.path.exists(bak):
            raise SystemExit("bench: %s needs tools/bench/testsong.py first" % name)
        s = ["# %s: the test project's section %s (PROJECT 4), loaded as on the FM-1 and played" % (name, name[1]),
             "wait 600", "restore %s" % bak, "expect restore_rc 0", "wait 100", "tap SAVE", "wait 30",
             "expect page 40", "expect proj 3"]
        s += ["turn K2 1"] * sec + ["turn K3 1", "wait 30", "tap OCT+", "wait 300", "tap HOME", "wait 30",
                                    "tap PLAY", "wait 1500", "bench start", "wait %d" % (8 * BAR), "bench stop %s" % name]
        return s
    raise SystemExit("no scene %s" % name)


def engines():
    """synth.h's engine names (synth.c's SYN_ENGI order), from the source"""
    src = open(os.path.join(ROOT, "app/synth/synth.h")).read()
    body = src[src.index("enum { SYN_ACID"):src.index("SYN_NENGINES };")]
    return [n[4:] for n in re.findall(r"\bSYN_[A-Z0-9]+", body)]


# ------------------------------------------------------------------------------------------------- building ---
def build(level, defs=()):
    app = os.path.join(OUT, "app%d" % level)
    os.makedirs(app, exist_ok=True)
    subprocess.run(["rsync", "-a", "--delete", "--exclude=/build", "--exclude=/bench_cfg.h",
                    os.path.join(ROOT, "app") + "/", app + "/"], check=True)
    cfg = os.path.join(app, "bench_cfg.h")
    want = ("".join("#define %s\n" % c for c in defs) + "#define CHRYS_BENCH %d\n#include <stdint.h>\n"
            "static inline uint64_t bn_tsc(void)   /* the x86 time-stamp counter (x86intrin.h clashes with the app) */\n"
            "{\n    uint32_t lo, hi;\n    __asm__ volatile(\"rdtsc\" : \"=a\"(lo), \"=d\"(hi));\n"
            "    return (uint64_t)hi << 32 | lo;\n}\n" % level)
    if not os.path.exists(cfg) or open(cfg).read() != want:
        open(cfg, "w").write(want)
    py = os.path.join(ROOT, "base/.venv/bin/python")
    r = subprocess.run([py if os.path.exists(py) else sys.executable, os.path.join(ROOT, "base/tools/build.py"), app,
                        "--host"], capture_output=True, text=True)
    exe = os.path.join(app, "build/host/chrysalith_host")
    if r.returncode or not os.path.exists(exe):
        sys.exit("bench: the level %d build failed\n%s" % (level, r.stderr[-3000:]))
    return exe


def run(exe, script, cpu):
    """one run: the records (one per bench stop)"""
    work = os.path.join(OUT, "run")
    os.makedirs(work, exist_ok=True)
    out = os.path.join(work, "rows.jsonl")
    if os.path.exists(out):
        os.remove(out)
    r = subprocess.run(["taskset", "-c", str(cpu), exe, script, work], capture_output=True, text=True,
                       env={**os.environ, "CHRYS_BENCH_OUT": out})
    if r.returncode or "FAIL" in r.stdout or not os.path.exists(out):
        sys.exit("bench: %s failed\n%s%s" % (script, r.stdout[-3000:], r.stderr[-2000:]))
    return [json.loads(l) for l in open(out)]


# ------------------------------------------------------------------------------------------------ the sums ---
def corrected(rec):
    """a record's rows, the timers' own cost off, ticks a sample: {name: [core0, core1]}; with the derived rows
    "core" (the audio's time on each core: core 0 the audio half less the second core's job, which the host runs
    inline) and "sums" (parts_into's own: the parts' sums, their memsets)"""
    rows, n, cal = rec["rows"], rec["samples"], rec["cal"]
    cnt = {k: (v[1], v[3]) for k, v in rows.items() if k != "cal"}
    L2 = [k for k in cnt if k.startswith(("voices.", "fx."))]
    PV = [k for k in cnt if re.match(r"part\d\.voices", k)]
    PF = [k for k in cnt if re.match(r"part\d\.fx", k)]
    TWICE = ("split.voices.blocks", "split.fx.layers")     # (the same blocks as rows in PV / PF: no timers of
                                                             # their own, a second END)

    def c(keys, core):
        return sum(cnt[k][core] for k in keys)

    def inner(name, core):
        """the timers that end inside the row on this core, its own END among them"""
        if name in TWICE:
            return 0
        own = cnt[name][core]
        if name == "app (all)":
            return c(cnt, 0) + c(cnt, 1) - c(TWICE, 0) - c(TWICE, 1)
        if name == "synth.chunk (all)":
            return (c(cnt, 0) + c(cnt, 1) - c(TWICE, 0) - c(TWICE, 1) -
                    c(("app (all)", "app.seq", "synth.events"), 0))
        if name == "split.job (all)":
            return c(cnt, 1) - c(TWICE, 1)
        if name == "parts (all)":                           # (less the split's blocks, outside it)
            return own + c(PV + PF + L2, core) - c(TWICE, core) * (1 + 0)
        if name == "split.voices (all)":
            return own + cnt["split.voices.blocks"][core]
        if name == "split.fx (all)":
            return own + cnt["split.fx.layers"][core]
        if name in PV or name in PF:                        # (the level 2 rows inside, shared out by blocks)
            ks = [k for k in L2 if k.startswith("voices." if name in PV else "fx.")]
            tot = c(PV if name in PV else PF, core)
            return own + (c(ks, core) * own // tot if tot else 0)
        return own
    out = {}
    for k, v in rows.items():
        if k == "cal":
            continue
        raw = (v[0], v[2])
        out[k] = [max(0.0, (raw[i] - cal * inner(k, i)) / n) if raw[i] else 0.0 for i in (0, 1)]
    for k in TWICE:                                         # (their second END's cost only)
        out[k] = [max(0.0, (rows[k][2 * i] - cal * cnt[k][i]) / n) for i in (0, 1)]
    c1 = out["split.job (all)"][1]
    out["core"] = [max(0.0, out["app (all)"][0] - c1), c1]
    out["wall"] = [out["core"][0] + out.get("split.wait", [0.0, 0.0])[0], 0.0]   # (the device's readout: core 0's
                                                             # work and its wait for the job)
    out["sums"] = [max(0.0, out["parts (all)"][i] - sum(out[j][i] for j in PV + PF) +
                       out["split.voices.blocks"][i] + out["split.fx.layers"][i]) for i in (0, 1)]
    return out


def least(runs):
    """each row's least over the runs (records matched by label)"""
    best = {}
    for recs in runs:
        for rec in recs:
            rows = corrected(rec)
            b = best.setdefault(rec["label"], {})
            for k, v in rows.items():
                if k not in b:
                    b[k] = v
                else:
                    b[k] = [min(b[k][0], v[0]), min(b[k][1], v[1])]
    return best


def totals(r):
    return tuple(r["core"])


# ------------------------------------------------------------------------------------------------ printing ---
def fmt(x):
    return "%7.1f" % x if x >= 0.05 else "      ."


def delta(now, then):
    if then is None:
        return ""
    d = now - then
    return "  %+6.1f%s" % (d, " (%+.0f %%)" % (100.0 * d / then) if then > 0.5 else "")


def show_scene(name, r, r2, v, v2):
    """a scene's table: r its level 1 rows, r2 level 2's (or None); v, v2 the same saved (--vs) or None"""
    c0, c1 = totals(r)
    print("\n%s  (TSC ticks a sample; least of the runs)%s" % (name, "   change vs saved" if v else ""))
    print("%-34s %7s %7s %7s" % ("", "core0", "core1", "both"))

    def line(label, a, b, then=None):
        print("%-34s %s %s %s%s" % (label, fmt(a), fmt(b), fmt(a + b), delta(a + b, then)))

    def was(key):
        return sum(v[key]) if v and key in v else None
    line("AUDIO (busier: core%d)" % (0 if c0 >= c1 else 1), c0, c1, sum(totals(v)) if v else None)
    w = r["wall"][0]
    print("%-34s %s %s %s%s" % ("WALL (core 0 + its wait: device)", fmt(w), "       ", "       ",
                                delta(w, v["wall"][0]) if v and "wall" in v else ""))
    for k in range(6):
        pv, pf = r["part%d.voices (all)" % k], r["part%d.fx (all)" % k]
        if sum(pv) + sum(pf) >= 0.05:
            line("  part%d voices" % k, pv[0], pv[1], was("part%d.voices (all)" % k))
            line("  part%d effects" % k, pf[0], pf[1], was("part%d.fx (all)" % k))

    line("  parts' sums (parts_into)", *r["sums"], then=was("sums"))
    for key, label in (("plate", "  plate"), ("mix", "  mix"), ("synth.plan", "  plan"),
                       ("synth.events", "  events"), ("app.seq", "  sequencer, arp, MIDI")):
        line(label, r[key][0], r[key][1], was(key))
    sv, sf = r["split.voices.blocks"][1], r["split.fx.layers"][0]
    if sv + sf >= 0.05:
        line("  the split's own (its mix, the swap)", max(0.0, r["split.fx (all)"][0] - sf),
             max(0.0, r["split.voices (all)"][1] - sv), was("split.fx (all)"))
        print("  (the split part: its voices %.1f of the above on core 1, its effects %.1f on core 0)" % (sv, sf))
    if r2:
        print("  inside, level 2 (each stage's own, summed over the parts):")
        rows = [(k, x) for k, x in r2.items() if k.startswith(("voices.", "fx.")) and sum(x) >= 0.05]
        rows.sort(key=lambda kx: (kx[0].split(".")[0], -sum(kx[1])))
        for k, x in rows:
            print("    %-32s %s %s %s%s" % (k, fmt(x[0]), fmt(x[1]), fmt(sum(x)),
                                          delta(sum(x), sum(v2[k]) if v2 and k in v2 else None)))


def show_ranked(name, l1, l2, key, own, v):
    """S4 / S5: a window a label; part 0's row ranked (own: the label's own level 2 row, or None)"""
    print("\n%s  (part 0's %s, TSC ticks a sample; least of the runs)" % (name, key.split(" ")[0]))
    print("  %-14s %7s %7s %7s" % ("", "total", "own", "rest"))
    out = []
    for label, r in l1.items():
        o = sum(l2[label].get(own(label), [0.0, 0.0])) if l2 and label in l2 and own(label) else None
        out.append((sum(r[key]), label, o))
    for tot, label, o in sorted(out, reverse=True):
        then = sum(v[label][key]) if v and label in v else None
        print("  %-14s %s %s %s%s" % (label, fmt(tot), fmt(o) if o is not None else "      -",
                                      fmt(tot - o) if o is not None else "      -", delta(tot, then)))


def eng_row(label):
    return "voices.eng." + label                 # (Yehnah's engine names: the same as synth.h's but MINI, VOICE ..)


def fx_row(label):
    if label == "none":
        return None
    grp = {"PHASER": "end", "CHORUS": "end", "PAN": "end", "DELAY": "end", "PATTERN": "pattern", "GLITCH": "pattern",
           "TAPESTOP": "pattern", "RES": "ring", "SHIMMER": "ring", "GRAINS": "ring", "FREEZE": "ring",
           "COLOUR": "ring"}
    label = {"PHONE": "RADIO", "COLOUR": "SHIMMER", "OCTUP": "SUBOCT", "WARP": "DELAY"}.get(label, label)
    return "fx.%s.%s" % (grp.get(label, "chain"), label)    # (PHONE: RADIO's band pass; COLOUR: SHIMMER's ring;
                                                             # OCTUP: the octaver's; WARP: ECHO's line)


# ---------------------------------------------------------------------------------------------------- main ---
def main():
    ap = argparse.ArgumentParser(description="the CPU bench (CPU-AUDIT.md Phase 0)")
    ap.add_argument("scenes", nargs="*", default=["S1", "S2", "S3", "S4", "S5", "S6", "S7"])
    ap.add_argument("--runs", type=int, default=4)
    ap.add_argument("--cpu", type=int, default=2, help="the CPU the runs are pinned to (taskset)")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--level", default="both", choices=["1", "2", "both"])
    ap.add_argument("--save", metavar="NAME")
    ap.add_argument("--vs", metavar="NAME")
    ap.add_argument("--cfg", action="append", default=[], metavar="'NAME VALUE'",
                    help="a #define for the bench builds (an A/B of a switch in the source), e.g. --cfg 'SYN_KIT2 0'")
    a = ap.parse_args()
    scenes = [s.upper() for s in a.scenes]
    levels = [1, 2] if a.level == "both" else [int(a.level)]
    exe = {}
    for lv in levels:
        exe[lv] = os.path.join(OUT, "app%d" % lv, "build/host/chrysalith_host") if a.no_build else build(lv, a.cfg)
    os.makedirs(os.path.join(OUT, "scenes"), exist_ok=True)
    res = {}
    for sc in scenes:
        path = os.path.join(OUT, "scenes", sc.lower() + ".txt")
        open(path, "w").write("\n".join(scene(sc)) + "\n")
        res[sc] = {}
        for lv in levels:
            res[sc]["l%d" % lv] = least([run(exe[lv], path, a.cpu) for _ in range(a.runs)])
    vs = json.load(open(os.path.join(RESULTS, a.vs + ".json"))) if a.vs else {}
    for sc in scenes:
        l1, l2 = res[sc].get("l1") or res[sc].get("l2"), res[sc].get("l2")
        v1, v2 = vs.get(sc, {}).get("l1"), vs.get(sc, {}).get("l2")
        if sc in ("S4", "S5"):
            show_ranked(sc, l1, l2, "part0.voices (all)" if sc == "S4" else "part0.fx (all)",
                        eng_row if sc == "S4" else fx_row, v1)
        else:
            show_scene(sc, l1[sc], l2[sc] if l2 else None, v1[sc] if v1 else None, v2[sc] if v2 else None)
    if a.save:
        os.makedirs(RESULTS, exist_ok=True)
        old = {}
        p = os.path.join(RESULTS, a.save + ".json")
        if os.path.exists(p):
            old = json.load(open(p))
        old.update({sc: {lk: {lab: {k: [round(x, 1) for x in v] for k, v in rows.items() if sum(v) >= 0.05}
                              for lab, rows in lv.items()} for lk, lv in d.items()} for sc, d in res.items()})
        with open(p, "w") as f:                    # (a scene a line: small enough to keep in the repo)
            f.write("{\n" + ",\n".join("%s: %s" % (json.dumps(k), json.dumps(old[k], sort_keys=True))
                                        for k in sorted(old)) + "\n}\n")
        print("\nsaved: %s" % os.path.relpath(p, ROOT))


if __name__ == "__main__":
    main()
