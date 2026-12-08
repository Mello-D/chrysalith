# yh/: code from Yehnah

Files copied from [Yehnah](https://github.com/Mello-D/yehnah) (GPL-3.0-only; the FM6 core Apache-2.0): the engines of
the sounds CHRYSALITH keeps, the tables they need, and the chord sets. Only `synth/synth.c` includes them.

Rules:

- Copy, don't rewrite: each file as it is at the commit in `UPSTREAM.md`, with its SPDX line and copyright kept.
- Adapt in `yh_compat.h` (the few Yehnah types and macros the engines expect: `voice_t`, `vmod_t`, `engine_t`, a slim
  `track_t`, the `P_*` ids they read, `YEHNAH_RES` as nothing), not in the copied files. Where a file must change,
  keep the change small and list it in `UPSTREAM.md`, so `tools/sync_yh.sh` can bring later Yehnah fixes across.
- Generated tables (`tables/`) come from Yehnah's own generators (`tools/gen_tables.py`, `gen_fm6_patches.py`,
  `gen_j6_chords.py` ...), run by `tools/sync_yh.sh`.
- Each ported engine is checked against Yehnah: the same preset rendered by Yehnah's host tests and by CHRYSALITH's host
  simulator should match.

Planned first: `dsp.c`, `fm6_core.c`, `eng_fm6.c` and the FM6 patches; `harp.c` (the 34 chord shapes, the HARP sets)
and `harp_j6.h` (the J-6 sets). Other engines as the chosen sounds need them.
