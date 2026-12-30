#!/usr/bin/env bash
# Build the ROM, optionally embedding the song and the music video:
#   ./build.sh                       ROM only (reads rickroll.wav / rickroll.rvid from the SD card)
#   ./build.sh music_video.mp4       audio AND video from one file
#   ./build.sh song.mp3              audio only
#   ./build.sh song.mp3 video.mp4    audio and video from separate files
# Needs Docker (official devkitpro/devkitarm image) unless a full devkitPro with nds-dev is installed.
# Run with no arguments to rebuild using the files already in nitrofiles/.
# Embedding needs ffmpeg (and python3 for the video).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p nitrofiles

has_video() {
  [ -n "$(ffprobe -v error -select_streams v:0 -show_entries stream=codec_type -of csv=p=0 "$1" 2>/dev/null)" ] &&
  # cover art in an MP3 counts as a "video" stream with one frame; ignore it
  [ "$(ffprobe -v error -select_streams v:0 -show_entries stream_disposition=attached_pic -of csv=p=0 "$1")" != "1" ]
}

if [ $# -ge 1 ]; then
  command -v ffmpeg >/dev/null || { echo "ffmpeg is needed to convert the song" >&2; exit 1; }
  # 32 kHz is the highest rate the DS stream mixer takes; mono keeps the ROM smaller
  ffmpeg -loglevel error -y -i "$1" -vn -ac 1 -ar 32000 -c:a pcm_s16le nitrofiles/song.wav
  echo "embedded $(du -h nitrofiles/song.wav | cut -f1) of audio"
  rm -f nitrofiles/video.rvid
  video="${2:-$1}"
  if has_video "$video"; then
    python3 tools/make_video.py "$video" nitrofiles/video.rvid ${VIDEO_ARGS:-}
  else
    echo "no video stream found, building audio only"
  fi
fi

# Use a local devkitPro only if it has the current libnds (calico-based); otherwise use Docker
dkp="${DEVKITPRO:-/opt/devkitpro}"
if [ -z "${USE_DOCKER:-}" ] && [ -n "${DEVKITARM:-}" ] &&
   [ -f "$dkp/libnds/include/nds/ndstypes.h" ] && [ -d "$dkp/calico" ]; then
  make
else
  if [ -n "${DEVKITARM:-}" ]; then
    echo "local devkitPro is missing libnds/calico (install with: sudo dkp-pacman -S nds-dev), using Docker"
  fi
  command -v docker >/dev/null || { echo "Docker is needed to build (or install devkitPro's nds-dev)" >&2; exit 1; }
  docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/src -w /src devkitpro/devkitarm make
fi
echo "ROM: $PWD/rickangelion.nds"
