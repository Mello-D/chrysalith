# Preset level survey (2026-12-07)

Every non-DRUM preset struck once on part 1: C4, velocity 100, held 1.2 s, 1.1 s of release (tools/renders/level_survey2.py, in chunks of 8 so the wav's timing cannot drift). **Level = the loudest 400 ms RMS of the slot** (a pluck counts by its attack, a pad by its body). dB are against the median level. Peak is over the whole slot (full scale 32767; a part's output stops at 7896).

Each preset more than 3 dB from the median was pulled to it by a level change (app/yh/level_adjust.h, 1/2 dB, added to the preset's trim at load; tools/renders/level_trim.py, run to a fixed point). The part trim's top was raised from 16384 (+12 dB) to 1048576 (+48 dB) so the quiet ones can reach it. The table is the render AFTER; 'before' is the first render.

- before: 538 of 1070 more than 3 dB off (252 louder, 286 quieter), 230 more than 6 dB.
- after: **19** more than 3 dB off (0 louder, 19 quieter), 7 more than 6 dB. All are quiet, short, peaky sounds (plucks, taps, hits): raising them to the median would pass the part's 7896 ceiling (clipping), so each is held at a peak of 7600.
- Clipping: none; highest peak 7587 of the 7896 ceiling.

## Per engine

| engine | n | median before (dB) | median after | SD before | SD after | >3 dB before | >3 dB after |
|---|---|---|---|---|---|---|---|
| ACID | 11 | +5.5 | +0.1 | 2.9 | 1.3 | 7 | 0 |
| ANALOG | 47 | +1.4 | +0.1 | 5.1 | 1.3 | 26 | 0 |
| ANIMAL | 25 | -0.1 | -0.2 | 4.5 | 1.5 | 8 | 1 |
| DIGITAL | 34 | +0.7 | -0.0 | 2.3 | 1.4 | 8 | 0 |
| DRIFT | 15 | -1.4 | -0.3 | 7.1 | 1.7 | 6 | 1 |
| FM6 | 37 | -1.5 | -0.2 | 4.0 | 1.1 | 18 | 0 |
| FMINI | 210 | +2.9 | +0.2 | 4.6 | 1.2 | 120 | 0 |
| FORMANT | 15 | +4.0 | +0.2 | 3.8 | 1.1 | 9 | 0 |
| GUITAR | 40 | -2.1 | -0.2 | 2.6 | 1.4 | 10 | 0 |
| HY | 85 | +0.8 | +0.1 | 5.7 | 2.0 | 30 | 3 |
| JUNO | 123 | -0.9 | +0.0 | 6.5 | 2.3 | 66 | 9 |
| KALIMBA | 17 | +1.8 | +1.0 | 3.6 | 1.0 | 6 | 0 |
| LOFI | 12 | +2.1 | +0.1 | 4.7 | 1.3 | 6 | 0 |
| MODAL | 22 | -0.9 | -0.2 | 3.3 | 1.1 | 9 | 0 |
| NOISE | 15 | +0.4 | +0.3 | 4.5 | 1.7 | 6 | 1 |
| OMNI | 18 | -3.6 | -0.2 | 3.2 | 1.0 | 13 | 0 |
| PHASE | 27 | +0.5 | -0.1 | 4.1 | 1.0 | 15 | 0 |
| PLAITS | 19 | -1.3 | -0.3 | 5.6 | 1.1 | 10 | 0 |
| PROPHET | 210 | -2.6 | -0.2 | 4.6 | 1.4 | 113 | 4 |
| STRINGS | 15 | -2.4 | -0.1 | 2.7 | 1.0 | 5 | 0 |
| TERRAIN | 11 | +0.4 | +0.0 | 4.7 | 0.8 | 7 | 0 |
| VECTOR | 19 | +3.3 | +0.1 | 3.3 | 1.1 | 11 | 0 |
| VPS | 11 | +0.4 | +0.1 | 4.1 | 1.3 | 5 | 0 |
| WHEEL | 15 | -2.5 | -0.1 | 3.9 | 1.4 | 8 | 0 |
| WSEQ | 17 | +7.3 | +0.2 | 3.3 | 0.2 | 16 | 0 |

## Still more than 3 dB off (quiet; held by the peak ceiling)

| dB now | dB before | engine | preset | type | peak |
|---|---|---|---|---|---|
| -9.8 | -30.3 | JUNO | MELODIC TAP | MALLET | 4796 |
| -8.9 | -22.8 | HY | PERC HIT | FX | 7436 |
| -8.7 | -14.2 | JUNO | SPACE CHIME | BELL | 7478 |
| -8.2 | -22.9 | JUNO | PIZZICATO | STRINGS | 7523 |
| -7.1 | -19.8 | HY | RESO ZAP | FX | 7497 |
| -6.9 | -19.2 | JUNO | NIGHTCALL ARP | ARP | 7461 |
| -6.6 | -16.0 | JUNO | XYLOPHONE | MALLET | 7438 |
| -6.0 | -14.4 | PROPHET | MARIMBA | MALLET | 7379 |
| -5.6 | -15.4 | JUNO | STEEL DRUMS | MALLET | 7374 |
| -5.6 | -15.1 | JUNO | CELESTE | BELL | 7508 |
| -5.3 | -18.2 | DRIFT | SLOW BLOOM | PAD | 3594 |
| -4.9 | -14.5 | PROPHET | ARP PLUCK | ARP | 7541 |
| -4.4 | -14.0 | PROPHET | ARP SAW | ARP | 7423 |
| -4.3 | -15.3 | ANIMAL | KATYDID | FX | 7544 |
| -4.0 | -7.8 | JUNO | HARPSICHORD | KEYS | 7473 |
| -3.7 | -10.6 | PROPHET | POLY SNARE | DRUM | 7380 |
| -3.6 | -14.7 | HY | PLUCK BASS | BASS | 7508 |
| -3.1 | -3.7 | NOISE | VINYL | FX | 7494 |
| -3.0 | -12.1 | JUNO | SYN BASS I | BASS | 7442 |

## Every preset, sorted by how far it was from the median before

| before | after | engine | idx | preset | type | peak |
|---|---|---|---|---|---|---|
| -30.3 | -9.8 | JUNO | 103 | MELODIC TAP | MALLET | 4796 |
| -22.9 | -8.2 | JUNO | 39 | PIZZICATO | STRINGS | 7523 |
| -22.8 | -8.9 | HY | 84 | PERC HIT | FX | 7436 |
| -22.7 | -2.7 | HY | 18 | DRONE | PAD | 3880 |
| -20.0 | +0.3 | PROPHET | 132 | AW LASER HARP | FX | 3604 |
| -19.8 | -7.1 | HY | 82 | RESO ZAP | FX | 7497 |
| -19.3 | +0.7 | DRIFT | 8 | SHIMMER SWELL | PAD | 1934 |
| -19.2 | -6.9 | JUNO | 119 | NIGHTCALL ARP | ARP | 7461 |
| -18.7 | -1.6 | JUNO | 80 | LUTE | GUITAR | 7478 |
| -18.5 | +1.5 | JUNO | 45 | KOTO | GUITAR | 7392 |
| -18.5 | -0.9 | PROPHET | 60 | POLY KICK | DRUM | 6883 |
| -18.4 | +1.5 | HY | 78 | WIND RISE | FX | 4201 |
| -18.2 | -5.3 | DRIFT | 12 | SLOW BLOOM | PAD | 3594 |
| -17.9 | -2.6 | PROPHET | 62 | NOISE TOM | DRUM | 7466 |
| -16.0 | -6.6 | JUNO | 35 | XYLOPHONE | MALLET | 7438 |
| -15.6 | -2.1 | PROPHET | 51 | P5 HARP | PLUCK | 7560 |
| -15.4 | -5.6 | JUNO | 34 | STEEL DRUMS | MALLET | 7374 |
| -15.3 | -4.3 | ANIMAL | 6 | KATYDID | FX | 7544 |
| -15.1 | -5.6 | JUNO | 30 | CELESTE | BELL | 7508 |
| -14.7 | -3.6 | HY | 55 | PLUCK BASS | BASS | 7508 |
| -14.5 | -4.9 | PROPHET | 26 | ARP PLUCK | ARP | 7541 |
| -14.4 | -6.0 | PROPHET | 53 | MARIMBA | MALLET | 7379 |
| -14.2 | -8.7 | JUNO | 73 | SPACE CHIME | BELL | 7478 |
| -14.1 | +0.2 | JUNO | 71 | RECORDER | WIND | 4088 |
| -14.0 | -4.4 | PROPHET | 63 | ARP SAW | ARP | 7423 |
| -13.8 | -0.3 | PLAITS | 11 | GRIT DUST | FX | 4812 |
| -13.8 | +0.0 | JUNO | 87 | GLASSY WAH | KEYS | 7569 |
| +13.5 | +0.0 | FMINI | 53 | FRENCH HORN | LEAD | 1814 |
| +13.5 | +1.8 | FMINI | 48 | CELLOS | PAD | 2096 |
| -13.4 | +0.5 | FMINI | 184 | STARFIELD | PAD | 3045 |
| +13.2 | +1.6 | FMINI | 76 | TUBULAR | KEYS | 2456 |
| +13.0 | +2.9 | FMINI | 58 | FLUGEL | LEAD | 2572 |
| -13.0 | -0.1 | DRIFT | 7 | DEEP DRONE | PAD | 1799 |
| -12.3 | -2.3 | PROPHET | 19 | P5 PLUCK | PLUCK | 7451 |
| -12.3 | -0.5 | ANALOG | 42 | POLY ZAP | LEAD | 4936 |
| -12.3 | -2.1 | PROPHET | 64 | ARP SYNC | ARP | 7536 |
| +12.1 | +1.7 | FMINI | 30 | MINI BASS | BASS | 1618 |
| -12.1 | -3.0 | JUNO | 48 | SYN BASS I | BASS | 7442 |
| +12.0 | +1.1 | FMINI | 74 | VIBES | KEYS | 2271 |
| -11.9 | -0.1 | OMNI | 14 | WARM CHORD | ORGAN | 1960 |
| +11.8 | +0.9 | FMINI | 32 | SUB BASS | BASS | 1558 |
| +11.6 | +1.7 | FMINI | 71 | PIPE ORGAN | KEYS | 2783 |
| -11.3 | -1.4 | JUNO | 63 | DARK SYNTH | PAD | 7408 |
| -11.3 | -1.8 | PROPHET | 1 | P5 BRASS STAB | BRASS | 7545 |
| -11.2 | -0.7 | PROPHET | 52 | KOTO | PLUCK | 7587 |
| -11.2 | -0.3 | JUNO | 121 | PROTO OPT 2 | BASS | 3816 |
| -11.2 | +1.1 | PROPHET | 130 | MOSKITO | FX | 4989 |
| +11.0 | +0.6 | FMINI | 36 | REESE | BASS | 1585 |
| -11.0 | -0.2 | OMNI | 10 | AUTO STRUM | HARP | 4881 |
| -10.8 | -1.1 | LOFI | 9 | ZAP | FX | 6311 |
| +10.8 | +2.3 | FMINI | 39 | WONDER BASS | BASS | 1818 |
| +10.7 | +0.6 | FMINI | 57 | TROMBONE | LEAD | 1490 |
| -10.6 | -3.7 | PROPHET | 61 | POLY SNARE | DRUM | 7380 |
| -10.5 | +1.2 | JUNO | 68 | CHORUS VIBE | MALLET | 6791 |
| -10.5 | -0.4 | PLAITS | 15 | PRTCL MALLET | MALLET | 4739 |
| -10.4 | -1.2 | JUNO | 33 | CLOCK CHIME | BELL | 7566 |
| +10.3 | +0.2 | WSEQ | 1 | RHYTHM SEQ | ARP | 1697 |
| -10.3 | -0.5 | FMINI | 166 | TICK PLK | PLUCK | 5495 |
| -10.3 | -2.3 | PROPHET | 20 | P5 CLAV | KEYS | 7413 |
| -10.2 | +1.4 | JUNO | 31 | E PIANO I | PIANO | 3995 |
| -10.2 | -0.8 | FMINI | 139 | PLUCK BASS | BASS | 5820 |
| +10.1 | +0.4 | FMINI | 93 | SIREN | FX | 1723 |
| -10.1 | -0.3 | HY | 77 | NOISE WASH | FX | 3093 |
| +10.0 | +0.8 | NOISE | 4 | OCEAN | FX | 2389 |
| -9.9 | -0.3 | GUITAR | 17 | SHAMISEN | GUITAR | 6177 |
| -9.9 | -0.7 | PHASE | 13 | CZ PLUCK | PLUCK | 6154 |
| -9.8 | -0.4 | PLAITS | 12 | FOLD PLUCK | PLUCK | 6247 |
| -9.8 | -2.4 | WHEEL | 7 | REGGAE ORG | ORGAN | 7362 |
| +9.8 | +0.2 | ANALOG | 6 | REESE | BASS | 1742 |
| -9.7 | -1.6 | PROPHET | 184 | CLOCK TICK | DRUM | 7362 |
| -9.6 | -0.5 | FM6 | 17 | FM KALIMBA | PLUCK | 4284 |
| -9.5 | -0.2 | ANALOG | 38 | PROTO OPT 1 | BASS | 3385 |
| -9.5 | -0.2 | PROPHET | 82 | FOREVER 80S | PAD | 2221 |
| -9.5 | -0.1 | ANALOG | 13 | WARM PAD | PAD | 1979 |
| -9.4 | -0.3 | KALIMBA | 15 | DJEMBE | DRUM | 5242 |
| -9.3 | +0.0 | ANALOG | 23 | JUNO PAD | PAD | 2037 |
| +9.3 | +0.3 | WSEQ | 12 | NOISY SEQ | FX | 1754 |
| +9.3 | +1.0 | FMINI | 65 | STEELDRUM | PLUCK | 3915 |
| -9.2 | -0.4 | STRINGS | 13 | DREAM STR | STRINGS | 2370 |
| +9.2 | +1.4 | FMINI | 97 | HELICOPTER | FX | 3802 |
| +9.1 | +0.7 | FMINI | 6 | CS-80 BRASS | LEAD | 2809 |
| +9.1 | +0.7 | FMINI | 50 | MOOG BRASS | LEAD | 2944 |
| -9.1 | +2.1 | JUNO | 44 | GUITAR | GUITAR | 6983 |
| -9.1 | -0.2 | PROPHET | 176 | DRONE 5THS | PAD | 2291 |
| +9.1 | +0.5 | ANALOG | 24 | OBX BRASS | BRASS | 2206 |
| -9.1 | +1.9 | JUNO | 20 | FLUTES | WIND | 5844 |
| +9.0 | +0.5 | FM6 | 3 | BRASS SECT | BRASS | 2550 |
| -9.0 | -0.4 | HY | 83 | STAB CHORD | KEYS | 5991 |
| +9.0 | +0.6 | FMINI | 92 | WIND | FX | 3433 |
| +8.9 | +0.3 | FMINI | 79 | FARFISA | KEYS | 1908 |
| +8.9 | +0.4 | ANALOG | 31 | NEON SAW | LEAD | 2491 |
| -8.9 | -0.1 | DRIFT | 1 | GLASS DRONE | PAD | 1723 |
| +8.8 | +0.8 | FMINI | 103 | I FEEL ARP | BASS | 2308 |
| +8.8 | +0.4 | VECTOR | 18 | INIT | INIT | 1867 |
| +8.7 | +0.5 | FORMANT | 14 | INIT | INIT | 1772 |
| +8.6 | +0.5 | FMINI | 89 | SINGING BOWL | PAD | 2301 |
| -8.6 | -0.3 | ANIMAL | 23 | PURR | FX | 3495 |
| -8.6 | -0.4 | PLAITS | 5 | HARM BELL | BELL | 4493 |
| -8.6 | -0.2 | PROPHET | 25 | WIND | FX | 1973 |
| +8.5 | +2.7 | FMINI | 31 | CHAMELEON | BASS | 2323 |
| +8.4 | +0.1 | VPS | 10 | INIT | INIT | 1304 |
| -8.4 | -0.2 | ANIMAL | 21 | DOG BARK | FX | 4118 |
| -8.4 | +0.0 | PROPHET | 3 | P5 STRING PAD | PAD | 2192 |
| -8.4 | +0.0 | PROPHET | 163 | WOBBLY CHURCH | PAD | 1745 |
| +8.3 | +0.2 | WSEQ | 2 | SWEEP PAD | PAD | 2116 |
| +8.3 | +0.2 | WSEQ | 7 | TRANCE GATE | ARP | 1950 |
| +8.3 | +0.2 | WSEQ | 15 | PING PONG | ARP | 1945 |
| +8.3 | +0.3 | FMINI | 40 | SOLINA | PAD | 2392 |
| +8.3 | +0.2 | WSEQ | 11 | VOX STEPS | ARP | 2367 |
| +8.2 | +0.4 | FMINI | 80 | DARK DRONE | PAD | 1681 |
| -8.2 | -0.9 | PROPHET | 183 | ARP PULSE | ARP | 6742 |
| +8.2 | +3.0 | FMINI | 34 | OCTAVE PUMP | BASS | 2560 |
| +8.2 | +0.4 | FMINI | 52 | TRUMPET | LEAD | 1554 |
| +8.2 | +0.3 | PHASE | 16 | INIT | INIT | 1315 |
| -8.2 | -0.4 | HY | 2 | STRINGS | STRINGS | 4645 |
| +8.1 | +0.4 | FMINI | 20 | MOOG FLUTE | LEAD | 1683 |
| -8.1 | -0.2 | PROPHET | 127 | CAVE | FX | 1570 |
| +8.0 | +0.3 | FORMANT | 4 | OOH PAD | VOICE | 2096 |
| -8.0 | -0.3 | OMNI | 4 | SHORT HARP | HARP | 4575 |
| -8.0 | -0.2 | PLAITS | 2 | SERGE BELL | BELL | 3463 |
| +8.0 | +0.3 | FMINI | 24 | OBOE | LEAD | 2434 |
| +7.9 | +0.1 | LOFI | 11 | INIT | INIT | 1166 |
| +7.9 | +0.2 | FORMANT | 9 | VOCODER | VOICE | 1871 |
| +7.9 | +1.3 | FMINI | 73 | HARPSICHORD | KEYS | 4214 |
| +7.9 | +0.9 | FMINI | 9 | UFO | FX | 3347 |
| -7.9 | -0.0 | PROPHET | 147 | CRYSTAL | BELL | 2454 |
| -7.8 | -0.2 | FMINI | 163 | CLAV FUNK | PLUCK | 4310 |
| +7.8 | +0.0 | FMINI | 159 | BRASS DRONE | LEAD | 1845 |
| -7.8 | -4.0 | JUNO | 70 | HARPSICHORD | KEYS | 7473 |
| -7.7 | -0.4 | PROPHET | 128 | PULSAR | FX | 2932 |
| +7.7 | +0.3 | ACID | 2 | SQR ACID | BASS | 1399 |
| +7.7 | +0.5 | FORMANT | 0 | CHOIR AAH | VOICE | 2257 |
| +7.7 | +0.4 | FMINI | 55 | BRASS SWELL | LEAD | 1736 |
| +7.7 | +0.3 | WSEQ | 9 | 8BIT SEQ | ARP | 1520 |
| -7.6 | -0.3 | FM6 | 20 | SAW BASS | BASS | 3222 |
| +7.6 | +0.5 | FMINI | 69 | HARP | PLUCK | 2649 |
| -7.6 | -1.7 | NOISE | 8 | NZ SNARE | DRUM | 7470 |
| -7.6 | -0.4 | FM6 | 19 | STEEL DRUM | MALLET | 3572 |
| +7.6 | +0.3 | FMINI | 4 | SINE SOLO | LEAD | 1670 |
| -7.6 | -0.2 | MODAL | 17 | FELT PIANO | PIANO | 2426 |
| -7.6 | -0.2 | PROPHET | 103 | ELEGIAC BRASS | BRASS | 1754 |
| +7.5 | +0.3 | PROPHET | 200 | PS FOURTHS RESO | LEAD | 2059 |
| -7.5 | -0.3 | KALIMBA | 6 | BAMBOO | MALLET | 4552 |
| -7.5 | -0.1 | PROPHET | 151 | GONG | BELL | 2459 |
| -7.5 | -0.1 | PROPHET | 168 | GONG 2 | BELL | 2230 |
| -7.5 | -0.4 | FMINI | 164 | STEEL PLUCK | PLUCK | 4552 |
| +7.5 | +0.1 | WSEQ | 16 | INIT | INIT | 1489 |
| +7.4 | +0.1 | FMINI | 64 | NYLON | PLUCK | 3549 |
| +7.4 | +0.2 | FMINI | 173 | DRAWBAR | KEYS | 2236 |
| -7.4 | +0.0 | PROPHET | 150 | DEW | BELL | 2054 |
| +7.3 | -0.0 | WSEQ | 3 | FIFTH STAB | LEAD | 1789 |
| +7.2 | +0.4 | WSEQ | 4 | MINOR SEQ | ARP | 1895 |
| +7.2 | +0.5 | JUNO | 86 | CONTACT WAH | KEYS | 3015 |
| +7.2 | +0.3 | FMINI | 46 | ECLIPSE | PAD | 1460 |
| +7.2 | +0.3 | FMINI | 27 | WHISTLE | LEAD | 1739 |
| +7.2 | +0.4 | ANALOG | 46 | INIT | INIT | 1931 |
| +7.1 | +0.2 | PLAITS | 10 | RAIN GLASS | FX | 1640 |
| +7.1 | +0.4 | FMINI | 72 | SYNTH PIANO | KEYS | 3465 |
| -7.1 | -0.5 | TERRAIN | 9 | TERRA PLUCK | PLUCK | 7226 |
| +7.1 | +0.2 | WSEQ | 14 | DORIAN RUN | ARP | 1923 |
| +7.1 | +0.2 | HY | 8 | REESE | BASS | 1271 |
| +7.0 | +0.1 | ACID | 5 | ACID LEAD | LEAD | 1239 |
| +7.0 | +0.1 | VECTOR | 2 | VS BRASS | BRASS | 1906 |
| -7.0 | -0.1 | PROPHET | 180 | HARP PLUCK | PLUCK | 4403 |
| +7.0 | +0.2 | ANALOG | 11 | SYN BRASS | BRASS | 2064 |
| +7.0 | +0.2 | HY | 10 | BRASS | BRASS | 2017 |
| -7.0 | -0.1 | PROPHET | 155 | FLUTE BELLS | BELL | 2467 |
| +6.9 | +0.2 | FMINI | 56 | HORN RIFF | LEAD | 1856 |
| +6.9 | +0.2 | FMINI | 66 | 8-BIT ARP | PLUCK | 2671 |
| +6.9 | +0.2 | FMINI | 43 | CHOIR | PAD | 2054 |
| +6.9 | -0.0 | ACID | 3 | DEEP 303 | BASS | 1120 |
| +6.9 | -0.0 | ACID | 7 | ACID HOUSE | BASS | 1095 |
| +6.9 | +0.4 | FMINI | 94 | TELEPHONE | FX | 2908 |
| +6.9 | +0.0 | FMINI | 121 | FLUTE SOFT | LEAD | 1593 |
| -6.8 | -0.8 | JUNO | 89 | CHORUS BELL | BELL | 7030 |
| -6.8 | +0.0 | PROPHET | 152 | CHIME | BELL | 2710 |
| -6.8 | +0.0 | FMINI | 193 | STATIC | FX | 3398 |
| +6.8 | -0.1 | WSEQ | 5 | MAJOR SEQ | ARP | 1376 |
| +6.8 | -0.1 | PROPHET | 89 | DCO | LEAD | 1683 |
| +6.7 | +0.5 | FMINI | 120 | MELLOW MAN | LEAD | 2098 |
| -6.7 | +2.1 | JUNO | 102 | PICCOLO | WIND | 2027 |
| +6.7 | +0.4 | FMINI | 25 | SOLO VIOLIN | LEAD | 2493 |
| -6.7 | -0.4 | JUNO | 55 | PIANO II | PIANO | 3189 |
| +6.7 | +0.4 | ANALOG | 39 | NIGHTCALL BASS | BASS | 1974 |
| -6.7 | -0.5 | JUNO | 60 | PLUCK SWEEP | PLUCK | 6491 |
| -6.7 | -0.4 | MODAL | 9 | XYLOPHONE | MALLET | 3258 |
| +6.7 | +0.3 | FMINI | 202 | TAURUS PEDAL | BASS | 1524 |
| -6.6 | +1.8 | PROPHET | 18 | METAL HIT | FX | 7499 |
| +6.6 | +0.3 | TERRAIN | 5 | FOLD DRONE | FX | 1793 |
| +6.6 | +0.2 | PLAITS | 9 | DROPLETS | FX | 1616 |
| -6.6 | -0.8 | JUNO | 32 | E PIANO II | PIANO | 6086 |
| -6.6 | -0.2 | OMNI | 11 | DREAM HARP | HARP | 3476 |
| -6.6 | -0.3 | VPS | 9 | VPS CHOIR | VOICE | 2556 |
| -6.6 | -0.7 | PROPHET | 14 | POLY ZAP | FX | 4673 |
| -6.6 | -1.0 | PROPHET | 15 | LASER | FX | 5788 |
| -6.6 | -0.5 | ANALOG | 27 | UNI STAB | KEYS | 6588 |
| -6.6 | -0.6 | ANIMAL | 4 | CRICKET | FX | 4831 |
| -6.5 | +0.2 | PROPHET | 66 | FLUTE | WIND | 1959 |
| +6.5 | +0.3 | FMINI | 61 | MARIMBA | PLUCK | 3022 |
| +6.4 | +0.0 | TERRAIN | 3 | BUMPY BASS | BASS | 1502 |
| +6.4 | +0.3 | FMINI | 174 | E.PIANO | KEYS | 3742 |
| -6.4 | -0.0 | PROPHET | 135 | BUBBLE BOBBLE | FX | 1731 |
| +6.4 | -0.0 | FORMANT | 5 | CHANT | VOICE | 1526 |
| +6.3 | -0.1 | FMINI | 0 | MINI LEAD | LEAD | 1855 |
| +6.3 | +0.3 | JUNO | 61 | SWEEP II | FX | 3991 |
| +6.3 | +0.6 | FMINI | 37 | RUBBER | BASS | 2398 |
| -6.3 | +0.1 | FM6 | 10 | SOLID BASS | BASS | 3083 |
| +6.3 | -0.1 | JUNO | 115 | NEON DRIVE | LEAD | 2238 |
| -6.3 | -0.1 | JUNO | 41 | BASS CLAR | WIND | 4354 |
| -6.3 | +0.1 | PROPHET | 24 | NOISE SWEEP | FX | 1977 |
| +6.2 | +0.5 | JUNO | 52 | FUNKY II | KEYS | 2376 |
| -6.2 | -0.4 | PROPHET | 154 | HIGH BELLS | BELL | 2292 |
| +6.2 | +0.5 | NOISE | 9 | BITCRUSH | FX | 3006 |
| -6.2 | -0.4 | TERRAIN | 8 | ORBIT KEYS | KEYS | 4571 |
| -6.2 | -0.4 | PLAITS | 8 | Z RESO | PLUCK | 4195 |
| -6.2 | -0.3 | NOISE | 6 | HISS | FX | 2368 |
| +6.2 | +0.4 | FMINI | 26 | DREAMER | LEAD | 2822 |
| -6.2 | -0.6 | PROPHET | 22 | TRI KEYS | KEYS | 4746 |
| -6.2 | -0.3 | PROPHET | 134 | COMET STOPOVER | FX | 1613 |
| -6.1 | -0.3 | GUITAR | 35 | MUTED SHAMISEN | GUITAR | 3490 |
| -6.1 | -0.6 | PROPHET | 189 | DIGI RAIN | ARP | 5776 |
| +6.1 | +0.2 | WSEQ | 0 | WAVE STEPS | ARP | 1753 |
| +6.1 | +0.2 | ANIMAL | 19 | FLY | FX | 1828 |
| -6.1 | -0.2 | GUITAR | 38 | SITAR | GUITAR | 4189 |
| -6.0 | -0.2 | FM6 | 16 | FM HARP | HARP | 3136 |
| -6.0 | -0.3 | PROPHET | 171 | SYNTH TOM | DRUM | 3706 |
| +6.0 | +0.1 | TERRAIN | 1 | RIPPLE PAD | PAD | 1617 |
| +6.0 | +0.2 | WSEQ | 8 | BELL STEPS | BELL | 2037 |
| -6.0 | -0.2 | MODAL | 14 | UPRIGHT | PIANO | 2293 |
| +6.0 | +0.1 | VECTOR | 9 | STRING VS | STRINGS | 2035 |
| -5.9 | -0.0 | JUNO | 96 | CLARINET | WIND | 1297 |
| +5.9 | +0.0 | FMINI | 130 | SUB SINE | BASS | 1950 |
| -5.9 | -0.0 | HY | 1 | POLY PAD | PAD | 2350 |
| +5.9 | -0.1 | PHASE | 18 | CZ FLUTE | WIND | 1350 |
| +5.9 | +0.2 | FMINI | 78 | ACCORDION | KEYS | 3641 |
| +5.9 | -0.0 | WSEQ | 10 | MORPH PAD | PAD | 1476 |
| -5.9 | +0.0 | GUITAR | 33 | MUTED NYLON | GUITAR | 2441 |
| +5.8 | +0.1 | FMINI | 145 | CHOIR SOFT | PAD | 2061 |
| -5.8 | +0.0 | FMINI | 170 | CLAV SOFT | KEYS | 2974 |
| -5.8 | +0.0 | PROPHET | 39 | SYNC BASS | BASS | 3034 |
| +5.8 | -0.2 | PHASE | 20 | CZ SAX | WIND | 1167 |
| -5.8 | +0.1 | PHASE | 23 | CZ SLAP BASS | BASS | 1460 |
| +5.8 | -0.1 | PROPHET | 12 | PWM LEAD | LEAD | 1854 |
| -5.8 | +0.0 | STRINGS | 3 | ENSEMBLE | STRINGS | 2716 |
| +5.8 | -0.2 | ACID | 0 | ACID LINE | BASS | 1180 |
| +5.7 | +0.3 | PROPHET | 96 | MELODY | LEAD | 1508 |
| +5.7 | +0.3 | PHASE | 4 | CZ BRASS | BRASS | 1657 |
| -5.7 | -0.5 | PROPHET | 170 | WATER DROP | DRUM | 4640 |
| +5.7 | +0.3 | HY | 24 | MOOG BASS | BASS | 2890 |
| -5.7 | -0.4 | MODAL | 20 | BAMBOO PIPES | MALLET | 2619 |
| -5.7 | -0.3 | PROPHET | 110 | FUNKEY | BASS | 3022 |
| +5.7 | +0.3 | TERRAIN | 10 | INIT | INIT | 1878 |
| -5.7 | -0.3 | PROPHET | 177 | SLOW SWEEP | PAD | 2118 |
| +5.6 | +0.2 | ANALOG | 2 | SUB BASS | BASS | 1361 |
| -5.6 | -0.3 | PROPHET | 49 | SLAP BASS | BASS | 5321 |
| +5.6 | +0.1 | ANALOG | 5 | PLUGG BASS | BASS | 1683 |
| +5.6 | +0.3 | FM6 | 7 | NYLON PICK | PLUCK | 3631 |
| -5.5 | -0.2 | VECTOR | 13 | SPACE DRONE | FX | 2650 |
| +5.5 | +0.1 | ANALOG | 29 | DYN BASS | BASS | 2913 |
| +5.5 | +0.0 | PROPHET | 29 | BURNING LEAD | LEAD | 1332 |
| -5.5 | -0.1 | WHEEL | 3 | DIRTY B3 | ORGAN | 1532 |
| -5.5 | +2.6 | JUNO | 95 | EP TREMOLO | PAD | 6198 |
| -5.5 | -0.1 | PROPHET | 207 | PS HELICOPTER | FX | 929 |
| +5.5 | +1.1 | FMINI | 54 | BRASS STAB | LEAD | 2725 |
| +5.5 | +0.0 | ACID | 8 | SLIDE BASS | BASS | 1810 |
| -5.4 | -0.1 | PROPHET | 59 | SWEEP DOWN | FX | 2281 |
| +5.4 | +0.0 | PROPHET | 209 | INIT | INIT | 1965 |
| -5.4 | -0.7 | JUNO | 24 | PIANO I | PIANO | 6723 |
| -5.4 | -0.0 | PROPHET | 156 | STEEL BARS | BELL | 2287 |
| +5.4 | -0.0 | ANALOG | 25 | TAURUS | BASS | 2325 |
| -5.4 | +0.0 | WHEEL | 5 | ROCK ORGAN | ORGAN | 1363 |
| -5.4 | -0.2 | GUITAR | 22 | MUTED BASS | GUITAR | 5077 |
| +5.4 | +0.0 | FMINI | 87 | GHOST SEQ | PAD | 2569 |
| +5.3 | -0.1 | VECTOR | 8 | ORGAN DRIFT | ORGAN | 1367 |
| -5.3 | +0.1 | PROPHET | 153 | TINKERBELL | BELL | 2387 |
| -5.3 | -0.4 | JUNO | 46 | DARK PLUCK | PLUCK | 7585 |
| -5.3 | +0.1 | PROPHET | 9 | SYNC LEAD | LEAD | 2451 |
| -5.3 | +0.1 | PROPHET | 149 | GLOCKENSPIEL | BELL | 2471 |
| -5.3 | +0.1 | PROPHET | 167 | GLASS BELLS | BELL | 2102 |
| +5.2 | +0.3 | JUNO | 79 | BRASS 2 | BRASS | 2139 |
| +5.2 | +0.2 | ANALOG | 0 | 808 BOOM | BASS | 1537 |
| +5.2 | +0.3 | ANALOG | 30 | WAH LEAD | LEAD | 2277 |
| +5.2 | +0.3 | VPS | 5 | HOLLOW KEYS | KEYS | 2203 |
| +5.2 | +0.3 | FMINI | 45 | ANGELS | PAD | 2196 |
| -5.2 | -0.3 | MODAL | 15 | SOFT PIANO | PIANO | 2057 |
| +5.2 | +0.3 | FMINI | 21 | G-FUNK | LEAD | 2199 |
| +5.2 | +0.2 | FMINI | 33 | WOBBLE BASS | BASS | 1507 |
| -5.1 | -0.3 | FM6 | 15 | SYNC LEAD | LEAD | 2501 |
| +5.1 | +0.2 | VECTOR | 12 | RESO VECTOR | LEAD | 2505 |
| -5.1 | -0.2 | FM6 | 32 | DX HARPSICHORD | KEYS | 2598 |
| +5.1 | +0.1 | ANALOG | 33 | JUMP BRASS | BRASS | 1879 |
| +5.1 | +0.1 | VECTOR | 7 | WAVE LOOP | LEAD | 1857 |
| -5.1 | -0.2 | OMNI | 7 | OMNI CHORD | ORGAN | 2960 |
| +5.1 | +0.1 | FM6 | 2 | ROUND BASS | BASS | 2254 |
| -5.1 | -0.2 | PROPHET | 119 | TOTALLY TRUMPET | WIND | 1528 |
| +5.0 | +0.1 | PROPHET | 121 | SPACE OBOE CHOR | WIND | 1603 |
| -5.0 | -0.2 | PROPHET | 93 | PW PAD | LEAD | 2752 |
| +5.0 | +1.2 | FMINI | 35 | SEQ BASS | BASS | 3603 |
| -5.0 | +2.6 | JUNO | 90 | CLAV 2 | KEYS | 6423 |
| +5.0 | +0.1 | PHASE | 25 | CZ VOICE | VOICE | 2805 |
| +5.0 | +0.1 | FMINI | 142 | MIST STR | PAD | 2665 |
| -5.0 | -0.8 | ANALOG | 28 | SQR PLUCK | PLUCK | 6621 |
| -5.0 | -0.1 | OMNI | 13 | MUSIC BOX | BELL | 3790 |
| -5.0 | -0.3 | FMINI | 162 | MARIMBA 2 | PLUCK | 5058 |
| -5.0 | -0.2 | FMINI | 196 | BEEP BOOP | FX | 3865 |
| -5.0 | -0.1 | PROPHET | 44 | SLOW STRINGS | STRINGS | 1851 |
| +4.9 | -0.1 | DRIFT | 5 | BREATH PAD | PAD | 1758 |
| +4.9 | +0.0 | HY | 32 | BRASS 2 | BRASS | 2018 |
| -4.9 | -0.1 | FMINI | 192 | RAYGUN | FX | 2761 |
| -4.9 | -0.0 | PROPHET | 68 | CHORUS EP | KEYS | 1839 |
| +4.9 | -0.1 | HY | 19 | 808 SUB | BASS | 1775 |
| +4.9 | -0.0 | FMINI | 28 | MELLOW PULSE | LEAD | 1924 |
| -4.9 | -0.3 | ANIMAL | 16 | BAT | FX | 4432 |
| -4.9 | -0.1 | PLAITS | 7 | FORMANT SWP | LEAD | 3819 |
| -4.9 | -0.4 | FMINI | 107 | STACCATO | PLUCK | 6036 |
| +4.9 | -0.0 | PHASE | 19 | CZ VIOLIN | STRINGS | 1843 |
| -4.9 | +0.0 | MODAL | 13 | GRAND PIANO | PIANO | 2133 |
| +4.8 | -0.1 | JUNO | 9 | SUB BASS 106 | BASS | 1988 |
| -4.8 | +0.1 | WHEEL | 9 | FULL ORGAN | ORGAN | 1642 |
| +4.8 | -0.1 | ANALOG | 21 | MINI BASS | BASS | 2622 |
| +4.8 | -0.1 | FMINI | 95 | POWER UP | FX | 2249 |
| -4.8 | +0.1 | FM6 | 14 | GLASS PAD | PAD | 1953 |
| -4.8 | -0.1 | PROPHET | 16 | POLY BELL | BELL | 4734 |
| +4.8 | +0.4 | FMINI | 67 | PIZZICATO | PLUCK | 5082 |
| -4.8 | +0.1 | HY | 13 | RISER | FX | 3029 |
| +4.8 | -0.1 | PROPHET | 144 | NOISY STAB | KEYS | 3297 |
| +4.7 | +0.3 | FMINI | 23 | BANKS | LEAD | 2663 |
| +4.7 | +0.2 | DIGITAL | 22 | DX BASS | BASS | 2305 |
| +4.7 | +0.3 | VPS | 6 | DIGI BRASS | BRASS | 2628 |
| +4.7 | +0.2 | FMINI | 16 | PULSE HERO | LEAD | 1758 |
| +4.7 | +0.3 | FMINI | 146 | HEAVEN | PAD | 2634 |
| -4.7 | -0.3 | PROPHET | 129 | VOX HUMANA | FX | 2043 |
| +4.7 | +0.2 | FMINI | 51 | JUMP BRASS | LEAD | 1645 |
| -4.7 | -0.3 | MODAL | 16 | BRIGHT PIANO | PIANO | 2433 |
| -4.7 | -0.3 | FMINI | 190 | RISER | FX | 3610 |
| +4.7 | +0.2 | LOFI | 4 | CHIP CHORD | KEYS | 2325 |
| +4.7 | +0.2 | LOFI | 3 | NES BASS | BASS | 2114 |
| +4.7 | +0.4 | VECTOR | 4 | VOX MORPH | PAD | 2882 |
| -4.7 | -0.3 | FM6 | 13 | STRINGS | STRINGS | 1810 |
| -4.7 | -0.3 | PROPHET | 181 | ROBOT VOICE | FX | 2294 |
| -4.6 | -0.3 | PROPHET | 57 | POLY SIREN | FX | 1822 |
| -4.6 | -0.2 | HY | 6 | FM KEYS | KEYS | 1851 |
| -4.6 | -0.2 | ANALOG | 41 | PROTO SUB BASS | BASS | 2028 |
| -4.6 | -0.2 | PROPHET | 174 | SONAR PING | FX | 2702 |
| -4.6 | -0.2 | PROPHET | 148 | SNOW BELL | BELL | 5522 |
| +4.6 | +0.1 | JUNO | 15 | HOOVER JUNO | LEAD | 1625 |
| +4.6 | +0.1 | FMINI | 101 | NIGHT SWIM | PAD | 2287 |
| -4.6 | -2.0 | JUNO | 72 | PERC PLUCK | PLUCK | 7464 |
| +4.5 | +0.0 | JUNO | 122 | INIT | INIT | 1728 |
| +4.5 | +0.1 | VECTOR | 11 | HOLLOW KEYS | KEYS | 2166 |
| +4.5 | +0.0 | FMINI | 91 | THUNDER | FX | 2151 |
| -4.5 | -0.2 | GUITAR | 9 | TWANG | GUITAR | 3350 |
| +4.5 | +0.0 | DIGITAL | 33 | INIT | INIT | 1404 |
| +4.5 | +0.1 | FMINI | 63 | FUNK ARP | PLUCK | 2825 |
| -4.5 | -0.1 | PROPHET | 5 | WARM PAD | PAD | 1544 |
| -4.5 | -0.1 | PROPHET | 136 | SIMMONS TOMS | FX | 2991 |
| +4.5 | +0.0 | JUNO | 36 | BRASS III | BRASS | 2440 |
| +4.5 | +0.1 | WHEEL | 14 | INIT | INIT | 2090 |
| -4.5 | -0.1 | JUNO | 112 | DREAM HAZE | PAD | 2578 |
| +4.5 | +0.1 | FMINI | 41 | WARM PAD | PAD | 2321 |
| +4.5 | +0.0 | FMINI | 143 | SWELL PAD | PAD | 2260 |
| -4.4 | -0.0 | DIGITAL | 11 | GLASS PAD | PAD | 1803 |
| -4.4 | -0.1 | PROPHET | 162 | PULSE MOD I 2 | PAD | 2498 |
| +4.4 | -0.0 | HY | 80 | DRONE UNI | PAD | 2545 |
| -4.4 | +2.7 | JUNO | 74 | NYLON GTR | PAD | 5096 |
| -4.3 | -0.3 | JUNO | 6 | 80S HITS | KEYS | 6039 |
| -4.3 | +0.1 | JUNO | 25 | ORGAN I | ORGAN | 1358 |
| -4.3 | +0.0 | JUNO | 107 | PING BELL | BELL | 6176 |
| -4.3 | -0.1 | PROPHET | 55 | E PIANO | KEYS | 3990 |
| -4.3 | +0.0 | OMNI | 1 | SHIMMER | HARP | 4238 |
| -4.3 | +0.1 | STRINGS | 8 | SLOW STR | STRINGS | 2573 |
| -4.3 | +0.1 | FMINI | 183 | OCEAN | PAD | 2514 |
| +4.3 | -0.2 | FMINI | 3 | PAD SWELL | PAD | 2435 |
| -4.3 | +0.1 | PROPHET | 31 | DAVIS EYES | PAD | 2088 |
| +4.2 | +0.2 | FORMANT | 1 | VOX LEAD | VOICE | 2282 |
| -4.2 | -0.5 | PROPHET | 7 | SQUARE BASS | BASS | 4775 |
| +4.2 | +0.2 | FMINI | 155 | SYNTH HORN | LEAD | 1580 |
| -4.2 | -0.3 | JUNO | 97 | REEDY ORGAN | ORGAN | 1501 |
| -4.2 | -0.4 | MODAL | 7 | MARIMBA | MALLET | 2800 |
| -4.2 | -0.4 | FMINI | 82 | ALIEN CHOIR | PAD | 2430 |
| +4.2 | +0.2 | WHEEL | 10 | SOFT FLUTE | ORGAN | 1392 |
| -4.2 | -0.4 | OMNI | 0 | OMNICHORD | HARP | 3415 |
| -4.2 | -0.3 | PROPHET | 83 | FLY BY | PAD | 2543 |
| +4.2 | +0.2 | PHASE | 17 | CZ SYNC LEAD | LEAD | 2398 |
| +4.2 | +0.2 | ANALOG | 16 | PAN FLUTE | WIND | 1583 |
| +4.2 | +0.2 | HY | 20 | TRANCE | LEAD | 2933 |
| -4.2 | -0.3 | JUNO | 76 | BRIGHT PLK | PAD | 2934 |
| +4.2 | +0.2 | FMINI | 5 | SPACE DRONE | PAD | 2506 |
| +4.2 | +0.2 | JUNO | 2 | JUNO BASS | BASS | 2761 |
| +4.2 | +0.1 | FMINI | 199 | SUB DROP | FX | 1460 |
| +4.1 | +0.1 | FMINI | 126 | WARM SQR | LEAD | 1411 |
| +4.1 | +0.2 | HY | 79 | SPACEDRONE | PAD | 2637 |
| -4.1 | -0.2 | JUNO | 53 | SYN BASS II | BASS | 1758 |
| +4.1 | +0.1 | PROPHET | 45 | SOLO STRING | STRINGS | 1751 |
| -4.1 | -0.3 | JUNO | 19 | TRUMPET | BRASS | 4507 |
| -4.1 | -0.5 | JUNO | 42 | ENG HORN | BRASS | 5854 |
| -4.1 | -0.2 | PROPHET | 182 | SIREN | FX | 1956 |
| -4.1 | -0.3 | PROPHET | 172 | METAL PLATE | FX | 3152 |
| +4.1 | +0.2 | FMINI | 70 | CLAVINET | KEYS | 2599 |
| -4.1 | -0.2 | LOFI | 8 | GB PAD | PAD | 1673 |
| -4.1 | -0.2 | PROPHET | 17 | GLASS BELL | BELL | 2805 |
| +4.1 | +0.1 | FMINI | 100 | SUNRISE | LEAD | 1491 |
| +4.1 | +0.1 | FMINI | 136 | REED BASS | BASS | 2326 |
| -4.1 | -0.2 | JUNO | 101 | OW BASS | BASS | 1421 |
| -4.0 | -0.2 | FMINI | 129 | DREAM FLUTE | LEAD | 2524 |
| -4.0 | -0.2 | FMINI | 167 | BANJO | PLUCK | 3983 |
| -4.0 | -0.2 | GUITAR | 19 | PIZZ CELLO | GUITAR | 2479 |
| -4.0 | -0.1 | PROPHET | 58 | SCI FI | FX | 2064 |
| +4.0 | -0.0 | FORMANT | 11 | YOI LEAD | VOICE | 1193 |
| +4.0 | +0.0 | FORMANT | 8 | MALE CHOIR | VOICE | 2236 |
| -4.0 | -0.4 | NOISE | 1 | RAIN | FX | 4387 |
| +4.0 | -0.0 | FMINI | 29 | SAX LEAD | LEAD | 1234 |
| +4.0 | +0.1 | FMINI | 178 | CHORUS EP | KEYS | 3005 |
| +4.0 | +0.1 | FMINI | 160 | HARP 2 | PLUCK | 2634 |
| -4.0 | -0.1 | PROPHET | 158 | PSYCHO CHOIR | PAD | 2383 |
| +4.0 | -0.0 | FMINI | 106 | BRASS RISE | LEAD | 1510 |
| -3.9 | -0.1 | FMINI | 15 | ACID LEAD | LEAD | 2104 |
| +3.9 | -0.0 | JUNO | 94 | ETHEREAL | PAD | 2101 |
| +3.9 | +0.0 | FMINI | 42 | JUNO PWM | PAD | 2350 |
| +3.9 | +0.0 | FMINI | 140 | VELVET PAD | PAD | 2694 |
| +3.9 | -0.1 | FMINI | 185 | MOTHER | PAD | 1505 |
| -3.9 | -0.1 | GUITAR | 26 | UPRIGHT BASS | GUITAR | 2976 |
| -3.9 | -0.1 | FMINI | 81 | STAR DUST | PAD | 2888 |
| +3.9 | -0.1 | JUNO | 13 | JUNO ORGAN | ORGAN | 2339 |
| +3.9 | -0.2 | PHASE | 5 | CZ LEAD | LEAD | 1450 |
| +3.9 | -0.1 | PROPHET | 11 | P5 LEAD | LEAD | 1673 |
| -3.9 | -0.0 | WHEEL | 13 | REED ORGAN | ORGAN | 2134 |
| -3.9 | +0.0 | PROPHET | 77 | POLY GLIDE | PAD | 2553 |
| +3.8 | -0.2 | JUNO | 1 | JUNO BRASS | BRASS | 2545 |
| -3.8 | +0.1 | HY | 75 | TAPE KEYS | KEYS | 2922 |
| +3.8 | -0.2 | VECTOR | 0 | VS PAD | PAD | 2389 |
| -3.8 | +0.1 | GUITAR | 13 | FUZZ LEAD | GUITAR | 1823 |
| +3.8 | -0.2 | HY | 27 | WIDE SAWS | LEAD | 2643 |
| +3.8 | -0.2 | FMINI | 206 | WIDE SYNC | LEAD | 1629 |
| -3.8 | +0.1 | STRINGS | 5 | GLASS STR | STRINGS | 2533 |
| +3.8 | -0.3 | HY | 15 | FOLD BASS | BASS | 1307 |
| -3.7 | -3.1 | NOISE | 5 | VINYL | FX | 7494 |
| +3.7 | +0.2 | FM6 | 0 | TINE EP | KEYS | 1836 |
| -3.7 | -0.7 | PHASE | 22 | CZ CLAV | KEYS | 4902 |
| +3.7 | +0.4 | FMINI | 98 | ROBOT | FX | 4631 |
| +3.7 | +0.2 | FMINI | 7 | LUSH STRINGS | PAD | 2465 |
| -3.7 | -0.3 | HY | 53 | SUB BASS 2 | BASS | 4012 |
| -3.7 | -0.3 | PROPHET | 117 | SPACE OBOE | WIND | 2423 |
| -3.7 | +0.6 | JUNO | 92 | BASSOON | BASS | 4607 |
| -3.7 | -0.3 | OMNI | 9 | AUTO DARK | HARP | 2706 |
| -3.7 | -0.2 | WSEQ | 13 | DUB STEPS | BASS | 1259 |
| +3.6 | +0.1 | ANALOG | 19 | PWM LEAD | LEAD | 1326 |
| +3.6 | +0.2 | ACID | 6 | BUBBLE | BASS | 3006 |
| +3.6 | +0.1 | JUNO | 23 | CHOIR | VOICE | 1918 |
| -3.6 | -0.3 | DRIFT | 2 | OCTAVE CLOUD | PAD | 1885 |
| -3.6 | -0.3 | PROPHET | 56 | PULSE ORGAN | ORGAN | 1819 |
| +3.6 | +0.1 | FM6 | 26 | DX E.PIANO 1 | KEYS | 2032 |
| -3.6 | -0.3 | PROPHET | 54 | VIBES | MALLET | 3122 |
| +3.6 | +0.1 | LOFI | 1 | GB BASS | BASS | 2499 |
| +3.6 | +0.1 | PROPHET | 90 | I TOLD YOU | LEAD | 2560 |
| -3.6 | -0.2 | PROPHET | 48 | SUB BASS | BASS | 1830 |
| -3.6 | -0.2 | PROPHET | 86 | BLADE RUNNER | PAD | 3624 |
| -3.6 | -0.2 | JUNO | 8 | DREAM PAD | PAD | 4164 |
| -3.5 | -0.2 | HY | 56 | SYNC BASS | BASS | 4154 |
| +3.5 | +0.0 | HY | 23 | INIT | INIT | 1729 |
| +3.5 | -0.0 | FMINI | 122 | HONEY LEAD | LEAD | 1480 |
| -3.5 | -0.2 | FORMANT | 12 | GHOST VOX | VOICE | 3450 |
| +3.5 | +0.1 | JUNO | 4 | POLY KEYS | KEYS | 2637 |
| +3.5 | -0.0 | JUNO | 29 | DONALD PLK | PAD | 1948 |
| -3.5 | -0.1 | DIGITAL | 29 | PERC ORGAN | ORGAN | 1563 |
| -3.5 | -0.1 | PHASE | 2 | CZ STRING | STRINGS | 2129 |
| -3.5 | -0.1 | PHASE | 9 | CZ ORGAN | ORGAN | 1475 |
| -3.5 | -0.1 | FMINI | 17 | TITAN | LEAD | 1557 |
| +3.4 | -0.0 | FMINI | 44 | SWEEP PAD | PAD | 3757 |
| -3.4 | -0.1 | OMNI | 5 | DARK HARP | HARP | 2578 |
| +3.4 | +0.2 | FMINI | 68 | POP PLUCK | PLUCK | 5914 |
| -3.4 | -0.1 | FM6 | 34 | DX VIBES 1 | MALLET | 4022 |
| -3.4 | -0.2 | PROPHET | 173 | LASER ZAP | FX | 4077 |
| +3.4 | -0.0 | FMINI | 104 | VELVET EP | KEYS | 2946 |
| -3.4 | -0.0 | FM6 | 8 | TINE EP 2 | KEYS | 2365 |
| +3.4 | -0.1 | PROPHET | 187 | UNI MONSTER | LEAD | 2436 |
| +3.4 | -0.1 | PROPHET | 208 | PS RESO BELLS | BELL | 2051 |
| +3.4 | -0.1 | KALIMBA | 13 | GAMELAN | MALLET | 2307 |
| +3.4 | +0.1 | HY | 14 | METAL | PLUCK | 5457 |
| -3.4 | +0.0 | ANALOG | 37 | PROTOVISION BASS | BASS | 1839 |
| -3.4 | +0.0 | STRINGS | 1 | VIOLINS | STRINGS | 2508 |
| -3.3 | +0.0 | PROPHET | 105 | ORCHESTRAL 2 | BRASS | 2379 |
| -3.3 | +0.0 | PROPHET | 131 | VOICE | FX | 2217 |
| +3.3 | -0.1 | DIGITAL | 23 | SUITCASE | PIANO | 2655 |
| +3.3 | -0.1 | WHEEL | 8 | JAZZ PERC | ORGAN | 2504 |
| +3.3 | -0.2 | VECTOR | 17 | DIODE VS BASS | BASS | 1273 |
| -3.3 | +0.0 | OMNI | 3 | LONG HARP | HARP | 3266 |
| +3.3 | -0.2 | FMINI | 154 | HORN SECT | LEAD | 1457 |
| -3.3 | +0.0 | OMNI | 17 | INIT | INIT | 3035 |
| -3.3 | +0.0 | GUITAR | 23 | PICKED BASS | GUITAR | 2218 |
| -3.3 | +0.1 | PROPHET | 195 | PS REED ORGAN | ORGAN | 1473 |
| +3.3 | -0.1 | FMINI | 47 | PULSE PAD | PAD | 2986 |
| +3.3 | -0.2 | DIGITAL | 12 | FM BASS | BASS | 2619 |
| +3.3 | -0.2 | FMINI | 2 | PLUCK ARP | PLUCK | 2537 |
| -3.3 | +0.1 | JUNO | 21 | MOVING STR | STRINGS | 2304 |
| -3.3 | +0.1 | PROPHET | 166 | SHIMMER | PAD | 2563 |
| -3.2 | -0.4 | PROPHET | 100 | ATTACK BRASS | BRASS | 2593 |
| +3.2 | +0.2 | ANALOG | 9 | G-FUNK LD | LEAD | 1708 |
| -3.2 | -0.3 | FM6 | 28 | DX BASS 1 | BASS | 2031 |
| -3.2 | -0.3 | JUNO | 82 | TOMITA | STRINGS | 1705 |
| -3.2 | -0.4 | OMNI | 12 | BRIGHT HARP | HARP | 1807 |
| +3.2 | +0.2 | KALIMBA | 12 | DEEP TINE | PLUCK | 1823 |
| +3.2 | +0.2 | PROPHET | 188 | RAVE HOOVER | LEAD | 2684 |
| -3.2 | -0.3 | ANALOG | 1 | 808 DIRTY | BASS | 1153 |
| -3.2 | -0.3 | PROPHET | 46 | GLASS PAD | PAD | 1564 |
| +3.2 | +0.2 | PROPHET | 33 | RUN LIKE LEAD | LEAD | 1525 |
| +3.2 | +0.2 | JUNO | 10 | SYNTH BRASS 2 | BRASS | 2708 |
| +3.2 | +0.2 | KALIMBA | 4 | BRONZE BELL | BELL | 2382 |
| -3.2 | -0.3 | KALIMBA | 14 | PLINK | PLUCK | 3511 |
| -3.2 | -0.4 | HY | 51 | ZAP | FX | 3907 |
| -3.2 | -0.3 | PROPHET | 30 | BURNING BASS | BASS | 3455 |
| +3.2 | +0.2 | ANIMAL | 17 | MOSQUITO | FX | 1635 |
| -3.2 | -0.5 | DIGITAL | 20 | FM PLUCK | PLUCK | 5597 |
| +3.2 | +0.2 | JUNO | 0 | JUNO 106 PAD | PAD | 2131 |
| -3.2 | -0.3 | PROPHET | 125 | HARMONICA 2 | WIND | 1870 |
| -3.2 | -0.3 | JUNO | 93 | BRASS ENS 2 | BRASS | 2459 |
| -3.2 | -0.3 | PROPHET | 113 | SLAP BASS P6 | BASS | 4521 |
| +3.2 | +0.1 | FMINI | 131 | ROUND 808 | BASS | 1429 |
| +3.1 | +0.1 | FM6 | 6 | DRAWBARS | ORGAN | 1818 |
| +3.1 | +0.1 | HY | 68 | SLOW SWEEP | PAD | 1951 |
| -3.1 | -0.4 | PHASE | 26 | CZ RING | FX | 4676 |
| +3.1 | +0.1 | ANIMAL | 18 | BEE | FX | 2322 |
| +3.1 | +0.1 | FMINI | 149 | BREATHE | PAD | 2131 |
| +3.1 | +0.0 | MODAL | 3 | SOFT EP | PIANO | 1674 |
| -3.1 | -0.2 | DIGITAL | 32 | QRT PIPE | ORGAN | 1518 |
| -3.1 | -0.2 | HY | 22 | SPACE BEL | BELL | 2813 |
| +3.1 | +0.0 | TERRAIN | 4 | SADDLE LEAD | LEAD | 2086 |
| +3.0 | +0.0 | PROPHET | 194 | PS FILTER MOD | LEAD | 1639 |
| -3.0 | -0.2 | PHASE | 6 | CZ PAD | PAD | 1887 |
| -3.0 | -0.2 | PROPHET | 124 | CHIFFY ORGAN 2 | WIND | 2402 |
| +3.0 | +0.0 | HY | 63 | SCREAM LD | LEAD | 2925 |
| +3.0 | +0.0 | PROPHET | 69 | PIANO 2 | KEYS | 2274 |
| -3.0 | -0.1 | FMINI | 188 | VOID | PAD | 2256 |
| -3.0 | -0.2 | PROPHET | 106 | ORCHESTRAL 3 | BRASS | 2877 |
| -3.0 | -0.1 | PROPHET | 190 | GATED PAD | PAD | 2989 |
| +3.0 | -0.0 | PLAITS | 4 | SPECTRA | PAD | 1524 |
| -3.0 | -0.1 | VPS | 1 | FORMANT PAD | PAD | 2442 |
| -3.0 | -0.1 | PROPHET | 164 | ROOM STRINGS | PAD | 2403 |
| +3.0 | +2.9 | FMINI | 171 | WURLI 2 | KEYS | 2136 |
| -3.0 | -0.1 | WHEEL | 11 | BLUES ORGN | ORGAN | 1413 |
| -3.0 | -0.1 | NOISE | 0 | WIND | FX | 2842 |
| -3.0 | -0.1 | GUITAR | 0 | NYLON | GUITAR | 2086 |
| -3.0 | -0.1 | STRINGS | 0 | SOLINA | STRINGS | 2683 |
| +3.0 | +2.9 | JUNO | 37 | FANFARE | BRASS | 2806 |
| +3.0 | +2.9 | FMINI | 118 | SIREN LEAD | LEAD | 2183 |
| +3.0 | +2.9 | FMINI | 62 | KALIMBA | PLUCK | 4341 |
| +3.0 | +2.9 | JUNO | 14 | SAW LEAD 106 | LEAD | 2047 |
| +3.0 | +2.9 | DIGITAL | 4 | PIANO | PIANO | 4784 |
| +3.0 | +2.9 | FMINI | 14 | RAVE ARP | LEAD | 3520 |
| +3.0 | +2.9 | JUNO | 22 | BRASS+STR | STRINGS | 3303 |
| +3.0 | +2.8 | VECTOR | 1 | VECTOR SWEEP | PAD | 2307 |
| +3.0 | +2.9 | FMINI | 200 | INIT | INIT | 3166 |
| +2.9 | +2.8 | DIGITAL | 1 | DX RHODES | KEYS | 4958 |
| +2.9 | +2.8 | ACID | 9 | SQR LEAD | LEAD | 2463 |
| -2.9 | -0.1 | PROPHET | 42 | OCTAVE BRASS | BRASS | 1800 |
| -2.9 | -0.1 | PROPHET | 104 | ORCHESTRAL 1 | BRASS | 3165 |
| +2.9 | +2.8 | FMINI | 161 | KOTO | PLUCK | 3282 |
| -2.9 | -0.0 | HY | 30 | BRIGHT BEL | BELL | 2846 |
| -2.9 | -3.0 | ANALOG | 10 | TRAP PLUCK | PLUCK | 5266 |
| -2.9 | -0.1 | FM6 | 4 | SOFT PAD | PAD | 1654 |
| -2.9 | -3.0 | PROPHET | 118 | WIND ORGAN | WIND | 1718 |
| -2.9 | -3.0 | PROPHET | 101 | BRIGHT BRASS | BRASS | 1531 |
| -2.9 | -3.0 | PHASE | 12 | CZ CHOIR | VOICE | 1589 |
| +2.8 | +2.8 | JUNO | 120 | FINAL COUNTDWN | BRASS | 2467 |
| -2.8 | -2.9 | HY | 69 | ENSEMBLE | STRINGS | 1799 |
| +2.8 | +2.7 | JUNO | 18 | BRASS SWELL | BRASS | 2888 |
| +2.8 | +2.7 | PROPHET | 87 | CENTER STAGE | LEAD | 3633 |
| -2.8 | -2.9 | FM6 | 31 | DX PIPES 1 | ORGAN | 1253 |
| -2.8 | -2.9 | JUNO | 43 | BRASS ENS | BRASS | 2046 |
| -2.8 | -2.9 | OMNI | 6 | FAST SHIMMER | HARP | 3056 |
| +2.8 | +2.7 | JUNO | 69 | ORGAN 3 | ORGAN | 3177 |
| +2.8 | +2.7 | VECTOR | 3 | GLASS VS | KEYS | 1930 |
| -2.8 | -2.9 | PROPHET | 143 | HARMONIC RELEAS | KEYS | 1804 |
| +2.8 | +2.7 | NOISE | 11 | STATIC | FX | 7114 |
| +2.8 | +2.7 | ANIMAL | 2 | CMOS MONKEY | FX | 2013 |
| +2.8 | +2.7 | JUNO | 56 | CLAV | KEYS | 3486 |
| +2.8 | +2.7 | HY | 9 | HOOVER | LEAD | 2253 |
| +2.8 | +2.7 | FMINI | 59 | FANFARE | LEAD | 2124 |
| +2.8 | +2.7 | PROPHET | 179 | WOBBLE BASS | BASS | 2776 |
| -2.8 | -2.9 | HY | 11 | VOX | PAD | 3511 |
| -2.8 | -2.9 | FMINI | 197 | GLITCH FX | FX | 2263 |
| +2.8 | +2.7 | ANIMAL | 12 | CARDINAL | FX | 2827 |
| +2.8 | +2.7 | JUNO | 75 | ORCHESTRAL | STRINGS | 4815 |
| -2.8 | -2.8 | PROPHET | 196 | PS OCT SAWTEETH | PAD | 1364 |
| +2.8 | +2.7 | DIGITAL | 31 | HALF REED | WIND | 2639 |
| +2.8 | +2.7 | FMINI | 204 | FUNK BASS 2 | BASS | 2225 |
| -2.7 | -2.8 | GUITAR | 37 | MUTED DISTORTED | GUITAR | 1237 |
| -2.7 | -2.8 | FMINI | 141 | AURORA | PAD | 1600 |
| +2.7 | +2.7 | ANALOG | 8 | FUNK BASS | BASS | 3931 |
| +2.7 | +0.5 | FMINI | 60 | PLUCK SAW | PLUCK | 7337 |
| -2.7 | -2.8 | JUNO | 64 | WAH RELEASE | KEYS | 3969 |
| -2.7 | -2.8 | GUITAR | 28 | HIGH GAIN | GUITAR | 1187 |
| -2.7 | -2.8 | PROPHET | 81 | SLOW ATMO BRASS | PAD | 1783 |
| -2.7 | -2.8 | PROPHET | 161 | RETRO PAD | PAD | 1899 |
| +2.7 | +2.6 | ACID | 1 | SQUELCH | BASS | 1780 |
| -2.7 | -2.8 | ANALOG | 20 | SINE PAD | PAD | 1567 |
| -2.7 | -2.8 | HY | 81 | BP QUACK | FX | 1846 |
| +2.7 | +2.7 | FMINI | 150 | BIG BRASS | LEAD | 2183 |
| +2.7 | +2.6 | MODAL | 21 | INIT | INIT | 2489 |
| -2.7 | -2.8 | ANALOG | 14 | DARK STR | STRINGS | 1649 |
| -2.7 | -2.8 | VPS | 4 | VOX PLUCK | PLUCK | 5829 |
| -2.7 | -2.8 | VPS | 8 | WOBBLE VPS | BASS | 762 |
| +2.7 | +2.6 | HY | 16 | CHIP LEAD | LEAD | 1909 |
| +2.7 | +2.6 | KALIMBA | 1 | MBIRA | PLUCK | 2615 |
| +2.7 | +2.6 | FMINI | 201 | ACID SQUELCH | BASS | 1878 |
| -2.7 | -2.7 | FM6 | 33 | DX CLAV 1 | KEYS | 2180 |
| -2.7 | -2.7 | GUITAR | 24 | DRIVEN BASS | GUITAR | 1447 |
| +2.6 | +2.6 | FORMANT | 10 | SOFT HUM | VOICE | 3208 |
| -2.6 | -2.7 | PROPHET | 123 | CLUB ORGAN 2 | WIND | 1366 |
| -2.6 | -2.7 | ANALOG | 3 | 808 SLIDE | BASS | 904 |
| +2.6 | +2.4 | FMINI | 75 | WURLY | KEYS | 2600 |
| +2.6 | +2.5 | PROPHET | 112 | INCREASE BASS A | BASS | 3402 |
| -2.6 | -2.7 | PROPHET | 2 | P5 STRINGS | STRINGS | 1478 |
| +2.6 | +2.5 | FMINI | 137 | TUBE BASS | BASS | 2016 |
| +2.6 | +2.5 | ANALOG | 7 | WOBBLE | BASS | 1925 |
| -2.6 | -2.7 | HY | 28 | DARK PAD | PAD | 1392 |
| +2.6 | +2.5 | DIGITAL | 5 | AFRO KEYS | KEYS | 4406 |
| +2.6 | +2.5 | HY | 3 | ACID | BASS | 1714 |
| +2.6 | +2.5 | HY | 60 | FIFTHS LD | LEAD | 3596 |
| -2.6 | -2.7 | OMNI | 2 | PLAIN HARP | HARP | 2282 |
| -2.6 | -2.7 | HY | 44 | GHOST PAD | PAD | 2197 |
| -2.6 | -2.7 | FMINI | 182 | PULSE DRONE | PAD | 1875 |
| -2.6 | -2.7 | PROPHET | 84 | FALLING ASLEEP | PAD | 2169 |
| -2.6 | -2.6 | ANALOG | 4 | ACID 303 | BASS | 1040 |
| -2.6 | -2.6 | FM6 | 12 | CLAVINET | KEYS | 1521 |
| +2.6 | +2.5 | ANALOG | 45 | PWM PAD | PAD | 1516 |
| +2.6 | +2.5 | FMINI | 158 | OCT BRASS | LEAD | 2202 |
| -2.5 | -2.6 | PROPHET | 79 | KOMETENMELODIE | PAD | 1640 |
| -2.5 | -2.6 | JUNO | 66 | STRINGS | STRINGS | 1513 |
| -2.5 | -2.6 | PROPHET | 85 | NIGHT DRIVE | PAD | 1873 |
| -2.5 | -2.6 | PROPHET | 159 | STRINGS I | PAD | 1665 |
| +2.5 | +2.4 | WHEEL | 6 | CHAPEL | ORGAN | 3256 |
| -2.5 | -2.6 | DIGITAL | 3 | CLAV | KEYS | 2174 |
| -2.5 | -2.6 | WHEEL | 4 | HOUSE ORGN | ORGAN | 2246 |
| -2.5 | -2.6 | JUNO | 58 | SYNTH PAD | PAD | 2578 |
| -2.5 | -2.6 | PLAITS | 16 | FM GROWL | BASS | 1601 |
| -2.5 | -2.6 | STRINGS | 7 | PULSE STR | STRINGS | 1884 |
| +2.5 | +2.4 | FMINI | 156 | POWER BRS | LEAD | 2027 |
| -2.5 | -2.6 | JUNO | 84 | BASS PLUCK | BASS | 2563 |
| +2.5 | +2.4 | FMINI | 11 | NUMAN | LEAD | 2264 |
| -2.5 | -2.5 | WHEEL | 0 | SOUL ORGAN | ORGAN | 1326 |
| -2.5 | -2.5 | HY | 66 | NEON PAD | PAD | 1565 |
| -2.5 | -2.5 | PROPHET | 142 | NOISY STUFF | KEYS | 1761 |
| +2.4 | +2.4 | NOISE | 10 | RADIO | FX | 2163 |
| -2.4 | -2.6 | GUITAR | 14 | LUTE | GUITAR | 1800 |
| -2.4 | -2.5 | DRIFT | 11 | WIND GLASS | FX | 1510 |
| -2.4 | -2.5 | PROPHET | 137 | FIFTHS | KEYS | 2037 |
| +2.4 | +2.3 | DRIFT | 10 | DRIFT BASS | BASS | 2220 |
| +2.4 | +2.3 | HY | 71 | BIG BRASS | BRASS | 2378 |
| +2.4 | +2.3 | PROPHET | 169 | SYNC SCREAM | LEAD | 2199 |
| -2.4 | -2.5 | PLAITS | 0 | FOLD BASS | BASS | 1773 |
| -2.4 | -2.5 | TERRAIN | 7 | CHAOS FX | FX | 1202 |
| +2.4 | +2.3 | HY | 61 | SOLO LEAD | LEAD | 2391 |
| -2.4 | -2.5 | PROPHET | 76 | PIANET | KEYS | 1462 |
| +2.4 | +2.3 | LOFI | 10 | CHIP ARP | ARP | 2262 |
| +2.4 | +2.3 | FMINI | 205 | UNISON LEAD | LEAD | 1853 |
| -2.4 | -2.5 | FMINI | 18 | FUZZ LEAD | LEAD | 1244 |
| -2.4 | -2.5 | STRINGS | 4 | STR MACHINE | STRINGS | 2174 |
| -2.4 | -2.5 | FORMANT | 7 | AIR CHOIR | VOICE | 1653 |
| -2.4 | -2.5 | GUITAR | 15 | OUD | GUITAR | 1882 |
| -2.4 | -2.5 | FMINI | 177 | MALLET KEY | KEYS | 3218 |
| +2.3 | +2.3 | HY | 7 | WOBBLE | BASS | 1636 |
| +2.3 | +2.3 | PROPHET | 88 | COMMON SYNC | LEAD | 2523 |
| -2.3 | -2.4 | FMINI | 181 | GHOST CHOIR | PAD | 1570 |
| -2.3 | -2.4 | PROPHET | 165 | SH PAD | PAD | 1861 |
| +2.3 | +2.2 | HY | 21 | SAW PLUCK | PLUCK | 5236 |
| -2.3 | -2.4 | PROPHET | 193 | PS TOY PIANO | KEYS | 3620 |
| +2.3 | +2.2 | MODAL | 0 | RHODES | PIANO | 2517 |
| -2.3 | -2.4 | PROPHET | 50 | ACID POLY | BASS | 2236 |
| +2.3 | +2.2 | FM6 | 5 | WOOD BARS | MALLET | 4995 |
| +2.3 | +2.2 | FMINI | 208 | TRILL LEAD | LEAD | 2173 |
| +2.3 | +2.2 | VECTOR | 16 | MS20 VECTOR | LEAD | 1629 |
| +2.3 | +2.2 | FMINI | 90 | JET SWEEP | FX | 3856 |
| +2.3 | +2.2 | FMINI | 209 | MINI KIT | DRUM | 4685 |
| +2.2 | +2.2 | FMINI | 128 | BELL LEAD | LEAD | 3779 |
| +2.2 | +2.1 | HY | 0 | DUAL SAWS | PAD | 3252 |
| -2.2 | -2.3 | GUITAR | 16 | KOTO | GUITAR | 2240 |
| -2.2 | -2.3 | GUITAR | 30 | SHOEGAZE GTR | GUITAR | 1190 |
| +2.2 | +2.1 | FMINI | 112 | SAW WALL | LEAD | 2180 |
| +2.2 | +2.1 | PROPHET | 107 | ATTACK BASS | BASS | 3089 |
| +2.2 | +2.1 | ANALOG | 22 | MINI LEAD | LEAD | 2942 |
| -2.2 | -2.3 | PROPHET | 47 | CHOIR | VOICE | 1185 |
| +2.2 | +2.1 | DIGITAL | 0 | RHODES | KEYS | 3882 |
| -2.2 | -2.3 | GUITAR | 34 | MUTED STEEL | GUITAR | 2043 |
| -2.2 | -2.3 | FMINI | 49 | AIR PAD | PAD | 2348 |
| +2.2 | +2.1 | JUNO | 110 | CELLO | STRINGS | 2439 |
| +2.2 | +2.1 | FMINI | 85 | PULSAR | PAD | 4073 |
| -2.2 | -2.3 | ANIMAL | 10 | BULLFROG | FX | 2890 |
| -2.2 | -2.3 | HY | 48 | SWEEP PAD | PAD | 1420 |
| -2.2 | -2.3 | PROPHET | 185 | BOWED METAL | PAD | 1336 |
| -2.2 | -2.2 | FMINI | 172 | HARPSI 2 | KEYS | 3193 |
| +2.1 | +2.1 | NOISE | 12 | WHOOSH | FX | 3564 |
| +2.1 | +2.0 | HY | 72 | HORN SECT | BRASS | 2123 |
| -2.1 | -2.2 | FM6 | 18 | FLUTE | WIND | 1283 |
| +2.1 | +2.0 | LOFI | 0 | GAME LEAD | LEAD | 2608 |
| +2.1 | +2.0 | ANALOG | 18 | MONO BASS | BASS | 1992 |
| +2.1 | +2.0 | PLAITS | 18 | INIT | INIT | 1807 |
| +2.1 | +2.0 | HY | 31 | SOFT SYNC | LEAD | 2606 |
| -2.1 | -2.2 | GUITAR | 25 | FUZZ BASS GTR | GUITAR | 1343 |
| +2.1 | +2.0 | MODAL | 4 | BRIGHT EP | PIANO | 2862 |
| +2.1 | +2.0 | KALIMBA | 16 | INIT | INIT | 2511 |
| -2.1 | -2.2 | ANIMAL | 7 | CICADA | FX | 2873 |
| -2.1 | -2.2 | JUNO | 38 | STRINGS III | STRINGS | 1537 |
| +2.1 | +2.0 | FORMANT | 13 | VOWEL BASS | BASS | 1596 |
| -2.1 | -2.2 | ACID | 4 | DIST ACID | BASS | 914 |
| +2.1 | +2.0 | HY | 25 | MOOG LEAD | LEAD | 3351 |
| +2.1 | +2.0 | HY | 59 | SQUARE LD | LEAD | 1688 |
| -2.0 | -2.1 | GUITAR | 3 | PALM MUTE | GUITAR | 2111 |
| +2.0 | +1.9 | HY | 37 | UNISON LEAD | LEAD | 3478 |
| +2.0 | +1.9 | PROPHET | 92 | CUT | LEAD | 3196 |
| -2.0 | -2.1 | LOFI | 7 | CHIP NOISE | FX | 5070 |
| +2.0 | +1.9 | JUNO | 106 | ROLLING WAH | KEYS | 2478 |
| -2.0 | -2.1 | GUITAR | 8 | CHUG | GUITAR | 1227 |
| -2.0 | -2.1 | OMNI | 15 | BRIGHT ORGAN | ORGAN | 1728 |
| +2.0 | +1.9 | FMINI | 108 | MONO SYNC | LEAD | 1993 |
| +2.0 | +1.9 | LOFI | 6 | WAVE LEAD | LEAD | 2310 |
| +2.0 | +1.9 | JUNO | 50 | LEAD II | LEAD | 2090 |
| -2.0 | -2.1 | HY | 29 | ACID HARD | BASS | 862 |
| -2.0 | -2.1 | PROPHET | 97 | BREAD & BUTTER | BRASS | 1630 |
| +2.0 | +1.9 | KALIMBA | 10 | WIND CHIMES | BELL | 2884 |
| +2.0 | +1.9 | FMINI | 114 | BIG HOOK | LEAD | 2096 |
| -2.0 | -2.1 | HY | 26 | LADDER PAD | PAD | 1554 |
| -2.0 | -2.1 | PROPHET | 36 | PURPLE KEYS | KEYS | 2141 |
| -2.0 | -2.0 | NOISE | 7 | RISER | FX | 2388 |
| -2.0 | -2.0 | JUNO | 28 | CALLIOPE | ORGAN | 1986 |
| -2.0 | -2.0 | FMINI | 8 | AURA ATMOS | PAD | 2554 |
| +2.0 | +1.9 | GUITAR | 31 | TAPE ECHO GTR | GUITAR | 3969 |
| +2.0 | +1.9 | FMINI | 38 | FUZZ BASS | BASS | 2424 |
| +2.0 | +1.9 | PROPHET | 146 | CRISPY | KEYS | 3112 |
| +2.0 | +1.9 | FM6 | 25 | DX PIANO 1 | KEYS | 2879 |
| +2.0 | +1.9 | PROPHET | 111 | YAZ BASS | BASS | 3366 |
| +1.9 | +1.8 | KALIMBA | 8 | MUTED TINE | PLUCK | 2517 |
| +1.9 | +1.8 | FMINI | 176 | MELLOTRON | KEYS | 2827 |
| -1.9 | -2.0 | HY | 17 | GLASS PAD | PAD | 1838 |
| -1.9 | -2.0 | FMINI | 133 | OCTAVE PLK | BASS | 2017 |
| +1.9 | +1.8 | HY | 70 | POLY BRASS | BRASS | 2007 |
| -1.9 | -2.0 | WHEEL | 2 | JAZZ ORGAN | ORGAN | 2154 |
| +1.9 | +1.8 | PHASE | 24 | CZ GLASS | PAD | 2900 |
| +1.9 | +1.8 | HY | 41 | ORGAN | ORGAN | 2025 |
| +1.9 | +1.8 | PROPHET | 13 | VIBRATO LEAD | LEAD | 2478 |
| +1.9 | +1.8 | JUNO | 105 | HIGH BELLS | BELL | 4120 |
| +1.9 | +1.8 | KALIMBA | 0 | KALIMBA | PLUCK | 2520 |
| +1.9 | +1.8 | FMINI | 127 | SILK PAD LD | LEAD | 3428 |
| -1.9 | -1.9 | JUNO | 83 | SHARP REED | WIND | 1128 |
| +1.9 | +1.8 | LOFI | 5 | 1BIT BEEP | LEAD | 2291 |
| +1.9 | +1.8 | JUNO | 104 | MEOW BASS | BASS | 2336 |
| +1.8 | +1.8 | PHASE | 0 | CZ BASS | BASS | 2545 |
| -1.8 | +0.3 | FMINI | 96 | LASER ZAP | FX | 6255 |
| -1.8 | -1.9 | PROPHET | 202 | PS RANDOM ARP | ARP | 2498 |
| +1.8 | +1.7 | DIGITAL | 26 | FM LEAD | LEAD | 1962 |
| -1.8 | -1.9 | DIGITAL | 9 | KALIMBA | PLUCK | 3765 |
| -1.8 | -1.9 | PROPHET | 80 | 5TH SWEEP | PAD | 2479 |
| +1.8 | +1.7 | PROPHET | 67 | GLIGLI CLAVI | KEYS | 2998 |
| -1.8 | -1.9 | FMINI | 13 | FIFTHS | LEAD | 1655 |
| +1.8 | +1.7 | FMINI | 77 | MUSIC BOX | KEYS | 4057 |
| +1.8 | +1.7 | HY | 62 | PWM LEAD | LEAD | 1860 |
| -1.8 | -1.9 | PROPHET | 41 | BRASS FALL | BRASS | 1831 |
| +1.8 | +1.7 | KALIMBA | 11 | GLASS HARP | BELL | 2707 |
| -1.8 | -1.8 | MODAL | 11 | CELESTA | BELL | 1849 |
| -1.8 | -1.8 | PROPHET | 141 | PHASE | KEYS | 1600 |
| +1.7 | +1.7 | VPS | 7 | VPS BELL | BELL | 4703 |
| +1.7 | +1.7 | FMINI | 123 | MOONLIGHT | LEAD | 2557 |
| -1.7 | -1.8 | PHASE | 10 | CZ BELLS | BELL | 5459 |
| +1.7 | +1.6 | MODAL | 18 | TUBULAR BELLS | BELL | 2683 |
| +1.7 | +1.6 | HY | 42 | FLUTE | WIND | 2494 |
| -1.7 | -1.8 | PROPHET | 43 | STRING ENSEMBLE | STRINGS | 1753 |
| +1.7 | +1.6 | PROPHET | 74 | PIANORGANISM | KEYS | 2754 |
| -1.7 | -1.8 | FM6 | 29 | DX BASS 2 | BASS | 1668 |
| -1.7 | -1.8 | PROPHET | 72 | VOCAL PIANO | KEYS | 2658 |
| -1.7 | -1.8 | PROPHET | 160 | FOGGY STRINGS | PAD | 2662 |
| +1.7 | +1.6 | JUNO | 16 | TURING JUNO | ARP | 7416 |
| +1.7 | +1.6 | PROPHET | 95 | FUSION | LEAD | 3177 |
| -1.7 | -1.8 | PROPHET | 186 | CHIME PAD | PAD | 1733 |
| +1.7 | +1.6 | JUNO | 5 | SYNTHWAVE LD | LEAD | 3205 |
| +1.7 | +1.6 | GUITAR | 4 | CLEAN ELEC | GUITAR | 3348 |
| -1.7 | -1.7 | WHEEL | 1 | GOSPEL | ORGAN | 1809 |
| +1.7 | +1.6 | VECTOR | 15 | CHOIR VS | VOICE | 3323 |
| +1.7 | +1.6 | HY | 67 | WARM PAD | PAD | 2012 |
| +1.7 | +1.6 | FMINI | 117 | CONTROL | LEAD | 2138 |
| +1.6 | +1.6 | PROPHET | 10 | SYNC SWEEP | LEAD | 1590 |
| +1.6 | +1.6 | ANALOG | 34 | DA FUNK LEAD | LEAD | 1234 |
| +1.6 | +1.5 | DIGITAL | 28 | SYN VIBES | MALLET | 3931 |
| +1.6 | +1.5 | NOISE | 14 | INIT | INIT | 2732 |
| -1.6 | -1.7 | WHEEL | 12 | STRING ORG | ORGAN | 2198 |
| +1.6 | +1.5 | HY | 50 | BRASS STAB | BRASS | 3196 |
| +1.6 | +1.5 | FMINI | 144 | OBOE PAD | PAD | 2386 |
| -1.6 | -1.7 | FMINI | 195 | SPACESHIP | FX | 2265 |
| +1.6 | +1.5 | PROPHET | 27 | LETS GO LEAD | LEAD | 1683 |
| -1.6 | -1.7 | DIGITAL | 16 | XYLOPHONE | MALLET | 5045 |
| +1.6 | +1.5 | ANIMAL | 24 | INIT | INIT | 1662 |
| +1.6 | +1.5 | PROPHET | 94 | MOOGYS | LEAD | 2785 |
| -1.6 | -1.7 | FMINI | 153 | STAB 2 | LEAD | 1785 |
| -1.6 | -1.7 | FMINI | 194 | CARPET | FX | 3115 |
| +1.6 | +1.5 | DRIFT | 14 | INIT | INIT | 2206 |
| -1.6 | -1.6 | NOISE | 2 | NZ ARCADE | FX | 3427 |
| +1.6 | +1.5 | FM6 | 36 | INIT | INIT | 1500 |
| +1.6 | +1.5 | GUITAR | 27 | SURF TWANG | GUITAR | 3367 |
| +1.6 | +1.5 | PROPHET | 38 | SYNC GROWL | LEAD | 1659 |
| -1.5 | -1.6 | ANIMAL | 5 | TREE CRICKT | FX | 2447 |
| -1.5 | -1.6 | GUITAR | 7 | OVERDRIVE | GUITAR | 1259 |
| -1.5 | -1.6 | PROPHET | 4 | PWM PAD | PAD | 1518 |
| +1.5 | +1.5 | NOISE | 3 | NZ METAL | FX | 5208 |
| +1.5 | +1.4 | KALIMBA | 2 | SOFT THUMB | PLUCK | 2225 |
| -1.5 | -1.6 | DRIFT | 6 | WARM HUM | PAD | 1423 |
| +1.5 | +1.4 | HY | 34 | SYNC SWEEP | LEAD | 2501 |
| +1.5 | +1.4 | FMINI | 10 | EMERSON | LEAD | 1816 |
| +1.5 | +1.4 | JUNO | 47 | FUNKY I | KEYS | 2459 |
| +1.5 | +1.4 | FMINI | 134 | WOBBLE | BASS | 1751 |
| -1.5 | -1.6 | FM6 | 1 | GLASS BELL | BELL | 2144 |
| +1.5 | +1.4 | JUNO | 98 | FLUTE+HORN | BRASS | 3857 |
| -1.5 | -1.6 | PROPHET | 138 | WAKE UP! | KEYS | 2356 |
| +1.5 | +1.4 | FMINI | 110 | OVERDRIVE | LEAD | 2061 |
| +1.5 | +1.4 | JUNO | 108 | BRASSY ORG | BRASS | 2198 |
| +1.5 | +1.4 | FMINI | 111 | MACHINE | LEAD | 1998 |
| -1.5 | -1.5 | ANIMAL | 22 | ROAR | FX | 1404 |
| +1.4 | +1.4 | GUITAR | 11 | FUNK CLEAN | GUITAR | 3618 |
| +1.4 | +1.4 | FMINI | 124 | SOFT CLAR | LEAD | 2380 |
| +1.4 | +1.4 | PROPHET | 8 | POLY BASS | BASS | 2066 |
| +1.4 | +1.3 | FMINI | 125 | VOICE OOH | LEAD | 2610 |
| -1.4 | -1.5 | FM6 | 9 | BRASS SECT 2 | BRASS | 2650 |
| -1.4 | -1.5 | FMINI | 99 | CALM SEA | FX | 2705 |
| +1.4 | +1.3 | ANALOG | 26 | PROPH LEAD | LEAD | 2218 |
| +1.4 | +1.3 | ANIMAL | 0 | CMOS BIRD | FX | 1923 |
| +1.4 | +1.3 | HY | 35 | POLYMOD KEYS | KEYS | 2222 |
| -1.4 | -1.5 | JUNO | 111 | OWGAN | ORGAN | 1949 |
| -1.4 | -1.5 | DRIFT | 13 | GAZE DRIFT | PAD | 1235 |
| -1.4 | -1.5 | FMINI | 83 | GLASS HARP | PAD | 2066 |
| -1.4 | -1.5 | FMINI | 86 | IRON DRONE | PAD | 1787 |
| -1.4 | -1.5 | PROPHET | 201 | PS SWEEP HARM | FX | 2034 |
| +1.4 | +1.3 | PROPHET | 37 | SYNC RESO | LEAD | 1616 |
| +1.4 | +1.3 | DIGITAL | 14 | GLOCKEN | MALLET | 3234 |
| +1.4 | +1.3 | JUNO | 91 | ORGAN 2 | ORGAN | 2064 |
| -1.4 | -1.5 | MODAL | 6 | SOFT VIBES | MALLET | 1838 |
| -1.4 | -1.5 | PROPHET | 157 | COLD WIND | PAD | 1888 |
| -1.4 | -1.4 | HY | 5 | FM BELL | BELL | 1714 |
| -1.4 | -1.4 | FMINI | 187 | MACHINE HUM | PAD | 2354 |
| -1.3 | -1.4 | JUNO | 17 | BRASS | BRASS | 2590 |
| -1.3 | -1.4 | PROPHET | 203 | PS SAW ARP | ARP | 1641 |
| -1.3 | -1.4 | PLAITS | 6 | VOSIM VOX | VOICE | 1976 |
| -1.3 | -1.4 | HY | 76 | WURLI | PIANO | 2323 |
| +1.3 | +1.2 | PHASE | 15 | CZ EPIANO | KEYS | 3023 |
| +1.3 | +1.2 | PLAITS | 3 | ADD ORGAN | ORGAN | 2333 |
| +1.3 | +1.2 | PROPHET | 28 | HELLO SYNC | LEAD | 1590 |
| +1.3 | +1.2 | PROPHET | 178 | TRILL LEAD | LEAD | 2122 |
| +1.3 | +1.2 | MODAL | 1 | RHODES BARK | PIANO | 1491 |
| +1.3 | +1.2 | OMNI | 8 | OMNI BASS | BASS | 1642 |
| -1.3 | -1.4 | PHASE | 11 | CZ SWEEP | PAD | 2085 |
| +1.3 | +1.2 | ANIMAL | 13 | DOVE | FX | 1926 |
| -1.3 | -1.4 | PROPHET | 204 | PS ALIEN | FX | 905 |
| +1.3 | +1.2 | HY | 57 | SYNC BRASS | BRASS | 3011 |
| +1.3 | +1.2 | GUITAR | 5 | JAZZ BOX | GUITAR | 2830 |
| +1.3 | +1.2 | HY | 39 | KEYS | KEYS | 2824 |
| +1.3 | +1.2 | GUITAR | 10 | AMBIENT GTR | GUITAR | 3317 |
| +1.3 | +1.2 | PROPHET | 65 | CHOP BASS | BASS | 2162 |
| -1.2 | -1.3 | PROPHET | 99 | TROMBONE SET | BRASS | 1852 |
| +1.2 | +1.2 | JUNO | 88 | PHASE ENS | PAD | 2799 |
| +1.2 | +1.2 | HY | 4 | SYNC LEAD | LEAD | 2346 |
| +1.2 | +1.1 | FMINI | 113 | STRIKE | LEAD | 2038 |
| +1.2 | +1.1 | PROPHET | 206 | PS DESC PW MOD | FX | 1950 |
| -1.2 | -1.3 | DIGITAL | 15 | CELESTA | BELL | 2801 |
| +1.2 | +1.1 | KALIMBA | 7 | GLASS | BELL | 2822 |
| -1.2 | -1.3 | FMINI | 105 | TIN WHISTLE | LEAD | 2164 |
| +1.2 | +1.1 | JUNO | 117 | TAKE ON ME | LEAD | 2378 |
| -1.2 | -1.3 | VECTOR | 10 | METAL HIT | FX | 4562 |
| -1.2 | -1.3 | PROPHET | 145 | SOFT STAB | KEYS | 2291 |
| +1.2 | +1.1 | GUITAR | 21 | THUMB BASS | GUITAR | 3323 |
| +1.2 | +1.1 | GUITAR | 32 | 12 STRING | GUITAR | 2543 |
| +1.2 | +1.1 | PLAITS | 13 | ADD PAD | PAD | 2308 |
| +1.2 | +1.1 | DIGITAL | 17 | HARP | HARP | 3050 |
| +1.2 | +1.1 | FM6 | 35 | DX VOICE 1 | VOICE | 1999 |
| -1.2 | -1.3 | PROPHET | 139 | ONE TWO THREE | KEYS | 2081 |
| +1.2 | +1.1 | FMINI | 151 | MUTE TRP | LEAD | 2084 |
| -1.2 | -1.3 | GUITAR | 1 | STEEL | GUITAR | 1966 |
| +1.2 | +1.1 | HY | 33 | STRINGS 2 | STRINGS | 1999 |
| +1.2 | +1.1 | PROPHET | 199 | PS ECHO REPEAT | FX | 1952 |
| -1.2 | -1.2 | ANIMAL | 3 | CMOS BUG | FX | 1861 |
| +1.2 | +1.1 | PHASE | 3 | RESO PLUCK | PLUCK | 6344 |
| -1.1 | -1.2 | FORMANT | 2 | WOW BASS | BASS | 963 |
| +1.1 | +1.1 | STRINGS | 14 | INIT | INIT | 3015 |
| +1.1 | +1.0 | FMINI | 152 | SAX BRASS | LEAD | 2366 |
| +1.1 | +1.0 | FMINI | 147 | GLOW PAD | PAD | 2383 |
| +1.1 | +1.0 | PROPHET | 191 | RING BASS | BASS | 2317 |
| -1.1 | -1.2 | STRINGS | 10 | CHOIR STR | VOICE | 1988 |
| -1.1 | -1.2 | PROPHET | 102 | MILD BRASS | BRASS | 1827 |
| +1.1 | +1.0 | FMINI | 207 | TD SEQUENCE | ARP | 2814 |
| +1.1 | +1.0 | PROPHET | 116 | PERFORMANCE | BASS | 2444 |
| +1.1 | +1.0 | ANALOG | 35 | FLAT BEAT | BASS | 3452 |
| +1.1 | +1.0 | KALIMBA | 3 | BRASS TINE | PLUCK | 2342 |
| -1.1 | -1.2 | ANALOG | 15 | ATMOS PAD | PAD | 1674 |
| -1.1 | -1.2 | DIGITAL | 7 | MUSIC BOX | BELL | 3171 |
| -1.1 | -1.2 | DIGITAL | 19 | TUBE BELL | BELL | 2759 |
| +1.1 | +1.0 | DIGITAL | 18 | BASS GTR | BASS | 3092 |
| +1.1 | +1.0 | ANALOG | 32 | GAZE FUZZ | PAD | 1984 |
| +1.1 | +1.0 | ANIMAL | 1 | CMOS TRILL | FX | 1987 |
| +1.1 | +1.0 | HY | 45 | SYNC SOLO | LEAD | 2240 |
| +1.1 | +1.0 | FMINI | 116 | CRUNCH | LEAD | 1974 |
| -1.1 | -1.2 | PROPHET | 32 | AIR TONIGHT | PAD | 1714 |
| +1.1 | +1.0 | DIGITAL | 10 | PLUGG BELL | BELL | 4332 |
| -1.1 | -1.2 | JUNO | 12 | NOISE SWEEP | FX | 3634 |
| -1.1 | -1.2 | FMINI | 148 | MIDNIGHT ST | PAD | 2130 |
| -1.1 | -1.2 | DIGITAL | 8 | MARIMBA | MALLET | 4524 |
| +1.1 | +1.0 | HY | 38 | PAD | PAD | 2646 |
| -1.1 | -1.1 | JUNO | 49 | LEAD I | LEAD | 1430 |
| -1.1 | -1.1 | MODAL | 8 | BASS MARIMBA | MALLET | 1883 |
| -1.1 | -1.1 | PROPHET | 40 | BRASS SWELL | BRASS | 1308 |
| -1.1 | -1.1 | PROPHET | 70 | TAP ME TWICE | KEYS | 2483 |
| +1.1 | +1.0 | FMINI | 22 | MEGA LEAD | LEAD | 1723 |
| -1.0 | -1.1 | DIGITAL | 27 | TOY PIANO | PIANO | 4365 |
| -1.0 | -1.1 | HY | 46 | PLUCK 2 | PLUCK | 4913 |
| +1.0 | +0.9 | STRINGS | 11 | LOW STR | STRINGS | 2173 |
| +1.0 | +0.9 | JUNO | 40 | HIGH STR | STRINGS | 2083 |
| +1.0 | +0.9 | JUNO | 85 | DARK ENS | PAD | 2404 |
| -1.0 | -1.1 | HY | 54 | DEEP BASS | BASS | 3042 |
| -1.0 | -1.1 | PROPHET | 140 | PULSIFY | KEYS | 3461 |
| -1.0 | -1.1 | DRIFT | 9 | DRIFT KEYS | KEYS | 2378 |
| -1.0 | -1.1 | STRINGS | 2 | CELLOS | STRINGS | 2112 |
| -1.0 | -1.1 | VECTOR | 14 | VS LEAD | LEAD | 1149 |
| +1.0 | +0.9 | JUNO | 3 | JUNO STRINGS | STRINGS | 3190 |
| -0.9 | -1.0 | HY | 74 | SOFT EP | PIANO | 2197 |
| +0.9 | +0.8 | DIGITAL | 30 | ABS BASS | BASS | 3076 |
| +0.9 | +0.9 | PROPHET | 198 | PS DELAYED HARM | FX | 2701 |
| -0.9 | -1.0 | JUNO | 114 | GAZE SWELL | PAD | 1751 |
| -0.9 | -1.0 | FMINI | 169 | CHIME BOX | PLUCK | 2851 |
| +0.9 | +0.8 | JUNO | 113 | GAZE WALL | PAD | 1843 |
| +0.9 | +0.8 | FMINI | 12 | HAMMER | LEAD | 1953 |
| +0.9 | +0.8 | FMINI | 175 | ELEC PIANO | KEYS | 3031 |
| -0.9 | -1.0 | JUNO | 118 | VOYAGER CHORD | KEYS | 2382 |
| -0.9 | -1.0 | FMINI | 165 | ACOUSTIC | PLUCK | 3533 |
| -0.9 | -1.0 | PROPHET | 108 | BASSICALLY | BASS | 2068 |
| +0.9 | +0.8 | PROPHET | 73 | EP | KEYS | 3368 |
| -0.9 | -1.0 | FM6 | 11 | BELLS | BELL | 1863 |
| -0.9 | -1.0 | FM6 | 30 | DX E.ORGAN 1 | ORGAN | 1709 |
| -0.9 | -1.0 | FMINI | 198 | TAPE STOP | FX | 1831 |
| -0.9 | -0.9 | VPS | 2 | VPS BASS | BASS | 1061 |
| +0.9 | +0.8 | MODAL | 12 | MUSIC BOX | BELL | 2219 |
| -0.8 | -0.9 | DIGITAL | 6 | TRAP BELL | BELL | 3088 |
| -0.8 | -0.9 | ANALOG | 17 | FAT LEAD | LEAD | 2232 |
| +0.8 | +0.7 | MODAL | 5 | VIBES | MALLET | 2016 |
| +0.8 | +0.7 | HY | 65 | VINT PAD | PAD | 2101 |
| +0.8 | +0.7 | PROPHET | 120 | MY SPINETT | WIND | 3041 |
| +0.8 | +0.7 | JUNO | 54 | FUNKY III | KEYS | 1984 |
| -0.8 | -0.9 | FM6 | 21 | TUBULAR | BELL | 1580 |
| -0.8 | -0.9 | HY | 36 | CLAV | KEYS | 3335 |
| +0.8 | +0.7 | HY | 64 | HOLLOW PAD | PAD | 1933 |
| -0.8 | -0.9 | STRINGS | 12 | TAPE STR | STRINGS | 1864 |
| -0.8 | -0.7 | TERRAIN | 2 | CRYSTAL | KEYS | 2833 |
| +0.8 | +0.7 | JUNO | 81 | CHORUS FUNK | KEYS | 2732 |
| +0.8 | +0.7 | PHASE | 21 | CZ VIBES | MALLET | 3021 |
| +0.8 | +0.7 | ACID | 10 | INIT | INIT | 3738 |
| -0.8 | -0.9 | FM6 | 23 | DX STRINGS 1 | STRINGS | 2169 |
| +0.8 | +0.7 | DIGITAL | 2 | WURLI | KEYS | 2814 |
| +0.8 | +0.7 | FM6 | 24 | DX ORCHESTRA | STRINGS | 2724 |
| +0.8 | +0.7 | GUITAR | 2 | FOLK STRUM | GUITAR | 2056 |
| +0.8 | +0.7 | PROPHET | 192 | PS UNI GLIDE | LEAD | 2681 |
| -0.7 | -0.8 | ANIMAL | 9 | TOAD | FX | 2784 |
| -0.7 | -0.8 | FMINI | 203 | SLAP BASS | BASS | 1420 |
| +0.7 | +0.6 | FMINI | 179 | HAMMOND | KEYS | 2054 |
| +0.7 | +0.6 | FORMANT | 3 | WHISPER | VOICE | 4109 |
| -0.7 | -0.8 | FMINI | 84 | NORTHERN SKY | PAD | 2224 |
| +0.7 | +0.6 | PROPHET | 122 | WOOD BLOCK | WIND | 3966 |
| -0.7 | -0.8 | STRINGS | 9 | STR STAB | STRINGS | 3796 |
| -0.7 | -0.8 | MODAL | 19 | STEEL PAN | MALLET | 2195 |
| -0.7 | -0.8 | FMINI | 115 | ANGRY BUZZ | LEAD | 1565 |
| +0.7 | +0.6 | DIGITAL | 13 | STEEL DRUM | MALLET | 4575 |
| +0.7 | +0.6 | ANIMAL | 14 | OWL | FX | 1977 |
| +0.7 | +1.5 | PROPHET | 34 | RIGHT PLACE | KEYS | 2263 |
| -0.7 | -0.7 | JUNO | 77 | ORGAN BELL | ORGAN | 2080 |
| +0.7 | +0.6 | JUNO | 62 | PLUCK BELL | PLUCK | 3478 |
| +0.7 | +0.6 | PROPHET | 197 | PS REL REPEAT | FX | 4366 |
| +0.6 | +0.6 | DIGITAL | 21 | FM GRAND | PIANO | 3969 |
| +0.6 | +0.6 | ANIMAL | 11 | CANARY | FX | 2470 |
| +0.6 | +0.6 | JUNO | 78 | ACCORDION | ORGAN | 3431 |
| -0.6 | -0.7 | PROPHET | 78 | SOFT POLY | PAD | 1696 |
| -0.6 | -0.7 | OMNI | 16 | SOFT BASS | BASS | 1220 |
| -0.6 | -0.7 | PHASE | 1 | SOFT KEYS | KEYS | 2987 |
| +0.6 | +0.5 | ANALOG | 40 | NIGHTCALL PAD | PAD | 3261 |
| +0.6 | +0.5 | VPS | 0 | VPS LEAD | LEAD | 2123 |
| -0.6 | -0.7 | PROPHET | 71 | PWM PIANO | KEYS | 3523 |
| +0.6 | +0.5 | FMINI | 88 | HORROR | PAD | 2555 |
| -0.6 | -0.7 | ANALOG | 43 | POLY BELL | LEAD | 4167 |
| -0.6 | -0.7 | PROPHET | 175 | S&H BLEEPS | ARP | 1877 |
| +0.6 | +0.5 | PROPHET | 6 | P5 BASS | BASS | 4595 |
| -0.6 | -0.6 | PLAITS | 14 | FMT CHOIR | VOICE | 1395 |
| -0.5 | -0.6 | FMINI | 168 | PLUCK ARP 2 | PLUCK | 4999 |
| +0.5 | +0.5 | VECTOR | 6 | VS BASS | BASS | 1114 |
| -0.5 | -0.6 | GUITAR | 12 | BLUES DRIVE | GUITAR | 1312 |
| -0.5 | -0.6 | PROPHET | 21 | P5 KEYS | KEYS | 1857 |
| +0.5 | +0.4 | PHASE | 8 | CZ SYNBASS | BASS | 2906 |
| +0.5 | +0.4 | MODAL | 10 | GLOCKENSPIEL | BELL | 2437 |
| -0.5 | -0.6 | VECTOR | 5 | DIGI BELLS | BELL | 2013 |
| -0.5 | -0.6 | FMINI | 132 | RUBBER SUB | BASS | 1550 |
| +0.5 | +0.4 | PROPHET | 35 | TELEKON PAD | PAD | 1997 |
| -0.5 | -0.6 | JUNO | 99 | TOY RHODES | PIANO | 3389 |
| -0.4 | -0.5 | DIGITAL | 24 | CHURCH BEL | BELL | 3203 |
| -0.4 | -0.5 | DRIFT | 4 | BELL HAZE | BELL | 2081 |
| -0.4 | -0.5 | PROPHET | 0 | P5 BRASS | BRASS | 1546 |
| +0.4 | +0.3 | NOISE | 13 | TONAL NZ | FX | 2846 |
| +0.4 | +0.3 | JUNO | 51 | LEAD III | LEAD | 2079 |
| +0.4 | +0.3 | VPS | 3 | SYNC SWEEP | FX | 1640 |
| -0.4 | -0.5 | JUNO | 11 | ARP PLUCK | ARP | 7227 |
| -0.4 | -0.5 | HY | 49 | CHOIR | VOICE | 1988 |
| +0.4 | +0.3 | PROPHET | 23 | LFO WOBBLE | BASS | 1671 |
| +0.4 | +0.3 | FMINI | 135 | STEP BASS | BASS | 1698 |
| -0.4 | -0.5 | PHASE | 7 | CZ RESO | LEAD | 3521 |
| -0.4 | -0.5 | GUITAR | 29 | CHORUS CLEAN | GUITAR | 2684 |
| -0.4 | -0.5 | DRIFT | 3 | FIFTHS | PAD | 1940 |
| -0.4 | -0.5 | TERRAIN | 0 | TERRAIN | PAD | 1601 |
| -0.4 | -0.5 | ANIMAL | 8 | TREEFROG | FX | 2856 |
| -0.4 | -0.5 | GUITAR | 18 | PICK BASS | GUITAR | 1433 |
| +0.4 | +0.3 | JUNO | 67 | VIOLIN | STRINGS | 3305 |
| +0.4 | +0.3 | PLAITS | 17 | FM SCREAM | LEAD | 1520 |
| +0.4 | +0.1 | TERRAIN | 6 | TWISTER | LEAD | 2027 |
| -0.4 | -0.5 | PROPHET | 109 | DOUBLE BASS | BASS | 2095 |
| -0.4 | -0.5 | PROPHET | 115 | DEEP SQUARE BAS | BASS | 2581 |
| +0.4 | +0.3 | FMINI | 157 | MUTED HRN | LEAD | 2050 |
| -0.4 | -0.5 | FMINI | 180 | DEEP SWELL 2 | PAD | 2223 |
| +0.3 | +0.3 | JUNO | 26 | ORGAN II | ORGAN | 2193 |
| -0.3 | -0.4 | MODAL | 2 | SUITCASE | PIANO | 2211 |
| -0.3 | -0.4 | FMINI | 102 | GLASS ARP | PLUCK | 3816 |
| -0.3 | -0.4 | PROPHET | 205 | PS DESC BELLS | BELL | 1765 |
| +0.3 | +0.2 | JUNO | 100 | SURFS UP | FX | 2404 |
| +0.3 | +0.2 | HY | 12 | PLUCK | PLUCK | 5804 |
| -0.3 | -0.4 | PLAITS | 1 | TIDES LEAD | LEAD | 1738 |
| -0.3 | -0.4 | PROPHET | 133 | BEYOND JUPITER | FX | 2593 |
| -0.3 | -0.4 | WSEQ | 6 | OCTAVE BASS | BASS | 1397 |
| -0.3 | -0.4 | GUITAR | 6 | CRUNCH | GUITAR | 1261 |
| +0.3 | +0.2 | STRINGS | 6 | DARK ENS | STRINGS | 2197 |
| -0.3 | -0.4 | HY | 58 | SYNC PAD | PAD | 2276 |
| +0.3 | +0.2 | PHASE | 14 | CZ SOLO | LEAD | 2763 |
| +0.3 | +0.2 | DRIFT | 0 | DRIFT PAD | PAD | 2006 |
| +0.3 | +0.2 | FMINI | 119 | MOSQUITO | LEAD | 2129 |
| +0.3 | +0.1 | FORMANT | 6 | TALK BOX | VOICE | 1378 |
| -0.2 | -0.3 | HY | 52 | FAT BASS | BASS | 3117 |
| +0.2 | +0.1 | HY | 40 | HARPSICHORD | KEYS | 3550 |
| +0.2 | +0.1 | HY | 43 | BELL | BELL | 2026 |
| +0.2 | +0.1 | JUNO | 57 | FRONTIER | PAD | 2162 |
| +0.2 | +0.1 | JUNO | 109 | LOW DARK | PAD | 2046 |
| -0.2 | -0.3 | JUNO | 65 | GONG | BELL | 2320 |
| -0.2 | -0.3 | PROPHET | 126 | RESO FLUTE | WIND | 1436 |
| +0.2 | +0.1 | FM6 | 22 | DX BRASS 1 | BRASS | 3186 |
| -0.2 | -0.3 | FMINI | 19 | GROWL | LEAD | 1463 |
| +0.2 | +0.1 | ANIMAL | 20 | WOLF | FX | 1925 |
| -0.2 | -0.3 | FMINI | 109 | SOUL KEYS | KEYS | 2004 |
| -0.2 | -0.3 | PROPHET | 114 | UNISON FULL-BAS | BASS | 1465 |
| +0.2 | +0.1 | ANALOG | 12 | SUPERSAW | LEAD | 2088 |
| +0.2 | +0.1 | FMINI | 138 | DOUBLE SAW | BASS | 1600 |
| +0.2 | +0.1 | PROPHET | 75 | PLAIN PIANO | KEYS | 2441 |
| -0.2 | -0.3 | HY | 73 | SOFT KEYS | KEYS | 2507 |
| +0.2 | +0.1 | ANALOG | 44 | RING BELL | LEAD | 5901 |
| +0.2 | +0.1 | FMINI | 189 | TIDAL | PAD | 2605 |
| +0.2 | +0.1 | FM6 | 27 | DX SYN LEAD 1 | LEAD | 2028 |
| +0.2 | +0.1 | PROPHET | 98 | BREAD & MARMITE | BRASS | 2306 |
| +0.2 | +0.1 | GUITAR | 20 | FINGER BASS | GUITAR | 3065 |
| -0.1 | -0.2 | ANIMAL | 15 | PEEPER | FX | 2426 |
| -0.1 | -0.2 | GUITAR | 39 | INIT | INIT | 2265 |
| -0.1 | -0.2 | FMINI | 186 | FOG BELLS | PAD | 2427 |
| +0.1 | +0.0 | HY | 47 | FUNK BASS | BASS | 2732 |
| -0.1 | -0.2 | JUNO | 7 | JUNO PIANO | PIANO | 4301 |
| +0.1 | +0.0 | FMINI | 191 | IMPACT | FX | 1969 |
| -0.1 | -0.2 | JUNO | 27 | COMBO ORGAN | ORGAN | 1984 |
| +0.1 | +0.0 | PROPHET | 91 | FUZZ GUITAR | LEAD | 2773 |
| -0.1 | -0.2 | JUNO | 116 | OUTRUN PAD | PAD | 2185 |
| -0.1 | -0.2 | GUITAR | 36 | MUTED ELEC | GUITAR | 3867 |
| +0.1 | -0.0 | JUNO | 59 | SWEEP I | FX | 2434 |
| +0.1 | -0.1 | FMINI | 1 | MOOG BASS | BASS | 1533 |
| +0.0 | -0.0 | ANALOG | 36 | BABY IM YOURS | BASS | 2351 |
| +0.0 | -0.0 | LOFI | 2 | 8BIT ARP | ARP | 2042 |
| +0.0 | -0.1 | DIGITAL | 25 | FM BRASS | BRASS | 1571 |
| +0.0 | -0.1 | KALIMBA | 5 | ALU BARS | MALLET | 2632 |
| +0.0 | -0.1 | KALIMBA | 9 | VIBES | MALLET | 2243 |
