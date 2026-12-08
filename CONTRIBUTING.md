# Contributing to CHRYSALITH

Thanks for helping! CHRYSALITH is a custom firmware for the FM-1, built on [fm1-base](https://github.com/charlesvestal/fm1-base)
by Charles Vestal and [felucca-bsp](https://github.com/hugelton/felucca-bsp) by hugelton, with engines and presets from
[Yehnah](https://github.com/Mello-D/yehnah). Please report CHRYSALITH's bugs and ideas here, not to those projects: its
changes are not theirs to answer. (It is not FRASIL, the ice-themed drone firmware: a different project.)

| What | Where |
|---|---|
| A bug you can reproduce | this repository's Issues: one issue per bug |
| A feature idea or request | this repository's Issues with "idea" in the title (no promise it will be added) |
| How to use it, or how something works | the [manual](docs/MANUAL.md), then an issue if it is still unclear |
| Forks, mods, music, demos | an issue or a message to the author: we love to see them |

## Reporting a bug

Please include the page you were on, what you pressed, what you expected and what happened. For a sound problem, say the
engine and preset, the track's gem and its AGE and IMPURITY effects. If you can, reproduce it in the host simulator with a
script from `app/tests/` (see [BUILDING.md](BUILDING.md)): that makes it easy to fix. A photo or a short video helps.

## Pull requests

Pull requests are welcome, including AI-assisted ones, with the same bar for all:

- keep it small and focused on one thing;
- make sure you understand the change and can explain it;
- test it on a real FM-1 if you can, and say whether you did;
- run `./build.sh` and `./build.sh --host` with `app/tests/basic.txt`, and the script for the area you changed (see
  [BUILDING.md](BUILDING.md));
- new source files carry the licence header `SPDX-License-Identifier: GPL-3.0-only`, and your name in the copyright line;
- edits to a file copied from Yehnah (`app/yh/`) are listed in `app/yh/UPSTREAM.md`;
- anything you bring in from somewhere else says where it comes from and under what licence, and is added to
  [LICENSING.md](LICENSING.md). Material with no stated licence cannot be added.

Two project rules to know: no 64-bit multiply inlined beside a load, and no `double` (see `base/bsp/docs/CPU.md`; the build
checks the first), and Bluetooth stays on fm1-base's own stack.

By contributing you agree that your contribution is licensed under GPL-3.0-only (files of fm1-base's under MPL-2.0 stay
MPL-2.0, file by file).
