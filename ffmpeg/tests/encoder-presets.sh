#!/usr/bin/env bash
set -euo pipefail

FFMPEG=${FFMPEG:-ffmpeg}
FFPROBE=${FFPROBE:-ffprobe}
INPUT=${1:?usage: encoder-presets.sh [input.wav]}
OUT=${2:-ovcm-preset-test}
mkdir -p "$OUT"

encode() {
  local name=$1; shift
  "$FFMPEG" -hide_banner -y -loglevel info -i "$INPUT" -map 0:a:0 \
    -c:a ovcm "$@" "$OUT/$name.wav" 2>"$OUT/$name.log"
}

probe() {
  "$FFPROBE" -v error -select_streams a:0 \
    -show_entries stream=codec_tag,bit_rate,sample_rate,channels \
    -of default=noprint_wrappers=1 "$OUT/$1.wav"
}

encode omitted
default_info=$(probe omitted)
grep -qi 'codec_tag=0x6770' <<<"$default_info"
grep -q 'mode omitted; using preset Mode 2+' "$OUT/omitted.log"
grep -q 'using preset q=5' "$OUT/omitted.log"
grep -q 'bit_rate=160000' <<<"$default_info"

encode explicit-mode -m 1
explicit_mode_info=$(probe explicit-mode)
grep -qi 'codec_tag=0x674f' <<<"$explicit_mode_info"
grep -q 'using preset q=5' "$OUT/explicit-mode.log"

encode explicit-quality -q:a 7
explicit_quality_info=$(probe explicit-quality)
grep -qi 'codec_tag=0x6770' <<<"$explicit_quality_info"
grep -q 'bit_rate=240000' <<<"$explicit_quality_info"
grep -q 'mode omitted; using preset Mode 2+' "$OUT/explicit-quality.log"

encode explicit-private-quality -quality 6
private_quality_info=$(probe explicit-private-quality)
grep -qi 'codec_tag=0x6770' <<<"$private_quality_info"
grep -q 'bit_rate=192000' <<<"$private_quality_info"
grep -q 'quality preset q=6' "$OUT/explicit-private-quality.log"

encode explicit-bitrate -b:a 160k
explicit_bitrate_info=$(probe explicit-bitrate)
grep -qi 'codec_tag=0x6770' <<<"$explicit_bitrate_info"
grep -q 'bit_rate=160000' <<<"$explicit_bitrate_info"
if grep -q 'using preset q=5' "$OUT/explicit-bitrate.log"; then
  echo "q=5 preset unexpectedly overrode explicit -b:a" >&2
  exit 1
fi

encode quality-over-bitrate -q:a 7 -b:a 96k
quality_wins_info=$(probe quality-over-bitrate)
grep -q 'bit_rate=240000' <<<"$quality_wins_info"

encode explicit-tag -tag:a 0x674f
explicit_tag_info=$(probe explicit-tag)
grep -qi 'codec_tag=0x674f' <<<"$explicit_tag_info"

if "$FFMPEG" -hide_banner -y -loglevel error -i "$INPUT" -map 0:a:0 \
  -c:a ovcm -m 1 -tag:a 0x6770 "$OUT/conflicting-mode-tag.wav" \
  >"$OUT/conflicting-mode-tag.log" 2>&1; then
  echo "conflicting -m and -tag:a unexpectedly succeeded" >&2
  exit 1
fi
grep -q 'conflicts with the explicitly selected codec tag' "$OUT/conflicting-mode-tag.log"

if "$FFMPEG" -hide_banner -y -loglevel error -i "$INPUT" -map 0:a:0 \
  -c:a ovcm -q:a 7.5 "$OUT/fractional-quality.wav" \
  >"$OUT/fractional-quality.log" 2>&1; then
  echo "fractional legacy quality unexpectedly succeeded" >&2
  exit 1
fi
grep -q 'quality must be an integer from 0 through 10' "$OUT/fractional-quality.log"

echo "OVCM encoder preset tests passed."
