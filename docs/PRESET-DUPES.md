# Preset duplicate review (2026-12-02): which presets sound alike

**Proposals only: nothing was removed.** Every one of the 1118 presets of all 26 engines was rendered through the host simulator (the firmware itself) with one figure (`tools/renders/dupes.py`):
a note that SOUNDS at C3 (the preset's own TRANSPOSE taken off) held 1.4 s and released, then a short soft note an octave up (velocity and keyboard response); DRUM kits: eight lane notes. The renders were compared on the spectrum of the held note and of the attack, the level envelope,
how much the brightness moves, noisiness and stereo width (level itself is left out). **Not listened** (listening is yours); the score says how alike the *measurements* are, so a pair can be alike on this figure and differ on a chord, a bend or a long hold.

**Score** = 100 - 5 x distance: 100 identical, 80+ very close (the two almost always sound like one preset), 70-80 close (same family of sound), under 60 different. Every preset's score against its nearest match (any engine) is in `docs/preset-similarity.csv` (columns: engine, preset, type, nearest, score, cluster, role).
**Clusters**: presets that all score 70+ against each other (complete linkage, so no chains). **Keeper** per cluster: a protected preset first (an iconic sound, or named in the app's code), then one that is not a converted bank patch, then the most central; the others are *recommended for removal*, never removed here.
Presets named in the app's code (a genre, idea or startup table) cannot be dropped without editing that table: marked.

Total: **54 clusters, 121 presets in them, 67 recommended for removal** (22 of those very close).

| # | Cluster (keeper first) | Engines | Type | Score vs keeper | Recommendation |
|---|---|---|---|---|---|
| 7 | **JAZZ ORGAN** (WHEEL), JAZZ PERC (WHEEL) | WHEEL | ORGAN | 93 | remove JAZZ PERC (keeper: named in the app's code) |
| 29 | **PALM MUTE** (GUITAR), MUTED STEEL (GUITAR) | GUITAR | GUITAR | 92 | remove MUTED STEEL |
| 26 | **MUSIC BOX** (MODAL), BRONZE BELL (KALIMBA), GAMELAN (KALIMBA), GLOCKENSPIEL (MODAL) | KALIMBA/MODAL | BELL/MALLET | 86, 77, 91 | remove BRONZE BELL, GAMELAN, GLOCKENSPIEL (keeper: named in the app's code) |
| 24 | **KALIMBA** (KALIMBA), MBIRA (KALIMBA), DEEP TINE (KALIMBA) | KALIMBA | PLUCK | 89, 83 | remove DEEP TINE; keep (protected): MBIRA [named in the app's code] (keeper: named in the app's code) |
| 52 | **ARP PLUCK** (PROPHET), ARP SAW (PROPHET) | PROPHET | ARP | 88 | remove ARP SAW |
| 33 | **CHUG** (GUITAR), MUTED DISTORTED (GUITAR) | GUITAR | GUITAR | 86 | remove MUTED DISTORTED |
| 31 | **CRUNCH** (GUITAR), BLUES DRIVE (GUITAR) | GUITAR | GUITAR | 84 | remove BLUES DRIVE (keeper: named in the app's code) |
| 21 | **SHARP REED** (JUNO), BRASS ENS 2 (JUNO), REEDY ORGAN (JUNO) | JUNO | BRASS/ORGAN/WIND | 81, 83 | remove BRASS ENS 2, REEDY ORGAN |
| 48 | **BRASS RISE** (FMINI), BIG BRASS (FMINI) | FMINI | LEAD | 82 | remove BIG BRASS |
| 28 | **FOLK STRUM** (GUITAR), STEEL (GUITAR), 12 STRING (GUITAR) | GUITAR | GUITAR | 81, 80 | keep (protected): STEEL [named in the app's code], 12 STRING [named in the app's code] (keeper: named in the app's code) |
| 27 | **LUTE** (GUITAR), NYLON (GUITAR), OUD (GUITAR) | GUITAR | GUITAR | 76, 81 | remove OUD; keep (protected): NYLON [named in the app's code] (keeper: named in the app's code) |
| 37 | **RHODES** (MODAL), SUITCASE (MODAL), BRIGHT EP (MODAL) | MODAL | PIANO | 81, 80 | remove BRIGHT EP; keep (protected): SUITCASE [named in the app's code] (keeper: named in the app's code) |
| 32 | **OVERDRIVE** (GUITAR), FUZZ LEAD (GUITAR), HIGH GAIN (GUITAR) | GUITAR | GUITAR | 81, 76 | remove FUZZ LEAD, HIGH GAIN |
| 43 | **BRASS STAB** (HY), BRASS (HY), BRASS 2 (HY) | HY | BRASS | 81, 80 | remove BRASS, BRASS 2 (keeper: named in the app's code) |
| 15 | **SYN BASS I** (JUNO), STEEL DRUMS (JUNO) | JUNO | BASS/MALLET | 81 | remove STEEL DRUMS (keeper: named in the app's code) |
| 39 | **GRAND PIANO** (MODAL), UPRIGHT (MODAL) | MODAL | PIANO | 80 | remove UPRIGHT (keeper: named in the app's code) |
| 10 | **BIG ROCK** (DRUM), BIG BAND (DRUM), BLUES KIT (DRUM) | DRUM | ACOUSTIC | 77, 80 | remove BIG BAND; keep (protected): BLUES KIT [named in the app's code] (keeper: named in the app's code) |
| 51 | **P5 LEAD** (PROPHET), PWM LEAD (PROPHET) | PROPHET | LEAD | 80 | remove PWM LEAD |
| 11 | **VOYAGER CHORD** (JUNO), JUNO BRASS (JUNO), SYNTH BRASS 2 (JUNO) | JUNO | BRASS/KEYS | 79, 74 | remove JUNO BRASS, SYNTH BRASS 2 (keeper: iconic sound) |
| 22 | **BASS PLUCK** (JUNO), GLASSY WAH (JUNO), FLUTE+HORN (JUNO) | JUNO | BASS/BRASS/KEYS | 79, 78 | remove GLASSY WAH, FLUTE+HORN |
| 49 | **P5 BRASS STAB** (PROPHET), P5 PLUCK (PROPHET) | PROPHET | BRASS/PLUCK | 79 | remove P5 PLUCK |
| 16 | **LEAD II** (JUNO), SYN BASS II (JUNO) | JUNO | BASS/LEAD | 78 | remove SYN BASS II |
| 53 | **BURNING BASS** (PROPHET), ACID POLY (PROPHET) | PROPHET | BASS | 77 | remove ACID POLY |
| 44 | **SPACE BEL** (HY), BRIGHT BEL (HY) | HY | BELL | 77 | remove BRIGHT BEL |
| 6 | **CHIP CHORD** (LOFI), CHIP ARP (LOFI) | LOFI | ARP/KEYS | 77 | remove CHIP ARP |
| 23 | **SHORT HARP** (OMNI), AUTO STRUM (OMNI) | OMNI | HARP | 77 | remove AUTO STRUM |
| 13 | **FUNKY I** (JUNO), ORGAN II (JUNO) | JUNO | KEYS/ORGAN | 77 | remove ORGAN II (keeper: named in the app's code) |
| 40 | **FELT PIANO** (MODAL), SOFT PIANO (MODAL), STEEL PAN (MODAL) | MODAL | MALLET/PIANO | 76, 72 | remove STEEL PAN; keep (protected): SOFT PIANO [named in the app's code] (keeper: named in the app's code) |
| 30 | **CLEAN ELEC** (GUITAR), SURF TWANG (GUITAR) | GUITAR | GUITAR | 75 | remove SURF TWANG (keeper: named in the app's code) |
| 1 | **SYN BRASS** (ANALOG), OBX BRASS (ANALOG) | ANALOG | BRASS | 75 | remove OBX BRASS (keeper: named in the app's code) |
| 50 | **SQUARE BASS** (PROPHET), SLAP BASS (PROPHET) | PROPHET | BASS | 75 | remove SLAP BASS |
| 19 | **ORGAN BELL** (JUNO), DARK ENS (JUNO) | JUNO | ORGAN/PAD | 75 | remove DARK ENS |
| 12 | **BRASS SWELL** (JUNO), FANFARE (JUNO) | JUNO | BRASS | 75 | remove FANFARE |
| 35 | **ACID LEAD** (ACID), SQR LEAD (ACID) | ACID | LEAD | 75 | keep (protected): SQR LEAD [named in the app's code] (keeper: named in the app's code) |
| 4 | **PERC ORGAN** (DIGITAL), HALF REED (DIGITAL) | DIGITAL | ORGAN/WIND | 74 | remove HALF REED |
| 38 | **VIBES** (MODAL), SOFT VIBES (MODAL) | MODAL | MALLET | 74 | keep (protected): SOFT VIBES [named in the app's code] (keeper: named in the app's code) |
| 34 | **ACID HOUSE** (ACID), SQR ACID (ACID) | ACID | BASS | 74 | remove SQR ACID (keeper: named in the app's code) |
| 5 | **CZ SOLO** (PHASE), CZ SYNC LEAD (PHASE) | PHASE | LEAD | 74 | remove CZ SYNC LEAD (keeper: named in the app's code) |
| 14 | **CELESTE** (JUNO), DARK SYNTH (JUNO) | JUNO | BELL/PAD | 73 | remove DARK SYNTH |
| 36 | **CELLOS** (STRINGS), LOW STR (STRINGS) | STRINGS | STRINGS | 73 | remove LOW STR (keeper: named in the app's code) |
| 54 | **SPACE OBOE** (PROPHET), SPACE OBOE CHOR (PROPHET) | PROPHET | WIND | 72 | remove SPACE OBOE CHOR |
| 17 | **FUNKY II** (JUNO), BRASSY ORG (JUNO) | JUNO | BRASS/KEYS | 72 | remove BRASSY ORG |
| 41 | **VS BRASS** (VECTOR), RESO VECTOR (VECTOR) | VECTOR | BRASS/LEAD | 72 | remove RESO VECTOR |
| 47 | **NIGHT SWIM** (FMINI), MELLOTRON (FMINI) | FMINI | KEYS/PAD | 72 | remove MELLOTRON |
| 8 | **MARCH KIT** (DRUM), THUMP KIT (DRUM) | DRUM | ACOUSTIC | 72 | keep (protected): THUMP KIT [named in the app's code] (keeper: named in the app's code) |
| 2 | **MINI BASS** (ANALOG), TAURUS (ANALOG) | ANALOG | BASS | 72 | keep (protected): TAURUS [named in the app's code] (keeper: named in the app's code) |
| 20 | **BRASS 2** (JUNO), PICCOLO (JUNO) | JUNO | BRASS/WIND | 71 | remove PICCOLO |
| 25 | **SOFT THUMB** (KALIMBA), BRASS TINE (KALIMBA) | KALIMBA | PLUCK | 71 | remove BRASS TINE (keeper: named in the app's code) |
| 18 | **FRONTIER** (JUNO), CHORUS FUNK (JUNO) | JUNO | KEYS/PAD | 71 | remove CHORUS FUNK |
| 45 | **DEEP BASS** (HY), FAT BASS (HY) | HY | BASS | 71 | remove FAT BASS (keeper: named in the app's code) |
| 3 | **POLY ZAP** (ANALOG), POLY ZAP (PROPHET) | ANALOG/PROPHET | FX/LEAD | 71 | remove POLY ZAP (keeper: iconic sound) |
| 9 | **PAD KIT** (DRUM), FUNK KIT (DRUM) | DRUM | ACOUSTIC | 71 | keep (protected): FUNK KIT [named in the app's code] (keeper: named in the app's code) |
| 46 | **JUMP BRASS** (FMINI), TRUMPET (FMINI) | FMINI | LEAD | 70 | remove TRUMPET |
| 42 | **VS LEAD** (VECTOR), MS20 VECTOR (VECTOR) | VECTOR | LEAD | 70 | remove MS20 VECTOR (keeper: named in the app's code) |

## By engine: how many presets have a close match (score 70+ against any preset)

| Engine | Presets | With a match 70+ | Of those recommended for removal |
|---|---|---|---|
| ACID | 11 | 4 | 1 |
| ANALOG | 47 | 5 | 1 |
| ANIMAL | 25 | 0 | 0 |
| DIGITAL | 34 | 2 | 1 |
| DRIFT | 15 | 0 | 0 |
| DRUM | 48 | 8 | 1 |
| FM6 | 37 | 0 | 0 |
| MINI | 210 | 6 | 3 |
| VOICE | 15 | 0 | 0 |
| GUITAR | 40 | 18 | 7 |
| HYBRID | 85 | 8 | 4 |
| JUNO | 123 | 31 | 15 |
| KALIMBA | 17 | 7 | 4 |
| LOFI | 12 | 2 | 1 |
| MODAL | 22 | 13 | 4 |
| NOISE | 15 | 0 | 0 |
| OMNI | 18 | 2 | 1 |
| PHASE | 27 | 2 | 1 |
| PLAITS | 19 | 0 | 0 |
| PROPHET | 210 | 15 | 7 |
| STRINGS | 15 | 2 | 1 |
| TERRAIN | 11 | 0 | 0 |
| VECTOR | 19 | 4 | 2 |
| VPS | 11 | 0 | 0 |
| WHEEL | 15 | 2 | 1 |
| WSEQ | 17 | 0 | 0 |

Silent or near-silent on this figure (no tone to compare): JUNO PIZZICATO, JUNO KOTO, JUNO NIGHTCALL ARP, DRIFT SLOW BLOOM, HYBRID RESO ZAP, HYBRID PERC HIT.

Limits: one note and one soft note per preset; arps, patterns, chords, modulation wheel and long evolutions are not compared; a DRUM kit is heard through one eight-note figure. Where two presets are alike here but meant for different genres, keep both: the genre is yours to judge.
