#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Henri David
"""fm1.toml lcd_panel and device/lcd.c's LCD_SEQ as lcd_init walks it (command, count, that many bytes; command 0 a
wait of one byte): with and without FM1B_LCD_PANEL the walk ends exactly at the table's end, every count fits
lcd_small, a wait has one byte; without it the table is the short init (reset, sleep out, RGB565, MADCTL, INVON, NORON,
no panel register); with it, the sequence M-VAVE's fm1-open sends (app/board/lcd.inc display_setup, as confirmed on
a newer and an older FM-1 in Sloop 3): DISPOFF and 100 ms, SLPOUT and 120 ms, then its table byte for byte without its
window and INVOFF, no reset, no NORON. The update loader's SCR_PANEL (bsp/loader/ldr_screen.c) is the same table.
tools/build.py's opt_flags gives FM1B_LCD_PANEL=1 for lcd_panel = true only, and FM1B_LCD_PANEL=0 in the environment
wins. What the panel shows is only seen on an FM-1. Run from the repo root:
  python3 tests/lcd_panel_test.py"""
import importlib
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
build = importlib.import_module("build")
SRC = (ROOT / "device" / "lcd.c").read_text()
PANEL = {0xB2, 0xB7, 0xBB, 0xC0, 0xC2, 0xC3, 0xC4, 0xC6, 0xD0, 0xE0, 0xE1}

failed = 0


def ok(cond, what):
    global failed
    print(("  ok   " if cond else "  FAIL ") + what)
    failed += not cond


def numbers(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return [int(t, 0) for t in re.findall(r"0x[0-9A-Fa-f]+|\d+", text)]


def table(panel):
    """-> LCD_SEQ's bytes as the C preprocessor leaves them with FM1B_LCD_PANEL = panel"""
    body = re.search(r"static const uint8_t LCD_SEQ\[\] = \{(.*?)\n\};", SRC, re.S).group(1)
    out, keep = [], [True]          # keep: (the enclosing level's, this branch's) per #if
    stack = []
    for line in body.split("\n"):
        s = line.strip()
        if s.startswith("#if"):
            if s != "#if FM1B_LCD_PANEL":
                raise SystemExit(f"lcd_panel_test: an #if it does not know in LCD_SEQ: {s}")
            stack.append(keep[-1])
            keep.append(keep[-1] and panel)
        elif s.startswith("#else"):
            keep[-1] = stack[-1] and not panel
        elif s.startswith("#endif"):
            keep.pop()
            stack.pop()
        elif keep[-1]:
            out.append(line)
    return numbers("\n".join(out))


def walk(seq):
    """-> the records (command, data) as lcd_init reads them, or None when the walk does not end at the table's end"""
    recs, r = [], 0
    while r < len(seq):
        if r + 1 >= len(seq) or r + 2 + seq[r + 1] > len(seq):
            return None
        recs.append((seq[r], seq[r + 2:r + 2 + seq[r + 1]]))
        r += 2 + seq[r + 1]
    return recs


# fm1-open V14 app/board/lcd.inc display_setup (command, length, payload; 0x45 a wait), after its own 0x28 + 100 ms
OFFICIAL = [0x11, 0, 0x45, 120,
            0x2a, 4, 0, 0, 0, 0xef, 0x2b, 4, 0, 0x28, 1, 0x17,
            0xb2, 5, 0x0c, 0x0c, 0x0c, 0, 0x33, 0x20, 0,
            0xb7, 1, 0x56, 0xbb, 1, 0x18, 0xc0, 1, 0x2c, 0xc2, 1, 1,
            0xc3, 1, 0x1f, 0xc4, 1, 0x20, 0xc6, 1, 0x0f, 0xd0, 2, 0xa6, 0xa1,
            0xe0, 14, 0xd0, 0x0d, 0x14, 0x0b, 0x0b, 0x07, 0x3a, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2d, 0x32,
            0xe1, 14, 0xd0, 0x0d, 0x14, 0x0b, 0x0b, 0x07, 0x3a, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2d, 0x32,
            0x36, 1, 0, 0x3a, 1, 0x55, 0xe7, 1, 0, 0x51, 1, 255, 0x21, 0]


def official():
    """-> fm1_screen_init's records in lcd_init's form (wait = command 0), its window and INVOFF left out"""
    recs, i = [(0x28, []), (0, [100])], 0
    while i < len(OFFICIAL):
        c, n = OFFICIAL[i], OFFICIAL[i + 1]
        if c == 0x45:
            recs.append((0, [n]))
            i += 2
            continue
        if c not in (0x2a, 0x2b, 0x20):
            recs.append((c, OFFICIAL[i + 2:i + 2 + n]))
        i += 2 + n
    return recs


small = int(re.search(r"static uint8_t lcd_small\[(\d+)\];", SRC).group(1))
for panel in (False, True):
    what = "with lcd_panel" if panel else "without lcd_panel"
    recs = walk(table(panel))
    ok(recs is not None, f"{what}: the walk ends exactly at the table's end")
    recs = recs or []
    ok(all(len(d) <= small for _, d in recs), f"{what}: every count fits lcd_small ({small} B)")
    ok(all(len(d) == 1 for c, d in recs if c == 0), f"{what}: every wait has its one byte")
    cmds = [c for c, _ in recs]
    if not panel:
        ok(not PANEL & set(cmds), f"{what}: no panel register")
        ok(recs == [(0x01, []), (0, [150]), (0x11, []), (0, [120]), (0x3A, [0x55]), (0x36, [0x00]), (0x21, []),
                    (0x13, [])], f"{what}: the short init as before (reset, sleep out, RGB565, MADCTL, INVON, NORON)")
    else:
        ok(recs == official(), f"{what}: fm1-open's sequence, byte for byte (no window, no INVOFF)")
        ok(0x01 not in cmds and 0x13 not in cmds, f"{what}: no reset, no NORON")
        ok(PANEL <= set(cmds) and cmds[-1] == 0x21, f"{what}: every panel register, INVON last")

ldr = (ROOT / "bsp" / "loader" / "ldr_screen.c").read_text()
m = re.search(r"static const uint8_t SCR_PANEL\[\] = \{(.*?)\n\};", ldr, re.S)
ok(bool(m) and walk(numbers(m.group(1))) == official()[4:],
   "the update loader's SCR_PANEL: the same registers after its DISPOFF / SLPOUT")

for conf, env, want in (({"lcd_panel": True}, None, True), ({}, None, False), ({"lcd_panel": False}, None, False),
                        ({"lcd_panel": True}, "0", False), ({}, "1", True)):
    build.CONF = conf
    saved = os.environ.pop("FM1B_LCD_PANEL", None)
    if env is not None:
        os.environ["FM1B_LCD_PANEL"] = env
    got = "-DFM1B_LCD_PANEL=1" in build.opt_flags()
    os.environ.pop("FM1B_LCD_PANEL", None)
    if saved is not None:
        os.environ["FM1B_LCD_PANEL"] = saved
    ok(got == want, f"opt_flags with {conf or 'no lcd_panel'}{f', FM1B_LCD_PANEL={env}' if env else ''}: "
                    f"FM1B_LCD_PANEL {'on' if want else 'off'}")

print("lcd-panel: " + ("FAILED" if failed else "all passed"))
sys.exit(1 if failed else 0)
