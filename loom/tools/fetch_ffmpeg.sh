#!/usr/bin/env bash
# Download a static FFmpeg build into .tools/ (ignored by git).
# Use this if your distro has no ffmpeg package.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p .tools
cd .tools
if [ -x ffmpeg ]; then
  echo "ffmpeg already present: $PWD/ffmpeg"
  exit 0
fi
URL="https://johnvansickle.com/ffmpeg/releases/ffmpeg-release-amd64-static.tar.xz"
echo "downloading $URL"
curl -fL --retry 3 -o ffmpeg.tar.xz "$URL"
tar -xf ffmpeg.tar.xz
DIR="$(find . -maxdepth 1 -type d -name 'ffmpeg-*-static' | head -1)"
ln -sfn "$PWD/${DIR#./}/ffmpeg" ffmpeg
ln -sfn "$PWD/${DIR#./}/ffprobe" ffprobe
./ffmpeg -version | head -1
