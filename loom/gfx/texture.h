// Loom GFX — CPU procedural textures (the engine's stand-in for a 2D canvas).
#pragma once
#include "../src/core.h"
#include "color.h"
#include <cstdint>
#include <functional>
#include <vector>

namespace loom::gfx {

struct TextureData {
  int width = 0, height = 0;
  std::vector<uint8_t> pixels; // RGBA8, row 0 = top of the image
  bool valid() const { return width > 0 && height > 0 && (int)pixels.size() == width * height * 4; }
};

struct TextureParams {
  bool sRGB = false;     // colour maps: true; normal/roughness maps: false
  bool repeat = true;
  bool mip = true;
  int anisotropy = 8;
};

// Woven fabric height/albedo weave (deterministic for a given seed).
TextureData weaveTexture(int width = 512, int height = 256, uint32_t seed = 112358);
// Concentric turned/etched rings for bead-blasted metal.
TextureData etchedRings(int size = 1024, int rings = 725, uint32_t seed = 112358);
// Convert a grayscale height map (R channel) into a tangent-space normal map.
TextureData normalFromHeight(const TextureData& height, float strength, bool wrap = true);

// ---- unlimited colour textures (stored sRGB; feed with TextureParams::sRGB = true) ----
// Paint every pixel from a callback: fn(u, v) -> linear RGB (u,v in [0,1], v = 0 at bottom).
TextureData paintTexture(int width, int height, const std::function<Vec3(float, float)>& fn);
// Any multi-stop gradient (linear ColorStops, see color.h ramp()/makePalette()/spectrumRamp()).
TextureData gradientTexture(int width, int height, const std::vector<ColorStop>& stops,
                            bool horizontal = true, bool wrap = false);
// Full hue circle across u: every colour on the wheel in one continuous texture.
TextureData hueSpectrumTexture(int width, int height, float sat = 0.90f, float val = 0.98f,
                               float hueStart = 0.f, float hueSpan = 360.f);

} // namespace loom::gfx
