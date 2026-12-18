#!/usr/bin/env bash
# Analyze a source clip before writing a .loom commentary:
#   - scene cut timestamps (FFmpeg scene score)
#   - a 4-second contact sheet for reading the content
#
# usage: tools/analyze_video.sh source.mp4 [outdir]
set -euo pipefail
cd "$(dirname "$0")/.."

VIDEO="${1:?usage: tools/analyze_video.sh source.mp4 [outdir]}"
OUT="${2:-out/analysis}"
FFMPEG="${FFMPEG:-../.tools/ffmpeg}"
[ -x "$FFMPEG" ] || FFMPEG="ffmpeg"
FFPROBE="${FFPROBE:-../.tools/ffprobe}"
[ -x "$FFPROBE" ] || FFPROBE="ffprobe"

mkdir -p "$OUT"
echo "== metadata =="
"$FFPROBE" -v error -show_entries format=duration -show_entries stream=codec_name,width,height,r_frame_rate \
  -of default=noprint_wrappers=1 "$VIDEO"

echo "== scene cuts (scene > 0.18) =="
"$FFMPEG" -hide_banner -i "$VIDEO" -vf "select='gt(scene,0.18)',showinfo" -an -f null - 2>&1 \
  | grep -o 'pts_time:[0-9.]*' || true

echo "== contact sheet (one frame per 4s) =="
"$FFMPEG" -y -v error -i "$VIDEO" -vf "fps=1/4,scale=400:-1,tile=4x2" -frames:v 1 "$OUT/contact.jpg"
echo "$OUT/contact.jpg"
echo
echo "Next: read the frames, write one 'scene screen' per chapter in a .loom file,"
echo "set video_in to each chapter start, and render with:"
echo "  ./loom showcase --script projects/your_commentary.loom --out out/your_video.mp4"
