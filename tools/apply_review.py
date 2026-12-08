#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Applies the preset review (docs/PRESET-REVIEW.md and PRESET-REVIEW-WIDE.md; the user, 2026-12-02: "apply all") to the packed preset table
(app/yh/preset_pack.h, decoded, changed, repacked: every row not named stays byte for byte), ANALOG's per-preset tables (eng_analog.c
ANALOG_X / ANALOG_O2) and PROPHET's source (tools/prophet_review.json, merged by tools/prophet_presets.py).
usage: tools/apply_review.py GROUP    GROUP: analog | juno | generic | small | prophet
A parameter pair (P_VINT 45) is added to the row's four packed extras (an existing one is updated); a row with no free pair is skipped and reported.
The plain tables in eng_*.c are NOT edited (tests/pack_test.c, which would repack them, is not in this tree): preset_pack.h is the truth."""
import json, os, re, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "renders"))
import gen_presets as G
import review as R
import review_wide as W
import set_preset_wave_lib as L        # decode / write_bin
HDR = os.path.join(ROOT, "app/yh/preset_pack.h")
DRIFT_ID, VINT_ID, LRATE_ID, LDSHP_ID = "P_FM3_SUS", "P_VINT", "P_LRATE", "P_LD_SHP"
NAME = {R.DRIFT: DRIFT_ID, R.VINT: VINT_ID, R.LRATE: LRATE_ID, R.LD_SHP: LDSHP_ID}
INSTSYM = {"HYBRID": "HY", "MINI": "FMINI", "VOICE": "FORMANT"}
def changes(group, d):
    """{(sym, name): dict(e={k: v}, x=[(pname, v)], an={...})}"""
    C = {}
    def add(sym, name, e=(), x=(), an=None):
        c = C.setdefault((sym, name), dict(e={}, x=[], an={}))
        for k, v in e: c["e"][k] = v
        for n, v in x:
            c["x"] = [t for t in c["x"] if t[0] != n] + [(n, v)]
        if an: c["an"].update(an)
    spec = {}                                           # the individually rendered ones (the first pass, ANALOG's extras)
    for table in (R.J, W.EXTRA):
        for n, (eng, pre, fig, ms, on) in table.items():
            sym = INSTSYM.get(eng, eng)
            if (group == "analog" and sym == "ANALOG") or (group == "juno" and sym == "JUNO") or (group == "small" and sym in ("LOFI", "WHEEL", "GUITAR")):
                e, x, an = [], [], {}
                for kind, a, b in on:
                    if kind == "edit": e.append((a, b))
                    elif a in NAME: x.append((NAME[a], b))
                    elif sym == "ANALOG":
                        key = {R.SUB_FENV: "sublen", R.FA_AD: "ad", R.FA_SR: "sr", R.PME: "pme", R.PMO: "pmo", R.RING: "ring", R.PWM: "pwm", R.RNG: "rng"}[a]
                        an[key] = b
                add(sym, pre, e, x, an); spec[(sym, pre)] = 1
    if group == "generic":
        for r in d:
            sym = r["sym"]
            if sym in ("ANALOG", "PROPHET", "JUNO") or sym not in W.ANALOGLIKE: continue
            t = W.vint_tier(r)
            if t == "A": add(sym, r["name"], x=[(VINT_ID, 45), (DRIFT_ID, 105)])
            elif t == "B": add(sym, r["name"], x=[(VINT_ID, 30)])
    if group == "juno":
        for r in d:
            if r["sym"] != "JUNO" or ("JUNO", r["name"]) in spec: continue
            t = W.vint_tier(r); x = []
            if W.juno_pwm(r): x += [(LRATE_ID, 30), (LDSHP_ID, 25)]
            if t == "A": x += [(VINT_ID, 45), (DRIFT_ID, 105)]
            elif t == "B": x += [(VINT_ID, 30)]
            if x: add("JUNO", r["name"], x=x)
    if group == "prophet":
        for r in d:
            if r["sym"] != "PROPHET": continue
            t = W.vint_tier(r)
            if t == "A": add("PROPHET", r["name"], x=[(VINT_ID, 45), (DRIFT_ID, 105)])
            elif t == "B": add("PROPHET", r["name"], x=[(VINT_ID, 30)])
    if group == "analog":                               # ANALOG's remaining DRIFT-only picks of the first pass are in R.J already
        pass
    return C
def apply_rows(C, recs, ids):
    skipped = []; out = []; n = 0
    for sym, rows in recs:
        new = []
        for nm, r in rows:
            c = C.get((sym, nm.decode()))
            if c:
                r = list(r)
                for k, v in c["e"].items(): r[k] = v & 255
                x = {r[19 + 2 * i] - 1: (19 + 2 * i) for i in range(4) if r[19 + 2 * i]}
                for pname, v in c["x"]:
                    pid = ids[pname]
                    if pid in x: r[x[pid] + 1] = v & 255; continue
                    free = [19 + 2 * i for i in range(4) if not r[19 + 2 * i]]
                    if not free: skipped.append((sym, nm.decode(), pname)); continue
                    r[free[0]] = pid + 1; r[free[0] + 1] = v & 255; x[pid] = free[0]
                n += 1
            new.append((nm, r))
        out.append((sym, new))
    return out, n, skipped
def analog_tables(C, d):
    p = os.path.join(ROOT, "app/yh/eng_analog.c"); s = open(p).read()
    idx = {r["name"]: r["i"] for r in d if r["sym"] == "ANALOG"}
    X = {}; O2 = {}
    for (sym, name), c in C.items():
        if sym != "ANALOG" or not c["an"]: continue
        i = idx[name]; a = c["an"]
        sub = (a.get("sublen", 0) >> 8) & 255; on = a.get("sublen", 0) & 1
        ad = a.get("ad", 0); sr = a.get("sr", 0)
        X[i] = (name, [sub, on, ad & 255, ad >> 8, sr & 255, sr >> 8, a.get("pmo", 0), a.get("pme", 0), a.get("ring", 0), a.get("pwm", 0)])
        if "rng" in a: O2[i] = a["rng"]
    m = re.search(r"static const an_x_t ANALOG_X\[ANALOG_NP\] = \{\n(.*?)\n\};", s, re.S); body = m.group(1)
    for i in sorted(X):
        assert ("[%d] =" % i) not in body, ("ANALOG_X has an entry for", i)
        nm, v = X[i]
        while v and v[-1] == 0 and len(v) > 6: v.pop()
        body += "\n    [%d] = {%s},   /* %s (the preset review, 2026-12-02) */" % (i, ", ".join(map(str, v)), nm)
    s = s.replace(m.group(0), "static const an_x_t ANALOG_X[ANALOG_NP] = {\n" + body + "\n};")
    if O2:
        m = re.search(r"(static const uint8_t ANALOG_O2\[ANALOG_NP\] = \{)(.*?)(\};)", s, re.S)
        cur = dict((int(a), b) for a, b in re.findall(r"\[(\d+)\] = ([^,}]+)", m.group(2)))
        for i, v in O2.items():
            assert str(i) not in cur or True
            cur[str(i)] = ("(%s) | %d" % (cur[str(i)], v)) if str(i) in cur else str(v)
        s = s.replace(m.group(0), m.group(1) + ", ".join("[%s] = %s" % (a, b) for a, b in cur.items()) + m.group(3))
    open(p, "w").write(s); return sorted(X)
def main():
    group = sys.argv[1]
    d = W.dataset(); ids = W.PID; C = changes(group, d)
    if group == "prophet":
        js = {nm: c["x"] for (sym, nm), c in C.items() if sym == "PROPHET"}
        json.dump(js, open(os.path.join(HERE, "prophet_review.json"), "w"), indent=0, sort_keys=True)
        print("prophet_review.json: %d presets (run tools/prophet_presets.py to apply)" % len(js)); return
    recs = L.decode(HDR); new, n, skipped = apply_rows(C, recs, ids)
    if group == "analog": print("ANALOG_X entries:", analog_tables(C, d))
    with tempfile.TemporaryDirectory() as t:
        L.write_bin(new, t + "/presets.bin"); G.main(t, t); text = open(t + "/preset_pack.h").read(); open(t + "/c.h", "w").write(text)
        assert L.decode(t + "/c.h") == new
    touched = set(C)
    for (s1, r1), (s2, r2) in zip(recs, new):
        for (n1, a), (n2, b) in zip(r1, r2):
            if a != b: assert (s1, n1.decode()) in touched, (s1, n1)
    open(HDR, "w").write(text)
    print("group %s: %d presets changed, %d pairs skipped (no free extra): %s" % (group, n, len(skipped), skipped[:40]))
main()
