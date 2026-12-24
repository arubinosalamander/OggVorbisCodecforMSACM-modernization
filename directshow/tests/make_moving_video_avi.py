#!/usr/bin/env python3
"""Create a small uncompressed AVI containing visibly changing video frames.

The DirectShow A/V regression uses this video-only file as the video source and
muxes each OVCM audio tag into a separate AVI. Keeping this generator in the
repository avoids depending on optional FFmpeg video encoders or external
codec packs in CI.
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path


def chunk(tag: bytes, payload: bytes) -> bytes:
    if len(tag) != 4:
        raise ValueError("AVI chunk IDs must be four bytes")
    return tag + struct.pack("<I", len(payload)) + payload + (b"\0" if len(payload) & 1 else b"")


def list_chunk(kind: bytes, payload: bytes) -> bytes:
    if len(kind) != 4:
        raise ValueError("AVI LIST type must be four bytes")
    return chunk(b"LIST", kind + payload)


def make_video(width: int, height: int, fps: int, seconds: int) -> bytes:
    if width < 32 or height < 32 or width > 320 or height > 240:
        raise ValueError("dimensions must be between 32x32 and 320x240")
    if fps < 1 or fps > 60 or seconds < 1 or seconds > 30:
        raise ValueError("fps or duration is outside the test-fixture bounds")

    frame_count = fps * seconds
    row_stride = (width * 3 + 3) & ~3
    frame_size = row_stride * height
    frame_chunks: list[bytes] = []
    index_entries: list[bytes] = []
    movi_offset = 4  # first chunk header follows the LIST 'movi' fourcc

    for frame in range(frame_count):
        left = (frame * 2) % (width - 12)
        top = (frame * 1) % (height - 12)
        pixels = bytearray()
        # BI_RGB 24-bit DIB rows are stored bottom-up.
        for y in range(height - 1, -1, -1):
            row = bytearray()
            for x in range(width):
                if left <= x < left + 12 and top <= y < top + 12:
                    row.extend((0, 255, 255))  # moving yellow square (BGR)
                else:
                    row.extend((0, 0, 0))
            row.extend(b"\0" * (row_stride - len(row)))
            pixels.extend(row)

        frame_data = bytes(pixels)
        frame_chunk = chunk(b"00db", frame_data)
        frame_chunks.append(frame_chunk)
        index_entries.append(struct.pack("<4sIII", b"00db", 0x10, movi_offset, len(frame_data)))
        movi_offset += len(frame_chunk)

    # AVIMAINHEADER: 14 DWORDs.
    avih = struct.pack(
        "<14I",
        1_000_000 // fps,
        frame_size * fps,
        0,
        0x10,  # AVIF_HASINDEX
        frame_count,
        0,
        1,  # one video stream
        frame_size,
        width,
        height,
        0, 0, 0, 0,
    )
    # AVISTREAMHEADER: vids/DIB, time base 1/fps, no audio stream here.
    strh = struct.pack(
        "<4s4sIHHIIIIIIIIhhhh",
        b"vids", b"DIB ", 0, 0, 0,
        0, 1, fps, 0, frame_count, frame_size, 0xFFFFFFFF, 0,
        0, 0, width, height,
    )
    # BITMAPINFOHEADER: uncompressed 24-bit BGR.
    strf = struct.pack(
        "<IiiHHIIiiII",
        40, width, height, 1, 24, 0, frame_size, 0, 0, 0, 0,
    )

    hdrl = list_chunk(
        b"hdrl",
        chunk(b"avih", avih)
        + list_chunk(b"strl", chunk(b"strh", strh) + chunk(b"strf", strf)),
    )
    movi = list_chunk(b"movi", b"".join(frame_chunks))
    idx1 = chunk(b"idx1", b"".join(index_entries))
    riff_payload = b"AVI " + hdrl + movi + idx1
    return b"RIFF" + struct.pack("<I", len(riff_payload)) + riff_payload


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", default="moving-video.avi")
    parser.add_argument("--width", type=int, default=80)
    parser.add_argument("--height", type=int, default=60)
    parser.add_argument("--fps", type=int, default=25)
    parser.add_argument("--seconds", type=int, default=12)
    args = parser.parse_args()

    data = make_video(args.width, args.height, args.fps, args.seconds)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
    print(
        f"Generated moving AVI: {output} ({args.width}x{args.height}, "
        f"{args.fps} fps, {args.seconds}s, {args.fps * args.seconds} frames, "
        f"{len(data)} bytes)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
