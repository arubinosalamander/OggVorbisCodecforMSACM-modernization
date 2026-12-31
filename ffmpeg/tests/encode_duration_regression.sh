#!/usr/bin/env bash
set -euo pipefail

FFMPEG=${FFMPEG:-ffmpeg}
OUT=${1:?usage: encode_duration_regression.sh output-dir}
mkdir -p "$OUT"
INPUT="$OUT/input-16s.wav"
python3 mf-transform/tests/generate_duration_regression_wav.py "$INPUT"

while read -r tag mode; do
  encoded="$OUT/encoded-$tag.wav"
  decoded="$OUT/decoded-$tag.wav"
  "$FFMPEG" -hide_banner -y -loglevel error -i "$INPUT" -map 0:a:0 \
    -c:a ovcm -m "$mode" "$encoded"
  python3 ffmpeg/tests/check_wave_header.py "$encoded" "$tag" 705600
  "$FFMPEG" -hide_banner -y -loglevel error -i "$encoded" -map 0:a:0 \
    -c:a pcm_s16le "$decoded"
  python3 mf-transform/tests/check_pcm_duration.py "$decoded" 705600
done <<'MODES'
674f 1
6750 2
6751 3
MODES

echo "16-second OVCM WAVE encode/decode duration regression passed."
