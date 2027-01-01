#!/usr/bin/env bash
set -euo pipefail

FFMPEG=${FFMPEG:-ffmpeg}
OUT=${1:?usage: encode_duration_regression.sh output-dir}
mkdir -p "$OUT"
INPUT="$OUT/input-16s.wav"
python3 mf-transform/tests/generate_duration_regression_wav.py "$INPUT"

while read -r suffix mode; do
  case "$mode" in
    1) expected_tag=674f ;;
    2) expected_tag=6750 ;;
    3) expected_tag=6751 ;;
    *) echo "Unsupported regression mode: $mode" >&2; exit 2 ;;
  esac
  encoded="$OUT/encoded-$suffix.wav"
  decoded="$OUT/decoded-$suffix.wav"
  "$FFMPEG" -hide_banner -y -loglevel error -i "$INPUT" -map 0:a:0 \
    -c:a ovcm -m "$mode" -q:a 5 "$encoded"
  python3 ffmpeg/tests/check_wave_header.py "$encoded" "$expected_tag" 705600
  "$FFMPEG" -hide_banner -y -loglevel error -i "$encoded" -map 0:a:0 \
    -c:a pcm_s16le "$decoded"
  python3 mf-transform/tests/check_pcm_duration.py "$decoded" 705600
done <<'MODES'
mode1 1
mode2 2
mode3 3
MODES

echo "16-second OVCM WAVE encode/decode duration regression passed."
