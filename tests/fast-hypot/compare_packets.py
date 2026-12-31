#!/usr/bin/env python3
"""Compare Ogg packet payloads and decoded PCM from A, B, and C."""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import struct

def wav_data(path):
    b = path.read_bytes()
    if len(b) < 12 or b[:4] != b"RIFF" or b[8:12] != b"WAVE":
        raise ValueError(f"{path}: not RIFF/WAVE")
    pos = 12
    while pos + 8 <= len(b):
        name = b[pos:pos+4]
        size = struct.unpack_from("<I", b, pos+4)[0]
        start = pos + 8
        end = start + size
        if end > len(b):
            raise ValueError(f"{path}: truncated {name!r} chunk")
        if name == b"data":
            return b[start:end]
        pos = end + (size & 1)
    raise ValueError(f"{path}: missing data chunk")

def ogg_packets(data, label):
    pos = 0
    order = []
    packets = {}
    partial = {}
    while pos < len(data):
        if pos + 27 > len(data) or data[pos:pos+4] != b"OggS":
            raise ValueError(f"{label}: invalid Ogg page at data offset {pos}")
        if data[pos+4] != 0:
            raise ValueError(f"{label}: unsupported Ogg version")
        serial = struct.unpack_from("<I", data, pos+14)[0]
        nseg = data[pos+26]
        table_end = pos + 27 + nseg
        if table_end > len(data):
            raise ValueError(f"{label}: truncated lacing table")
        lacing = data[pos+27:table_end]
        body_len = sum(lacing)
        page_end = table_end + body_len
        if page_end > len(data):
            raise ValueError(f"{label}: truncated Ogg page body")
        if serial not in packets:
            order.append(serial)
            packets[serial] = []
            partial[serial] = bytearray()
        body_pos = table_end
        for lace in lacing:
            partial[serial].extend(data[body_pos:body_pos+lace])
            body_pos += lace
            if lace < 255:
                packets[serial].append(bytes(partial[serial]))
                partial[serial].clear()
        pos = page_end
    unfinished = [serial for serial, buf in partial.items() if buf]
    if unfinished:
        raise ValueError(f"{label}: unfinished packet(s) for serial(s) {unfinished}")
    return [packets[serial] for serial in order]

def first_packet_difference(a, b):
    if len(a) != len(b):
        return {"kind": "stream-count", "left": len(a), "right": len(b)}
    for si, (sa, sb) in enumerate(zip(a, b)):
        if len(sa) != len(sb):
            return {"kind": "packet-count", "stream": si, "left": len(sa), "right": len(sb)}
        for pi, (pa, pb) in enumerate(zip(sa, sb)):
            if pa != pb:
                return {
                    "kind": "packet-bytes", "stream": si, "packet": pi,
                    "left_bytes": len(pa), "right_bytes": len(pb),
                    "left_sha256": hashlib.sha256(pa).hexdigest(),
                    "right_sha256": hashlib.sha256(pb).hexdigest(),
                }
    return None

