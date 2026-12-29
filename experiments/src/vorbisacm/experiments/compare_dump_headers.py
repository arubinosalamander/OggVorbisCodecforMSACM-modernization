#!/usr/bin/env python3
"""Compare regenerated legacy ACM WAVEFORMATEX header profiles with dump.inl."""
from __future__ import annotations
import argparse, hashlib, json, re
from pathlib import Path
ARRAY_RE = re.compile(r"(?:static\s+)?(?:const|CONST)\s+WORD\s+FormatDetail_([0-9a-fA-F]{4})_([0-9a-fA-F]{4})\s*\[\s*\]\s*=\s*\{(.*?)\};", re.DOTALL)
WORD_RE = re.compile(r"0x([0-9a-fA-F]{1,4})")
def read_source(path: Path) -> str:
    raw = path.read_bytes()
    for encoding in ("utf-8-sig", "cp932", "latin-1"):
        try: return raw.decode(encoding)
        except UnicodeDecodeError: pass
    raise RuntimeError(f"Cannot decode {path}")
def parse_dump(path: Path) -> dict[int, dict[int, list[int]]]:
    profiles: dict[int, dict[int, list[int]]] = {}
    for _, format_index, body in ARRAY_RE.findall(read_source(path)):
        words = [int(value, 16) for value in WORD_RE.findall(body)]
        if words: profiles.setdefault(words[0], {})[int(format_index, 16)] = words
    return profiles
def extra_header(words: list[int]) -> bytes:
    if len(words) < 9: raise ValueError("WAVEFORMATEX array is shorter than 18 bytes")
    cb_size = words[8]
    payload = b"".join(value.to_bytes(2, "little") for value in words[9:])
    if cb_size < 8: raise ValueError(f"cbSize={cb_size} is shorter than OGGWAVEFORMAT version fields")
    if cb_size > len(payload): raise ValueError(f"cbSize={cb_size} exceeds stored extra bytes={len(payload)}")
    # OGGWAVEFORMAT stores two DWORD version fields before the Ogg header pages.
    return payload[8:cb_size]
def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--baseline", required=True, type=Path)
    parser.add_argument("--generated", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    args = parser.parse_args()
    baseline, generated = parse_dump(args.baseline), parse_dump(args.generated)
    report = {"baseline": str(args.baseline), "generated": str(args.generated), "tags": {}, "overall_match": False}
    all_ok = True
    for tag in (0x6750, 0x6770):
        old, new = baseline.get(tag, {}), generated.get(tag, {})
        indices, matches, mismatches = sorted(set(old) | set(new)), 0, []
        for index in indices:
            if index not in old or index not in new:
                mismatches.append({"profile": index, "reason": "missing profile"}); continue
            old_header, new_header = extra_header(old[index]), extra_header(new[index])
            if old_header == new_header and old[index] == new[index]: matches += 1
            else:
                mismatches.append({"profile": index, "baseline_header_bytes": len(old_header), "generated_header_bytes": len(new_header),
                    "baseline_sha256": hashlib.sha256(old_header).hexdigest(), "generated_sha256": hashlib.sha256(new_header).hexdigest(),
                    "waveformat_words_equal": old[index] == new[index]})
        passed = len(old) == 88 and len(new) == 88 and matches == 88
        all_ok = all_ok and passed
        report["tags"][f"0x{tag:04x}"] = {"baseline_profiles": len(old), "generated_profiles": len(new),
            "exact_header_and_format_matches": matches, "expected_profiles": 88, "passed": passed, "mismatches": mismatches}
        print(f"0x{tag:04x}: baseline={len(old)} generated={len(new)} exact={matches}/88 passed={passed}")
    report["overall_match"] = all_ok
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if not all_ok:
        print(f"Comparison failed; details: {args.report}"); return 1
    print("All 176 WAVEFORMATEX entries match; both 88-profile Ogg header sets are byte-identical.")
    return 0
if __name__ == "__main__": raise SystemExit(main())
