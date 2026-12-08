# Idea (pinned, 2026-12-09): a wavetable engine, after Massive X's way of reading waves
Not started. Nothing is built in the firmware; the user paused it to think about the read modes.

## Why
The firmware has no true wavetable engine (a stack of stored single-cycle waves with a Position control that morphs through them). TERRAIN scans a surface, WSEQ steps through waves, VECTOR mixes a few, PHASE and VPS bend a wave's phase. In a listening test (the sketch below, same note, 6 s sweep) the user said the wavetable sweep "definitely sounds different" from PHASE and TERRAIN.

## What a full Massive X would be, and why it is not the plan
Public manual (docs.native-instruments.com, Massive X): two wavetable oscillators with ten read modes (Standard, Bend, Mirror, Hardsync, Wrap, Formant, ART, Gorilla, Random, Jitter), two phase-modulation oscillators, two noise sources, nine filters, twelve inserts, ten stereo effects, three envelopes and two LFOs, three Performers, trackers, 19 macros, a semi-modular routing. Not feasible on the FM-1 as a whole (CPU: a voice would likely allow 2 to 4 voices, an estimate, unbenched; SRAM spare is 4 B so state goes in the shared pool; eight EDIT values and four knobs). The wavetables, presets and code are NI's: not to be copied; our own tables from additive and spectral methods; closed-source from public docs or user-supplied recordings only (the user owns Massive X and can record notes).

## A practical subset (for the user's decision)
1. Core: a wavetable oscillator with Position morph and our own table set; optionally a phase-modulation oscillator.
2. Read modes: none, or a few (bend, mirror, hard sync, wrap, formant) as heard in the sketch.
3. Filter and inserts: the part's filter or one per-voice SVF; the part's effects and matrix for the rest.
Left out: the routing grid, the nine filters, the Performers, 16+ voices, the effect rack.

## The sketch
tools/sketches/wavetable_sketch.py (numpy, illustration only, not firmware): a 64-frame table built additively from eight key spectra (sine, triangle, saw, a vowel-like pair of humps, hollow odd harmonics, a comb, a bright hump, a thin pulse), a Position sweep and five read modes (standard, bend, mirror, sync, wrap), 4x oversampled. Measured spectral centroid over a 6 s sweep on A2: wavetable about 110 to 2,400 Hz; PHASE (a resonant wave, DCW swept) 150 to 520 Hz; TERRAIN (X swept) wandering 110 to 165 Hz.

## To decide before any build
No read modes, a few, or none: the user is thinking about them. Then a stage plan as for SUPER (docs/ENGINE-PROPOSAL-SUPERSAW.md): propose, then wait.
