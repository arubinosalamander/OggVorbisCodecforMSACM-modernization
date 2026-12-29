#!/usr/bin/env python3
"""Generate a compact C++ lookup table from the preserved vorbis.acm dump.inl."""

from __future__ import annotations

import argparse
import re
from pathlib import Path


ARRAY_RE = re.compile(
    r"static const WORD FormatDetail_(0002|0005)_([0-9a-fA-F]{4})"
    r"\[\]\s*=\s*\{([^}]*)\};"
)
WORD_RE = re.compile(r"0x([0-9a-fA-F]{4})")


def ogg_crc(data: bytes | bytearray) -> int:
    """Calculate the Ogg MSB-first CRC (polynomial 0x04C11DB7)."""
    crc = 0
    for value in data:
        crc ^= value << 24
        for _ in range(8):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
    return crc


def extract_ogg_pages(words: list[int], label: str) -> bytes:
    if len(words) < 13:
        raise ValueError(f"{label}: truncated WAVEFORMATEX record")
    cb_size = words[8]
    if cb_size < 8 or cb_size % 2:
        raise ValueError(f"{label}: invalid WAVEFORMATEX cbSize={cb_size}")
    if len(words) != 9 + cb_size // 2:
        raise ValueError(
            f"{label}: WORD count {len(words)} does not match cbSize={cb_size}"
        )

    raw = bytearray()
    for word in words[13:]:
        raw.extend((word & 0xFF, (word >> 8) & 0xFF))
    raw = raw[: cb_size - 8]

    offset = 0
    page_count = 0
    while offset < len(raw):
        # ACM word-aligns cbSize. A final zero byte may be alignment padding,
        # not part of the Ogg page sequence.
        if offset + 1 == len(raw) and raw[offset] == 0:
            break
        if offset + 27 > len(raw) or raw[offset : offset + 4] != b"OggS":
            raise ValueError(f"{label}: invalid Ogg page capture pattern at {offset}")
        if raw[offset + 4] != 0:
            raise ValueError(f"{label}: unsupported Ogg page version")
        segment_count = raw[offset + 26]
        segment_end = offset + 27 + segment_count
        if segment_end > len(raw):
            raise ValueError(f"{label}: truncated Ogg lacing table")
        body_size = sum(raw[offset + 27 : segment_end])
        page_end = segment_end + body_size
        if page_end > len(raw):
            raise ValueError(f"{label}: truncated Ogg page body")

        page = bytearray(raw[offset:page_end])
        stored_crc = int.from_bytes(page[22:26], "little")
        page[22:26] = b"\\x00\\x00\\x00\\x00"
        if ogg_crc(page) != stored_crc:
            raise ValueError(f"{label}: invalid Ogg page CRC at {offset}")

        offset = page_end
        page_count += 1

    if offset == 0 or page_count < 2:
        raise ValueError(f"{label}: expected Vorbis header pages")
    return bytes(raw[:offset])


def parse_dump(path: Path) -> dict[str, list[dict[str, object]]]:
    source = path.read_bytes().decode("latin-1")
    tables: dict[str, dict[int, dict[str, object]]] = {
        "0002": {},
        "0005": {},
    }
    for match in ARRAY_RE.finditer(source):
        group, index_text, body = match.groups()
        index = int(index_text, 16)
        words = [int(value, 16) for value in WORD_RE.findall(body)]
        label = f"FormatDetail_{group}_{index_text}"
        if len(words) < 13:
            raise ValueError(f"{label}: missing WAVEFORMATEX fields")

        tag = words[0]
        channels = words[1]
        rate = words[2] | (words[3] << 16)
        average = words[4] | (words[5] << 16)
        expected_tag = 0x6750 if group == "0002" else 0x6770
        if tag != expected_tag:
            raise ValueError(f"{label}: unexpected format tag 0x{tag:04x}")
        if index in tables[group]:
            raise ValueError(f"{label}: duplicate profile index")

        headers = extract_ogg_pages(words, label)
        tables[group][index] = {
            "rate": rate,
            "channels": channels,
            "average": average,
            "headers": headers,
        }

    result: dict[str, list[dict[str, object]]] = {}
    for group, table in tables.items():
        if sorted(table) != list(range(88)):
            raise ValueError(
                f"FormatDetail_{group}: expected indexes 0..87, found {len(table)}"
            )
        entries = [table[index] for index in range(88)]
        seen: set[tuple[int, int, int]] = set()
        for entry in entries:
            key = (
                int(entry["rate"]),
                int(entry["channels"]),
                int(entry["average"]),
            )
            if key in seen:
                raise ValueError(f"FormatDetail_{group}: duplicate profile {key}")
            seen.add(key)
        result[group] = entries
    return result


