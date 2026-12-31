#!/usr/bin/env python3
"""Apply or verify the FAST_HYPOT candidate in an isolated source-tree copy."""
from pathlib import Path
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: apply_candidate.py path/to/lib/psy.c")
psy = Path(sys.argv[1])
source = psy.read_text(encoding="utf-8")
helper = Path(__file__).with_name("couple_hypot_impl.h").read_text(encoding="utf-8").rstrip()
orig_call = "couple_hypot(A*fA,B*fB)"
corr_call = "couple_hypot(fmag*fA,fmag*fB)"
if "couple_hypot(" in source:
    if helper not in source or source.count(orig_call) != 1 or source.count(corr_call) != 1:
        raise SystemExit("psy.c contains a partial or different couple_hypot implementation")
    print(f"Verified existing couple_hypot candidate in {psy}")
    raise SystemExit(0)
old_orig = "FAST_HYPOT((double)(A*fA),(double)(B*fB))"
old_corr = "FAST_HYPOT((double)(fmag*fA),(double)(fmag*fB))"
if source.count(old_orig) != 1 or source.count(old_corr) != 1:
    raise SystemExit("unexpected psy.c: expected exactly one current cast at each couple_point call")
anchor = '#include "misc.h"'
if source.count(anchor) != 1:
    raise SystemExit('unexpected psy.c include layout: cannot find unique #include "misc.h"')
source = source.replace(anchor, anchor + "\n\n" + helper + "\n", 1)
source = source.replace(old_orig, orig_call, 1)
source = source.replace(old_corr, corr_call, 1)
psy.write_text(source, encoding="utf-8", newline="\n")
print(f"Applied isolated couple_hypot candidate to {psy}")
