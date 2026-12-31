#!/usr/bin/env bash
set -euo pipefail

FFMPEG=${FFMPEG:-ffmpeg}
FFPROBE=${FFPROBE:-ffprobe}
INPUT=${1:?usage: encoder-presets.sh [input.wav]}
OUT=${2:-ovcm-preset-test}
mkdir -p "$OUT"

encode_from() {
  local input=$1 name=$2; shift 2
  "$FFMPEG" -hide_banner -y -loglevel info -i "$input" -map 0:a:0 \
    -c:a ovcm "$@" "$OUT/$name.wav" 2>"$OUT/$name.log"
}

encode() {
  local name=$1; shift
  encode_from "$INPUT" "$name" "$@"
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
grep -Eq '(using preset q=5|quality preset q=5 selected)' "$OUT/omitted.log"
grep -Eq 'bit_rate=[1-9][0-9]*' <<<"$default_info"
grep -q 'nominal profile byte-rate target=20000 bytes/s' "$OUT/omitted.log"

encode explicit-mode -m 1
explicit_mode_info=$(probe explicit-mode)
grep -qi 'codec_tag=0x674f' <<<"$explicit_mode_info"
grep -Eq 'codec_tag=0x674f' <<<"$explicit_mode_info"
grep -Eq '(using preset q=5|quality preset q=5 selected)' "$OUT/explicit-mode.log"
grep -q 'nominal profile byte-rate target=20000 bytes/s' "$OUT/explicit-mode.log"
# Generate small deterministic PCM inputs for every supported legacy profile row.
python3 - "$OUT" <<'PY'
import math
import os
import struct
import sys
import wave

out = sys.argv[1]
for rate in (48000, 44100, 22050, 11025):
    for channels in (2, 1):
        path = os.path.join(out, f"source-{rate}-{channels}.wav")
        frames = bytearray()
        for n in range(rate // 10):
            sample = int(12000 * math.sin(2.0 * math.pi * 997.0 * n / rate))
            frames.extend(struct.pack("<" + "h" * channels, *([sample] * channels)))
        with wave.open(path, "wb") as wav:
            wav.setnchannels(channels)
            wav.setsampwidth(2)
            wav.setframerate(rate)
            wav.writeframes(frames)
PY

# q=5 must select the matching legacy row for all four rates and both layouts.
while read -r rate channels expected_bytes_per_sec; do
  profile_input="$OUT/source-$rate-$channels.wav"
  name="profile-$rate-$channels"
  encode_from "$profile_input" "$name"
  profile_info=$(probe "$name")
  grep -q "sample_rate=$rate" <<<"$profile_info"
  grep -q "channels=$channels" <<<"$profile_info"
  grep -q "nominal profile byte-rate target=$expected_bytes_per_sec bytes/s" "$OUT/$name.log"
  grep -Eq '(using preset q=5|quality preset q=5 selected)' "$OUT/$name.log"
done <<'PROFILES'
48000 2 20000
48000 1 12000
44100 2 20000
44100 1 12000
22050 2 14000
22050 1 8000
11025 2 8000
11025 1 4250
PROFILES

# Exercise the two ends of the legacy quality index range as well.
encode_from "$OUT/source-48000-2.wav" quality-min -quality 0
quality_min_info=$(probe quality-min)
grep -q 'nominal profile byte-rate target=8000 bytes/s' "$OUT/quality-min.log"
grep -q 'quality preset q=0' "$OUT/quality-min.log"

encode_from "$OUT/source-22050-1.wav" quality-max -q:a 10
quality_max_info=$(probe quality-max)
grep -q 'nominal profile byte-rate target=21000 bytes/s' "$OUT/quality-max.log"
grep -q 'quality preset q=10' "$OUT/quality-max.log"


encode explicit-quality -q:a 7
explicit_quality_info=$(probe explicit-quality)
grep -qi 'codec_tag=0x6770' <<<"$explicit_quality_info"
grep -q 'nominal profile byte-rate target=30000 bytes/s' "$OUT/explicit-quality.log"
grep -q 'mode omitted; using preset Mode 2+' "$OUT/explicit-quality.log"

encode explicit-private-quality -quality 6
private_quality_info=$(probe explicit-private-quality)
grep -qi 'codec_tag=0x6770' <<<"$private_quality_info"
grep -q 'nominal profile byte-rate target=24000 bytes/s' "$OUT/explicit-private-quality.log"
grep -q 'quality preset q=6' "$OUT/explicit-private-quality.log"

encode explicit-bitrate -b:a 96k
explicit_bitrate_info=$(probe explicit-bitrate)
grep -qi 'codec_tag=0x6770' <<<"$explicit_bitrate_info"
grep -Eq 'bit_rate=[1-9][0-9]*' <<<"$explicit_bitrate_info"
grep -q 'nominal profile byte-rate target=12000 bytes/s' "$OUT/explicit-bitrate.log"
if grep -q 'using preset q=5' "$OUT/explicit-bitrate.log"; then
  echo "q=5 preset unexpectedly overrode explicit -b:a" >&2
  exit 1
fi

encode quality-over-bitrate -q:a 7 -b:a 96k
quality_wins_info=$(probe quality-over-bitrate)
grep -q 'nominal profile byte-rate target=30000 bytes/s' "$OUT/quality-over-bitrate.log"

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