def emit_table(tables: dict[str, list[dict[str, object]]], output: Path) -> None:
    lines = [
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "namespace vorbis_mf {",
        "struct LegacyMode3HeaderEntry {",
        "    unsigned rate;",
        "    unsigned channels;",
        "    std::uint32_t average_bytes_per_second;",
        "    const char* data;",
        "    std::size_t size;",
        "};",
        "struct LegacyMode3HeaderView {",
        "    const std::uint8_t* data = nullptr;",
        "    std::size_t size = 0;",
        "};",
    ]

    names: dict[str, list[str]] = {}
    for group in ("0002", "0005"):
        names[group] = []
        for index, entry in enumerate(tables[group]):
            name = f"legacy_mode3_header_{group}_{index:04x}"
            names[group].append(name)
            data = entry["headers"]
            assert isinstance(data, bytes)
            lines.append(f"inline constexpr char {name}[] =")
            for start in range(0, len(data), 32):
                chunk = data[start : start + 32]
                escaped = "".join(f"\\x{byte:02x}" for byte in chunk)
                suffix = ";" if start + 32 >= len(data) else ""
                lines.append(f'    "{escaped}"{suffix}')
        table_name = (
            "legacy_mode3_mode2_entries"
            if group == "0002"
            else "legacy_mode3_mode2plus_entries"
        )
        lines.append(f"inline constexpr LegacyMode3HeaderEntry {table_name}[] = {{")
        for index, entry in enumerate(tables[group]):
            lines.append(
                "    {"
                f'{entry["rate"]}u, {entry["channels"]}u, '
                f'{entry["average"]}u, {names[group][index]}, '
                f'sizeof({names[group][index]}) - 1'
                "},"
            )
        lines.append("};")

    lines.extend(
        [
            "inline LegacyMode3HeaderView find_legacy_mode3_header(",
            "    unsigned rate, unsigned channels, std::uint32_t average, bool plus) noexcept {",
            "    const auto* entries = plus ? legacy_mode3_mode2plus_entries",
            "                                 : legacy_mode3_mode2_entries;",
            "    const std::size_t count = plus ?",
            "        sizeof(legacy_mode3_mode2plus_entries) / sizeof(legacy_mode3_mode2plus_entries[0]) :",
            "        sizeof(legacy_mode3_mode2_entries) / sizeof(legacy_mode3_mode2_entries[0]);",
            "    for (std::size_t i = 0; i < count; ++i) {",
            "        const auto& entry = entries[i];",
            "        if (entry.rate == rate && entry.channels == channels &&",
            "            entry.average_bytes_per_second == average) {",
            "            return {reinterpret_cast<const std::uint8_t*>(entry.data), entry.size};",
            "        }",
            "    }",
            "    return {};",
            "}",
            "} // namespace vorbis_mf",
            "",
        ]
    )
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes("\n".join(lines).encode("ascii"))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    tables = parse_dump(args.input)
    emit_table(tables, args.output)
    print(
        "generated 176 Mode 3 fixed-header entries "
        f"from {args.input} -> {args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
