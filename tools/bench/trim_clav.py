#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# devbench_pkgs.sh --alloy: the bench rows need ~0.4 KB the app slot no longer has, and the bench plays bank BASIC
# only, so the package's copy loses the CLAV 64-sample table (1 KB, read only for bank CLAV). That bank is wrong in
# such a package; nothing else changes. Usage: trim_clav.py <copy>/app/yh/alloy_table2.h
import re
import sys

p = sys.argv[1]
s = open(p).read()
s, n = re.subn(r"static const int16_t AL_TAB13\[8\]\[64\] = \{.*?\n\};",
               "static const int16_t AL_TAB13[1][64] = {{0}};", s, flags=re.S)
assert n == 1, "AL_TAB13 moved"
open(p, "w").write(s)
