#!/usr/bin/env bash
# Build Loom. Uses the bundled Zig toolchain when present; falls back to g++/clang++.
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$PWD"

if [ ! -s assets/fonts/Inter-Variable.ttf ]; then
  echo "Fonts are missing. Run ./tools/fetch_assets.sh first." >&2
  exit 1
fi

if [ -z "${CXX:-}" ]; then
  if [ -x "../.tools/zig" ]; then CXX="../.tools/zig c++"
  elif command -v zig >/dev/null 2>&1; then CXX="zig c++"
  elif command -v g++ >/dev/null 2>&1; then CXX="g++"
  else CXX="c++"
  fi
fi

INC=(-I"$ROOT/src" -I"$ROOT/projects" -I"$ROOT/third_party")
LIBS=""
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists egl glesv2 freetype2; then
  while IFS= read -r f; do INC+=("$f"); done < <(pkg-config --cflags egl glesv2 freetype2)
  LIBS="$(pkg-config --libs egl glesv2 freetype2)"
else
  for base in "$ROOT/../.tools/sysroot/usr/include" /usr/include; do
    if [ -d "$base/freetype2" ]; then
      INC+=(-I"$base" -I"$base/freetype2")
      break
    fi
  done
  EGL_LIB=""; GLES_LIB=""; FT_LIB=""
  for d in /usr/lib/x86_64-linux-gnu /lib/x86_64-linux-gnu /usr/lib64 /usr/lib; do
    [ -z "$EGL_LIB" ] && [ -e "$d/libEGL.so" ] && EGL_LIB="-lEGL"
    [ -z "$GLES_LIB" ] && [ -e "$d/libGLESv2.so" ] && GLES_LIB="-lGLESv2"
    [ -z "$FT_LIB" ] && [ -e "$d/libfreetype.so" ] && FT_LIB="-lfreetype"
    [ -z "$EGL_LIB" ] && [ -e "$d/libEGL.so.1" ] && EGL_LIB="$d/libEGL.so.1"
    [ -z "$GLES_LIB" ] && [ -e "$d/libGLESv2.so.2" ] && GLES_LIB="$d/libGLESv2.so.2"
    [ -z "$FT_LIB" ] && [ -e "$d/libfreetype.so.6" ] && FT_LIB="$d/libfreetype.so.6"
  done
  LIBS="$EGL_LIB $GLES_LIB $FT_LIB"
fi

$CXX -std=c++17 -O2 -DLOOM_ASSET_DIR="\"$ROOT/assets/fonts\"" "${INC[@]}" \
  src/main.cpp src/studio.cpp src/renderer.cpp src/meshgen.cpp src/canvas.cpp \
  src/font.cpp src/audio.cpp src/video.cpp src/video_clip.cpp src/script.cpp \
  projects/engine_intro.cpp projects/engine_intro_ui.cpp projects/engine_intro_ui2.cpp projects/script_demo.cpp projects/poem.cpp projects/motion.cpp \
  examples/hello.cpp \
  $LIBS -o loom
echo "built $ROOT/loom"
