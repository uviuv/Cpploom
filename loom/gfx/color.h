// Loom GFX — colour spaces and ramps. Every colour is a linear RGB Vec3 in [0,1]+;
// any sRGB / 0-255 / HSV / HSL / Kelvin value can be converted into one.
#pragma once
#include "../src/core.h"
#include <initializer_list>
#include <vector>

namespace loom::gfx {

// ---------------------------------------------------------------- sRGB -> linear
inline Vec3 srgb01ToLinear(float r, float g, float b, float scale = 1.f) {
  Color c = srgbToLinear(Color(r, g, b, 1.f));
  return Vec3(c.r * scale, c.g * scale, c.b * scale);
}
inline Vec3 rgb255(int r, int g, int b, float scale = 1.f) {
  return srgb01ToLinear(r / 255.f, g / 255.f, b / 255.f, scale);
}
inline Vec3 hexColor(uint32_t rgb, float scale = 1.f) {
  return srgb01ToLinear(((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, scale);
}

// ---------------------------------------------------------------- linear -> sRGB (CPU textures)
inline float srgbEncode(float v) {
  v = saturate(v);
  return v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.f / 2.4f) - 0.055f;
}
inline Vec3 linearToSrgb(Vec3 c) { return Vec3(srgbEncode(c.x), srgbEncode(c.y), srgbEncode(c.z)); }

// ---------------------------------------------------------------- HSV / HSL (hue in degrees)
inline Vec3 hsv(float hueDeg, float sat, float val, float scale = 1.f) {
  float h = std::fmod(std::fmod(hueDeg, 360.f) + 360.f, 360.f) / 60.f;
  float c = val * sat, x = c * (1.f - std::abs(std::fmod(h, 2.f) - 1.f)), m = val - c;
  float r = 0, g = 0, b = 0;
  switch ((int)h) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
  }
  return srgb01ToLinear(r + m, g + m, b + m, scale);
}
inline Vec3 hsl(float hueDeg, float sat, float light, float scale = 1.f) {
  float h = std::fmod(std::fmod(hueDeg, 360.f) + 360.f, 360.f) / 60.f;
  float c = (1.f - std::abs(2.f * light - 1.f)) * sat;
  float x = c * (1.f - std::abs(std::fmod(h, 2.f) - 1.f)), m = light - c * 0.5f;
  float r = 0, g = 0, b = 0;
  switch ((int)h) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
  }
  return srgb01ToLinear(r + m, g + m, b + m, scale);
}

// ---------------------------------------------------------------- blackbody colour temperature
inline Vec3 kelvin(float k, float scale = 1.f) {
  float t = clampf(k, 1000.f, 40000.f) / 100.f;
  float r, g, b;
  if (t <= 66.f) {
    r = 255.f;
    g = 99.4708025861f * std::log(t) - 161.1195681661f;
    b = t <= 19.f ? 0.f : 138.5177312231f * std::log(t - 10.f) - 305.0447927307f;
  } else {
    r = 329.698727446f * std::pow(t - 60.f, -0.1332047592f);
    g = 288.1221695283f * std::pow(t - 60.f, -0.0755148492f);
    b = 255.f;
  }
  return srgb01ToLinear(saturate(r / 255.f), saturate(g / 255.f), saturate(b / 255.f), scale);
}

// ---------------------------------------------------------------- gradients / ramps
struct ColorStop {
  float t;
  Vec3 color; // linear
};
inline Vec3 mixColor(Vec3 a, Vec3 b, float t) { return a + (b - a) * saturate(t); }

// Piecewise-linear ramp over any number of stops. wrap = true makes the ramp loop (t mod 1).
inline Vec3 ramp(const std::vector<ColorStop>& stops, float t, bool wrap = false) {
  if (stops.empty()) return Vec3(1, 1, 1);
  if (wrap) t = t - std::floor(t);
  else t = saturate(t);
  if (t <= stops.front().t) return stops.front().color;
  if (t >= stops.back().t) return stops.back().color;
  for (size_t i = 1; i < stops.size(); ++i) {
    if (t <= stops[i].t) {
      float span = stops[i].t - stops[i - 1].t;
      float f = span > 1e-8f ? (t - stops[i - 1].t) / span : 0.f;
      return mixColor(stops[i - 1].color, stops[i].color, f);
    }
  }
  return stops.back().color;
}

// Evenly spaced stops from any list of colours -> ready for ramp().
inline std::vector<ColorStop> makePalette(std::initializer_list<Vec3> colors) {
  std::vector<ColorStop> s;
  int n = (int)colors.size();
  int i = 0;
  for (Vec3 c : colors) s.push_back({n > 1 ? (float)i / (float)(n - 1) : 0.f, c}), ++i;
  return s;
}
// Full hue circle as a wrapping ramp; stops+1 entries so t=0 and t=1 close the loop.
inline std::vector<ColorStop> spectrumRamp(float sat = 0.88f, float val = 0.97f, int stops = 13,
                                           float hueOffset = 0.f) {
  std::vector<ColorStop> s;
  for (int i = 0; i <= stops; ++i) {
    float t = (float)i / (float)stops;
    s.push_back({t, hsv(hueOffset + t * 360.f, sat, val)});
  }
  return s;
}

} // namespace loom::gfx
