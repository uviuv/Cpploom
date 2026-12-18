// Loom GFX — CPU procedural textures.
#include "texture.h"
#include <algorithm>
#include <cmath>

namespace loom::gfx {

static inline float hashf(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return (float)(x & 0xFFFFFF) / (float)0x1000000;
}
static inline float hash2(uint32_t a, uint32_t b) { return hashf(a * 0x9E3779B1U + b * 0x85EBCA77U + 0x165667B1U); }

TextureData weaveTexture(int w, int h, uint32_t seed) {
  TextureData t;
  t.width = w; t.height = h;
  t.pixels.assign((size_t)w * h * 4, 255);
  // base dark, then a 4px-thick thread lattice with per-cell lightness variation.
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      float v = 0.067f; // #111
      const int tx = 3, ty = 2;
      for (int cy = 0; cy < 2; ++cy) {
        int j = (y / 4 - cy) * 4;
        if (j < 0 || j >= h) continue;
        int row = j / 4;
        int y0 = j + ((row * 4) % 8) / 4; // every other row offset by 1px
        if (y < y0 || y >= y0 + ty) continue;
        for (int cx = 0; cx < 2; ++cx) {
          int i = (x / 4 - cx) * 4;
          if (i < 0 || i >= w) continue;
          if (x >= i && x < i + tx) {
            uint32_t hsh = seed ^ ((uint32_t)(j / 4) * 0x9E3779B1U) ^ ((uint32_t)(i / 4) * 0x85EBCA77U);
            // deterministic value shared by every pixel of the same thread cell
            v = 0.38f + 0.58f * hashf(hsh);
          }
        }
      }
      uint8_t g = (uint8_t)(std::lround(clampf(v, 0.f, 1.f) * 255.f));
      size_t k = ((size_t)y * w + x) * 4;
      t.pixels[k] = t.pixels[k + 1] = t.pixels[k + 2] = g;
      t.pixels[k + 3] = 255;
    }
  }
  return t;
}

TextureData etchedRings(int size, int rings, uint32_t seed) {
  TextureData t;
  t.width = size; t.height = size;
  t.pixels.resize((size_t)size * size * 4);
  float cx = size * .5f, cy = size * .5f;
  for (int y = 0; y < size; ++y) {
    for (int x = 0; x < size; ++x) {
      float dx = (x + .5f) - cx, dy = (y + .5f) - cy;
      int ring = std::min(rings - 1, (int)std::sqrt(dx * dx + dy * dy));
      float v = 0.30f + 0.47f * hash2(seed, (uint32_t)ring);
      uint8_t g = (uint8_t)(v * 255.f);
      size_t k = ((size_t)y * size + x) * 4;
      t.pixels[k] = t.pixels[k + 1] = t.pixels[k + 2] = g;
      t.pixels[k + 3] = 255;
    }
  }
  return t;
}

TextureData normalFromHeight(const TextureData& h, float strength, bool wrap) {
  TextureData t;
  t.width = h.width; t.height = h.height;
  t.pixels.assign((size_t)h.width * h.height * 4, 255);
  auto sample = [&](int x, int y) -> float {
    if (wrap) { x = (x % h.width + h.width) % h.width; y = (y % h.height + h.height) % h.height; }
    else { x = std::max(0, std::min(h.width - 1, x)); y = std::max(0, std::min(h.height - 1, y)); }
    return h.pixels[((size_t)y * h.width + x) * 4] / 255.f;
  };
  for (int y = 0; y < h.height; ++y) {
    for (int x = 0; x < h.width; ++x) {
      float dx = (sample(x + 1, y) - sample(x - 1, y)) * strength;
      float dy = (sample(x, y - 1) - sample(x, y + 1)) * strength; // image row 0 = top = +v
      float inv = 1.f / std::sqrt(dx * dx + dy * dy + 1.f);
      float nx = -dx * inv, ny = dy * inv, nz = inv;
      size_t k = ((size_t)y * h.width + x) * 4;
      t.pixels[k] = (uint8_t)((nx * .5f + .5f) * 255.f);
      t.pixels[k + 1] = (uint8_t)((ny * .5f + .5f) * 255.f);
      t.pixels[k + 2] = (uint8_t)((nz * .5f + .5f) * 255.f);
      t.pixels[k + 3] = 255;
    }
  }
  return t;
}

TextureData paintTexture(int w, int h, const std::function<Vec3(float, float)>& fn) {
  TextureData t;
  t.width = w; t.height = h;
  t.pixels.resize((size_t)w * h * 4);
  for (int y = 0; y < h; ++y) {
    float v = 1.f - (y + .5f) / (float)h; // texture v runs bottom-up in GL
    for (int x = 0; x < w; ++x) {
      float u = (x + .5f) / (float)w;
      Vec3 s = linearToSrgb(fn(u, v));
      size_t k = ((size_t)y * w + x) * 4;
      t.pixels[k] = (uint8_t)std::lround(saturate(s.x) * 255.f);
      t.pixels[k + 1] = (uint8_t)std::lround(saturate(s.y) * 255.f);
      t.pixels[k + 2] = (uint8_t)std::lround(saturate(s.z) * 255.f);
      t.pixels[k + 3] = 255;
    }
  }
  return t;
}

TextureData gradientTexture(int w, int h, const std::vector<ColorStop>& stops, bool horizontal, bool wrap) {
  return paintTexture(w, h, [=](float u, float v) { return ramp(stops, horizontal ? u : v, wrap); });
}

TextureData hueSpectrumTexture(int w, int h, float sat, float val, float hueStart, float hueSpan) {
  return paintTexture(w, h, [=](float u, float) { return hsv(hueStart + u * hueSpan, sat, val); });
}

} // namespace loom::gfx
