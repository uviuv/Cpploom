#!/usr/bin/env bash
# Download the fonts used by Loom. Fonts are deliberately NOT tracked in git.
set -euo pipefail
cd "$(dirname "$0")/.."
DIR="assets/fonts"
mkdir -p "$DIR"

fetch() {
  local url="$1" out="$2"
  if [ -s "$DIR/$out" ]; then
    echo "present  $out"
  else
    echo "download $out"
    curl -fL --retry 3 --connect-timeout 20 -o "$DIR/$out" "$url"
  fi
}

fetch "https://github.com/google/fonts/raw/main/ofl/inter/Inter%5Bopsz,wght%5D.ttf" "Inter-Variable.ttf"
fetch "https://github.com/google/fonts/raw/main/ofl/instrumentserif/InstrumentSerif-Italic.ttf" "InstrumentSerif-Italic.ttf"
fetch "https://github.com/google/fonts/raw/main/ofl/instrumentserif/InstrumentSerif-Regular.ttf" "InstrumentSerif-Regular.ttf"
fetch "https://github.com/google/fonts/raw/main/ofl/jetbrainsmono/JetBrainsMono%5Bwght%5D.ttf" "JetBrainsMono-Variable.ttf"

echo "verifying checksums..."
( cd "$DIR" && sha256sum -c SHA256SUMS )
echo
echo "Fonts ready. Chinese text also needs the system Noto CJK fonts:"
echo "  sudo apt install fonts-noto-cjk"
