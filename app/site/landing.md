# CHRYSALITH

CHRYSALITH is a four-track synth, drum machine and song sequencer for the M-VAVE FM-1. Each track has a role, an
instrument and a gem that decides how its four knobs move the sound, and the screen draws the track as a crystal. The
keys play chords on one finger, and the bass and lead keys only offer notes that fit.

![CHRYSALITH on the FM-1's screen: the CRYSTAL page, with the track's lattice and its GEM, PATTERN, AGE and IMPURITY knobs](manual/img/home-crystal.png "CHRYSALITH's CRYSTAL page (host simulator)")

This is version {{VERSION}}, a development release. You install it at your own risk, and the installer can put M-VAVE's own
firmware back.

- [Try it in the browser](emu/). It runs the same code as the FM-1, so you don't need one.
- [Install](install/) it from Chrome or Edge, with the FM-1 connected by USB.
- The [Manual](manual/) goes through every page.
- [Download {{PKG}}](firmware/{{PKG}}) to use the command-line installer: `python3 base/tools/fm1_install.py {{PKG}}`.
- The [Source](https://github.com/Mello-D/chrysalith) is under GPL-3.0-only. It is built on fm1-base and felucca-bsp
  (MPL-2.0), and on Yehnah's engines and presets.

M-VAVE and FM-1 are trademarks of their owners. CHRYSALITH is not affiliated with M-VAVE.
