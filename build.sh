#!/usr/bin/env bash
# Build the ROM. Optionally embed a song:  ./build.sh path/to/song.(mp3|wav|flac|...)
# Needs Docker (uses the official devkitpro/devkitarm image) unless DEVKITARM is set.
# Embedding a song needs ffmpeg.
set -euo pipefail
cd "$(dirname "$0")"

if [ $# -ge 1 ]; then
  command -v ffmpeg >/dev/null || { echo "ffmpeg is needed to convert the song" >&2; exit 1; }
  # 32 kHz is the highest rate the DS stream mixer takes; mono keeps the ROM ~14 MB
  ffmpeg -loglevel error -y -i "$1" -vn -ac 1 -ar 32000 -c:a pcm_s16le nitrofiles/song.wav
  echo "embedded $(du -h nitrofiles/song.wav | cut -f1) of audio"
fi

if [ -n "${DEVKITARM:-}" ]; then
  make
else
  docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/src -w /src devkitpro/devkitarm make
fi
echo "ROM: $PWD/rickangelion.nds"
