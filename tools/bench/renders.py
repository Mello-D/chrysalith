#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The CPU audit's render set (CPU-AUDIT.md Phase 0, item 4): the WAVs a change is listened to or checked against.
#
#   tools/bench/renders.py render OUTDIR [--set quick|full]   the set from this tree's host (./build.sh --host first)
#   tools/bench/renders.py check [--set quick|full] [--ref REV] [--jobs N]
#        the set from REV (default HEAD: a worktree in build/bench/ref, built there) and from this tree, compared
#        byte for byte (sha256 of each WAV; the WAVs deleted as they are hashed: the full set is ~2.5 GB of audio).
#        Prints the files that differ, the first of each job first; exit 1 if any.
#
# The sets: quick (seconds): the bench's scenes S1 S2 S3 S7 as WAVs (tools/bench/bench.py's scripts, the window
# recorded), demo.txt's renders, tools/renders/drums.py's kits. full (minutes): quick, tools/renders/all_gems.py (every
# gem on CHORDS and LEAD, K1's choices) and tools/renders/gem_fx.py on every effect (LEAD). The host is deterministic:
# a same-sound saving leaves every file the same.
import argparse, concurrent.futures, glob, hashlib, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import bench                                          # (the scenes' scripts)

WORK = os.path.join(ROOT, "build", "bench")


def scene_wav(name):
    """a bench scene with its window recorded instead of timed (the host without the bench has no bench commands)"""
    out = []
    for l in bench.scene(name):
        if l == "bench start":
            out.append("wav %s.wav" % name.lower())
        elif l.startswith("bench stop"):
            out.append("wavstop")
        elif not l.startswith("bench "):
            out.append(l)
    return out


def jobs(root, out, which):
    """the set's jobs for the tree at root, writing under out: (name, command, cwd, env, its directory)"""
    exe = os.path.join(root, "app/build/host/chrysalith_host")
    js = []
    d = os.path.join(out, "scenes")
    os.makedirs(d, exist_ok=True)
    for sc in ("S1", "S2", "S3", "S7"):
        p = os.path.join(d, sc.lower() + ".txt")
        open(p, "w").write("\n".join(scene_wav(sc)) + "\n")
    js.append(("scenes", "sh -c 'for s in s1 s2 s3 s7; do %s $s.txt . >/dev/null || exit 1; done'" % exe, d, {}, d))
    d = os.path.join(out, "demo")
    os.makedirs(d, exist_ok=True)
    js.append(("demo", "%s %s/app/tests/demo.txt . >/dev/null" % (exe, root), d, {}, d))
    d = os.path.join(out, "drums")
    js.append(("drums", "python3 %s/tools/renders/drums.py %s >/dev/null" % (root, d), root, {}, d))
    if which == "full":
        d = os.path.join(out, "all_gems")
        os.makedirs(d, exist_ok=True)
        js.append(("all_gems", "python3 tools/renders/all_gems.py %s/all_gems.txt && %s %s/all_gems.txt %s >/dev/null"
                   % (d, exe, d, d), root, {}, d))
        src = open(os.path.join(root, "app/crystal/crystal.c")).read()
        for fx in re.findall(r'\{"([^"]+)", CR_HV_', src):
            tag = re.sub(r"[^a-z0-9]+", "_", fx.lower())
            d = os.path.join(out, "gem_fx", tag)
            js.append(("gem_fx/" + tag, "python3 tools/renders/gem_fx.py %s '%s' >/dev/null" % (d, fx), root,
                       {"CHRYS_FX_TRACK": "2"}, d))
    return js


def run_job(job, keep):
    """a job run; its WAVs hashed ({name/file: sha256}) and, unless keep, deleted"""
    name, cmd, cwd, env, d = job
    os.makedirs(d, exist_ok=True)
    r = subprocess.run(cmd, shell=True, cwd=cwd, env={**os.environ, **env}, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("renders: %s failed\n%s%s" % (name, r.stdout[-2000:], r.stderr[-2000:]))
    h = {}
    for f in sorted(glob.glob(os.path.join(d, "*.wav"))):
        h[name + "/" + os.path.basename(f)] = hashlib.sha256(open(f, "rb").read()).hexdigest()
        if not keep:
            os.remove(f)
    return h


def ref_tree(rev):
    """a worktree of rev in build/bench/ref (fm1-base linked in, as this tree has it), its host built"""
    ref = os.path.join(WORK, "ref")
    if not os.path.exists(os.path.join(ref, ".git")):
        if os.path.exists(ref):
            shutil.rmtree(ref)
        subprocess.run(["git", "worktree", "add", "--detach", ref, rev], cwd=ROOT, check=True, capture_output=True)
    else:
        subprocess.run(["git", "checkout", "--detach", "-f", rev], cwd=ref, check=True, capture_output=True)
    base = os.path.join(ref, "base")
    if not os.path.islink(base):
        shutil.rmtree(base, ignore_errors=True)
        os.symlink(os.path.join(ROOT, "base"), base)
    build(ref)
    return ref


def build(root):
    r = subprocess.run(["./build.sh", "--host"], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("renders: the host build in %s failed\n%s" % (root, r.stderr[-3000:]))


def main():
    ap = argparse.ArgumentParser(description="the CPU audit's render set")
    ap.add_argument("mode", choices=["render", "check"])
    ap.add_argument("outdir", nargs="?")
    ap.add_argument("--set", default="quick", choices=["quick", "full"])
    ap.add_argument("--ref", default="HEAD")
    ap.add_argument("--jobs", type=int, default=6)
    a = ap.parse_args()
    if a.mode == "render":
        if not a.outdir:
            sys.exit("renders: render OUTDIR")
        out = os.path.abspath(a.outdir)
        for j in jobs(ROOT, out, a.set):
            run_job(j, keep=True)
        print("renders: %s" % out)
        return
    ref = ref_tree(a.ref)
    build(ROOT)
    js = [("ref", j) for j in jobs(ref, os.path.join(WORK, "same", "ref"), a.set)] + \
         [("now", j) for j in jobs(ROOT, os.path.join(WORK, "same", "now"), a.set)]
    got = {"ref": {}, "now": {}}
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for side, h in zip([s for s, _ in js], ex.map(lambda sj: run_job(sj[1], False), js)):
            got[side].update(h)
    names = sorted(set(got["ref"]) | set(got["now"]))
    diff = [n for n in names if got["ref"].get(n) != got["now"].get(n)]
    print("renders: %d WAVs, %s vs this tree: %s" % (len(names), a.ref,
                                                      "all the same" if not diff else "%d differ" % len(diff)))
    for n in diff:
        print("  differs: %s%s" % (n, "" if n in got["ref"] and n in got["now"] else " (only one side has it)"))
    sys.exit(1 if diff else 0)


if __name__ == "__main__":
    main()
