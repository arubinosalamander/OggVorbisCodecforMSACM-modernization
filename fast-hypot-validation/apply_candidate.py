#!/usr/bin/env python3
"""Apply the FAST_HYPOT candidate only to an isolated source-tree copy."""
from pathlib import Path
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: apply_candidate.py path/to/lib/psy.c")
psy = Path(sys.argv[1])
source = psy.read_text(encoding="utf-8")
helper = Path(__file__).with_name("couple_hypot_impl.h").read_text(encoding="utf-8")
old_orig = "FAST_HYPOT((double)(A*fA),(double)(B*fB))"
old_corr = "FAST_HYPOT((double)(fmag*fA),(double)(fmag*fB))"
if source.count(old_orig) != 1 or source.count(old_corr) != 1:
    raise SystemExit("unexpected psy.c: expected exactly one current cast at each couple_point call")
if "couple_hypot(" in source:
    raise SystemExit("psy.c already contains couple_hypot; refusing to patch")
anchor = '#include "misc.h"'
if source.count(anchor) != 1:
    raise SystemExit('unexpected psy.c include layout: cannot find unique #include "misc.h"')
source = source.replace(anchor, anchor + "\n\n" + helper.rstrip() + "\n", 1)
source = source.replace(old_orig, "couple_hypot(A*fA,B*fB)", 1)
source = source.replace(old_corr, "couple_hypot(fmag*fA,fmag*fB)", 1)
psy.write_text(source, encoding="utf-8", newline="\n")
print(f"Applied isolated couple_hypot candidate to {psy}")
