#!/usr/bin/env bash
# Build the Loom GFX engine as a static library local to the engine folder, then link the example.
#   ./build.sh   -> build/libgfx.a  and  build/gfx_example(.exe)        (build/ is gitignored)
set -euo pipefail
cd "$(dirname "$0")"

CXX="${CXX:-g++}"
AR="${AR:-ar}"
OUT="build"
OBJ="$OUT/obj"
mkdir -p "$OBJ"

case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*|Windows_NT) LIBS="-lopengl32 -lgdi32 -luser32"; EXE=".exe" ;;
  *) LIBS="-ldl"; EXE="" ;;
esac

# ---- engine library (everything except example.cpp)
ENGINE="context.cpp geometry.cpp texture.cpp environment.cpp renderer.cpp"
OBJS=""
for src in $ENGINE; do
  obj="$OBJ/${src%.cpp}.o"
  $CXX -std=c++17 -O2 -Wall -Wextra -c "$src" -o "$obj"
  OBJS="$OBJS $obj"
done
rm -f "$OUT/libgfx.a"
$AR rcs "$OUT/libgfx.a" $OBJS
echo "built gfx/$OUT/libgfx.a"

# ---- example: links against the library, includes only the public headers
$CXX -std=c++17 -O2 -Wall -Wextra example.cpp "$OUT/libgfx.a" $LIBS -o "$OUT/gfx_example$EXE"
echo "built gfx/$OUT/gfx_example$EXE"
