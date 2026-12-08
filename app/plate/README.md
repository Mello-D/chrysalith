# plate/: CHRYSALITH's reverb

Mutable Instruments' reverb, as Rings has it (`rings/dsp/fx/reverb.h` and `fx_engine.h`, github.com/pichenettes/eurorack
at `master`, Emilie Gillet, MIT), ported from C++ to C. The Griesinger topology of Dattorro's paper: four allpass
diffusers on the input, then a loop of two allpasses and a delay on each side, the long delays modulated by two slow
LFOs. Rings' 48 kHz lengths run at 44.1 kHz (a slightly longer room); a 32 Ki x 16-bit buffer (64 KB of the pool).

Chosen by ear over FRASIL's CLOUD in a listening shootout (2026-11-21, `tools/shootout`): the same phrases dry and
through each, at matched balance and loudness.

Changes from the original, besides the language: the output is wet only (Rings mixes in place by `amount`), the LFOs
are `fm_cosf` (fm1-base's `fastmath.h`) every 32 samples instead of stmlib's approximate cosine oscillator, and the
buffer sits in the FM-1's pool.

`synth/synth.c` feeds it each part's reverb send (its preset's REVERB) and mixes the tail back at `SYN_WET`;
`synth_reverb_mix` sets that level.