def first_pcm_difference(a, b):
    if a == b:
        return None
    limit = min(len(a), len(b))
    offset = next((i for i in range(limit) if a[i] != b[i]), limit)
    return {
        "kind": "pcm-bytes", "offset": offset,
        "left_bytes": len(a), "right_bytes": len(b),
        "left_sha256": hashlib.sha256(a).hexdigest(),
        "right_sha256": hashlib.sha256(b).hexdigest(),
    }

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--output-root", required=True)
    ap.add_argument("--csv", required=True)
    ap.add_argument("--json", required=True)
    args = ap.parse_args()
    root = Path(args.output_root)
    files = sorted((root / "A").glob("*.wav"))
    if not files:
        raise SystemExit("no A output files found")
    rows = []
    pair_names = ("A_vs_B", "A_vs_C", "B_vs_C")
    pair_keys = (("A_vs_B", "A", "B"), ("A_vs_C", "A", "C"), ("B_vs_C", "B", "C"))
    summary = {
        "definition": {
            "A": "v0.1.2 source",
            "B": "development source",
            "C": "development source with couple_hypot candidate applied in temporary copy",
            "packet_comparison": "exact Ogg packet payload bytes grouped by logical-stream first-seen order; raw page data SHA-256 also recorded",
            "pcm_comparison": "exact decoded PCM WAVE data-chunk bytes from each matching A/B/C encoder+decoder build",
        },
        "cases": len(files),
        "packet_pairs": {pair: {"equal": 0, "different": 0} for pair in pair_names},
        "pcm_pairs": {pair: {"equal": 0, "different": 0} for pair in pair_names},
        "packet_examples": {pair: [] for pair in pair_names},
        "pcm_examples": {pair: [] for pair in pair_names},
    }
    for fa in files:
        name = fa.name
        paths = {key: root / key / name for key in ("A", "B", "C")}
        decoded = {key: root / key / "decoded" / name for key in ("A", "B", "C")}
        missing = [str(p) for p in [*paths.values(), *decoded.values()] if not p.is_file()]
        if missing:
            raise SystemExit(f"missing matrix output for {name}: {missing}")
        raw = {key: wav_data(paths[key]) for key in ("A", "B", "C")}
        pkt = {key: ogg_packets(raw[key], str(paths[key])) for key in ("A", "B", "C")}
        pcm = {key: wav_data(decoded[key]) for key in ("A", "B", "C")}
        packet_eq = {pair: pkt[left] == pkt[right] for pair, left, right in pair_keys}
        pcm_eq = {pair: pcm[left] == pcm[right] for pair, left, right in pair_keys}
        packet_diffs = {pair: first_packet_difference(pkt[left], pkt[right]) for pair, left, right in pair_keys}
        pcm_diffs = {pair: first_pcm_difference(pcm[left], pcm[right]) for pair, left, right in pair_keys}
        for pair in pair_names:
            same_packets = packet_eq[pair]
            same_pcm = pcm_eq[pair]
            summary["packet_pairs"][pair]["equal" if same_packets else "different"] += 1
            summary["pcm_pairs"][pair]["equal" if same_pcm else "different"] += 1
            if not same_packets and len(summary["packet_examples"][pair]) < 12:
                summary["packet_examples"][pair].append({"case": name, "first_difference": packet_diffs[pair]})
            if not same_pcm and len(summary["pcm_examples"][pair]) < 12:
                summary["pcm_examples"][pair].append({"case": name, "first_difference": pcm_diffs[pair]})
        rows.append({
            "case": name,
            "A_vs_B_packets_equal": packet_eq["A_vs_B"],
            "A_vs_C_packets_equal": packet_eq["A_vs_C"],
            "B_vs_C_packets_equal": packet_eq["B_vs_C"],
            "A_vs_B_pcm_equal": pcm_eq["A_vs_B"],
            "A_vs_C_pcm_equal": pcm_eq["A_vs_C"],
            "B_vs_C_pcm_equal": pcm_eq["B_vs_C"],
            "A_vs_B_first_packet_difference": json.dumps(packet_diffs["A_vs_B"], sort_keys=True) if packet_diffs["A_vs_B"] else "",
            "A_vs_C_first_packet_difference": json.dumps(packet_diffs["A_vs_C"], sort_keys=True) if packet_diffs["A_vs_C"] else "",
            "B_vs_C_first_packet_difference": json.dumps(packet_diffs["B_vs_C"], sort_keys=True) if packet_diffs["B_vs_C"] else "",
            "A_vs_B_first_pcm_difference": json.dumps(pcm_diffs["A_vs_B"], sort_keys=True) if pcm_diffs["A_vs_B"] else "",
            "A_vs_C_first_pcm_difference": json.dumps(pcm_diffs["A_vs_C"], sort_keys=True) if pcm_diffs["A_vs_C"] else "",
            "B_vs_C_first_pcm_difference": json.dumps(pcm_diffs["B_vs_C"], sort_keys=True) if pcm_diffs["B_vs_C"] else "",
            "A_streams": len(pkt["A"]), "B_streams": len(pkt["B"]), "C_streams": len(pkt["C"]),
            "A_packets": sum(map(len, pkt["A"])),
            "B_packets": sum(map(len, pkt["B"])),
            "C_packets": sum(map(len, pkt["C"])),
            "A_pcm_bytes": len(pcm["A"]), "B_pcm_bytes": len(pcm["B"]), "C_pcm_bytes": len(pcm["C"]),
            "A_pcm_sha256": hashlib.sha256(pcm["A"]).hexdigest(),
            "B_pcm_sha256": hashlib.sha256(pcm["B"]).hexdigest(),
            "C_pcm_sha256": hashlib.sha256(pcm["C"]).hexdigest(),
            "A_data_sha256": hashlib.sha256(raw["A"]).hexdigest(),
            "B_data_sha256": hashlib.sha256(raw["B"]).hexdigest(),
            "C_data_sha256": hashlib.sha256(raw["C"]).hexdigest(),
            "A_vs_B_data_equal": raw["A"] == raw["B"],
            "A_vs_C_data_equal": raw["A"] == raw["C"],
            "B_vs_C_data_equal": raw["B"] == raw["C"],
        })
    with Path(args.csv).open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    Path(args.json).write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))

if __name__ == "__main__":
    main()
