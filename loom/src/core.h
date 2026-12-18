// Loom Engine — core math, color and timing utilities.
// Single-header, dependency-free.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace loom {

constexpr float PI = 3.14159265358979323846f;
constexpr float TAU = 6.28318530717958647692f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float saturate(float v) { return clampf(v, 0.f, 1.f); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float fractf(float v) { return v - std::floor(v); }
inline float smoothstepf(float a, float b, float x) {
  float t = saturate((x - a) / (b - a));
  return t * t * (3.f - 2.f * t);
}
inline float smootherstepf(float a, float b, float x) {
  float t = saturate((x - a) / (b - a));
  return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
}
inline float deg2rad(float d) { return d * PI / 180.f; }

// ---------------------------------------------------------------- vectors
struct Vec2 {
  float x = 0, y = 0;
  Vec2() = default;
  Vec2(float x_, float y_) : x(x_), y(y_) {}
  Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
  Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
  Vec2 operator*(float s) const { return {x * s, y * s}; }
  Vec2 operator/(float s) const { return {x / s, y / s}; }
  Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
};
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float length(Vec2 v) { return std::sqrt(dot(v, v)); }

struct Vec3 {
  float x = 0, y = 0, z = 0;
  Vec3() = default;
  Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
  explicit Vec3(float s) : x(s), y(s), z(s) {}
  Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator-() const { return {-x, -y, -z}; }
  Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
  Vec3 operator*(Vec3 o) const { return {x * o.x, y * o.y, z * o.z}; }
  Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
  Vec3& operator+=(Vec3 o) { x += o.x; y += o.y; z += o.z; return *this; }
  Vec3& operator-=(Vec3 o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
  Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};
inline Vec3 operator*(float s, Vec3 v) { return v * s; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(Vec3 v) { return std::sqrt(dot(v, v)); }
inline Vec3 normalize(Vec3 v) {
  float l = length(v);
  return l > 1e-8f ? v / l : Vec3(0, 0, 0);
}
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }

struct Vec4 {
  float x = 0, y = 0, z = 0, w = 0;
  Vec4() = default;
  Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
  Vec4(Vec3 v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
};

// ---------------------------------------------------------------- color
struct Color {
  float r = 1, g = 1, b = 1, a = 1;
  Color() = default;
  Color(float r_, float g_, float b_, float a_ = 1.f) : r(r_), g(g_), b(b_), a(a_) {}
  static Color hex(uint32_t rgb, float alpha = 1.f) {
    return {((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, alpha};
  }
  static Color rgba(uint32_t rgba) { return hex(rgba >> 8, (rgba & 255) / 255.f); }
  static Color whiteC() { return {1, 1, 1, 1}; }
  static Color blackC() { return {0, 0, 0, 1}; }
  Color withA(float alpha) const { return {r, g, b, alpha}; }
  Color scaled(float s) const { return {r * s, g * s, b * s, a}; }
  Vec3 rgb() const { return {r, g, b}; }
};
inline Color mix(Color a, Color b, float t) {
  return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}
inline Color mul(Color a, Color b) { return {a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a}; }
inline Color srgbToLinear(Color c) {
  auto f = [](float v) {
    return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
  };
  return {f(c.r), f(c.g), f(c.b), c.a};
}

// ---------------------------------------------------------------- matrices (column major)
struct Mat4 {
  float m[16]; // column-major: m[col*4+row]
  Mat4() { identity(); }
  void identity() {
    std::memset(m, 0, sizeof(m));
    m[0] = m[5] = m[10] = m[15] = 1.f;
  }
  static Mat4 identityM() { return Mat4(); }
  static Mat4 translate(Vec3 t) {
    Mat4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r;
  }
  static Mat4 scale(Vec3 s) {
    Mat4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r;
  }
  static Mat4 rotateX(float deg) {
    Mat4 r; float c = std::cos(deg2rad(deg)), s = std::sin(deg2rad(deg));
    r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r;
  }
  static Mat4 rotateY(float deg) {
    Mat4 r; float c = std::cos(deg2rad(deg)), s = std::sin(deg2rad(deg));
    r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r;
  }
  static Mat4 rotateZ(float deg) {
    Mat4 r; float c = std::cos(deg2rad(deg)), s = std::sin(deg2rad(deg));
    r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r;
  }
  static Mat4 perspective(float fovYdeg, float aspect, float znear, float zfar) {
    Mat4 r; std::memset(r.m, 0, sizeof(r.m));
    float f = 1.f / std::tan(deg2rad(fovYdeg) * 0.5f);
    r.m[0] = f / aspect; r.m[5] = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.f;
    r.m[14] = (2.f * zfar * znear) / (znear - zfar);
    return r;
  }
  static Mat4 ortho(float l, float r_, float b, float t, float n, float f) {
    Mat4 r; std::memset(r.m, 0, sizeof(r.m));
    r.m[0] = 2.f / (r_ - l); r.m[5] = 2.f / (t - b); r.m[10] = -2.f / (f - n);
    r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
    r.m[15] = 1.f;
    return r;
  }
  static Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    Mat4 r;
    r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
    r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -dot(s, eye); r.m[13] = -dot(u, eye); r.m[14] = dot(f, eye);
    return r;
  }
  static Mat4 trs(Vec3 pos, Vec3 rotDeg, Vec3 scale_) {
    return translate(pos) * rotateZ(rotDeg.z) * rotateY(rotDeg.y) * rotateX(rotDeg.x) * scale(scale_);
  }
  Mat4 operator*(const Mat4& b) const {
    Mat4 r;
    for (int c = 0; c < 4; ++c)
      for (int row = 0; row < 4; ++row) {
        float v = 0;
        for (int k = 0; k < 4; ++k) v += m[k * 4 + row] * b.m[c * 4 + k];
        r.m[c * 4 + row] = v;
      }
    return r;
  }
  Vec4 operator*(const Vec4& v) const {
    return {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * v.w,
            m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * v.w,
            m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * v.w,
            m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * v.w};
  }
  Vec3 point(Vec3 p) const {
    Vec4 r = (*this) * Vec4(p, 1.f);
    return {r.x / r.w, r.y / r.w, r.z / r.w};
  }
  Vec3 dir(Vec3 p) const {
    Vec4 r = (*this) * Vec4(p, 0.f);
    return {r.x, r.y, r.z};
  }
};

// 2D affine transform, column vector convention.
struct Mat3 {
  float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; // [a c e; b d f; 0 0 1]
  static Mat3 translate(float x, float y) {
    Mat3 r; r.m[6] = x; r.m[7] = y; return r;
  }
  static Mat3 scale(float x, float y) {
    Mat3 r; r.m[0] = x; r.m[4] = y; return r;
  }
  static Mat3 rotate(float deg) {
    Mat3 r; float c = std::cos(deg2rad(deg)), s = std::sin(deg2rad(deg));
    r.m[0] = c; r.m[1] = s; r.m[3] = -s; r.m[4] = c; return r;
  }
  static Mat3 shear(float k) { Mat3 r; r.m[3] = k; return r; }
  Mat3 operator*(const Mat3& b) const {
    Mat3 r;
    r.m[0] = m[0] * b.m[0] + m[3] * b.m[1];
    r.m[1] = m[1] * b.m[0] + m[4] * b.m[1];
    r.m[2] = 0;
    r.m[3] = m[0] * b.m[3] + m[3] * b.m[4];
    r.m[4] = m[1] * b.m[3] + m[4] * b.m[4];
    r.m[5] = 0;
    r.m[6] = m[0] * b.m[6] + m[3] * b.m[7] + m[6];
    r.m[7] = m[1] * b.m[6] + m[4] * b.m[7] + m[7];
    r.m[8] = 1;
    return r;
  }
  Vec2 apply(Vec2 p) const { return {m[0] * p.x + m[3] * p.y + m[6], m[1] * p.x + m[4] * p.y + m[7]}; }
};

// ---------------------------------------------------------------- easing / animation
namespace ease {
inline float linear(float t) { return t; }
inline float inQuad(float t) { return t * t; }
inline float outQuad(float t) { return 1 - (1 - t) * (1 - t); }
inline float inOutQuad(float t) { return t < .5f ? 2 * t * t : 1 - std::pow(-2 * t + 2, 2) / 2; }
inline float outCubic(float t) { return 1 - std::pow(1 - t, 3); }
inline float inCubic(float t) { return t * t * t; }
inline float inOutCubic(float t) { return t < .5f ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3) / 2; }
inline float outQuart(float t) { return 1 - std::pow(1 - t, 4); }
inline float outExpo(float t) { return t >= 1 ? 1 : 1 - std::pow(2, -10 * t); }
inline float inExpo(float t) { return t <= 0 ? 0 : std::pow(2, 10 * t - 10); }
inline float inOutExpo(float t) {
  if (t <= 0) return 0; if (t >= 1) return 1;
  return t < .5f ? std::pow(2, 20 * t - 10) / 2 : (2 - std::pow(2, -20 * t + 10)) / 2;
}
inline float outBack(float t) {
  const float c1 = 1.70158f, c3 = c1 + 1;
  return 1 + c3 * std::pow(t - 1, 3) + c1 * std::pow(t - 1, 2);
}
inline float outElastic(float t) {
  if (t <= 0) return 0; if (t >= 1) return 1;
  return std::pow(2, -10 * t) * std::sin((t * 10 - .75f) * (TAU / 3.f)) + 1;
}
inline float outCirc(float t) { return std::sqrt(1 - std::pow(t - 1, 2)); }
inline float inOutSine(float t) { return -(std::cos(PI * t) - 1) / 2; }
} // namespace ease

// Clamped linear progress between two times.
inline float span(double t, double a, double b) {
  if (b <= a) return t >= b ? 1.f : 0.f;
  return saturate((float)((t - a) / (b - a)));
}
// Eased window: fade in [a, a+in], hold, fade out [b-out, b].
inline float window(double t, double a, double b, double in = .3, double out = .3) {
  float x = span(t, a, b);
  float i = in <= 0 ? 1.f : span(t, a, a + in);
  float o = out <= 0 ? 1.f : 1.f - span(t, b - out, b);
  return std::min(i, o) * (1.f - std::pow(1.f - x, 0.f)); // window shape only
}
inline float fadeWindow(double t, double a, double b, double inT, double outT) {
  float i = inT <= 0 ? (t >= a ? 1.f : 0.f) : span(t, a, a + inT);
  float o = outT <= 0 ? (t < b ? 1.f : 0.f) : 1.f - span(t, b - outT, b);
  return std::min(i, o);
}

// Keyframe track with smooth (Catmull-Rom-style) interpolation.
template <typename T>
struct Track {
  struct Key { double t; T v; };
  std::vector<Key> keys;
  Track& add(double t, T v) {
    keys.push_back({t, v});
    std::sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.t < b.t; });
    return *this;
  }
  T at(double t) const {
    if (keys.empty()) return T();
    if (t <= keys.front().t) return keys.front().v;
    if (t >= keys.back().t) return keys.back().v;
    size_t i = 1;
    while (i < keys.size() && keys[i].t < t) ++i;
    const Key& k0 = keys[i - 1];
    const Key& k1 = keys[i];
    float u = (float)((t - k0.t) / (k1.t - k0.t));
    u = ease::inOutCubic(u);
    return lerp(k0.v, k1.v, u);
  }
};

template <>
inline float Track<float>::at(double t) const {
  if (keys.empty()) return 0.f;
  if (t <= keys.front().t) return keys.front().v;
  if (t >= keys.back().t) return keys.back().v;
  size_t i = 1;
  while (i < keys.size() && keys[i].t < t) ++i;
  const Key& k0 = keys[i - 1];
  const Key& k1 = keys[i];
  float u = ease::inOutCubic((float)((t - k0.t) / (k1.t - k0.t)));
  return lerpf(k0.v, k1.v, u);
}

// ---------------------------------------------------------------- misc
inline float hash11(float p) {
  p = fractf(p * .1031f);
  p *= p + 33.33f;
  p *= p + p;
  return fractf(p);
}
inline float hash21(Vec2 p) {
  Vec2 q = {p.x * 127.1f, p.y * 311.7f};
  return fractf(std::sin(dot(q, Vec2(12.9898f, 78.233f))) * 43758.5453f);
}
inline uint32_t utf8Decode(const char*& s) {
  const unsigned char* p = (const unsigned char*)s;
  uint32_t cp;
  int len = 1;
  if (p[0] < 0x80) { cp = p[0]; }
  else if ((p[0] & 0xE0) == 0xC0) { cp = p[0] & 0x1F; len = 2; }
  else if ((p[0] & 0xF0) == 0xE0) { cp = p[0] & 0x0F; len = 3; }
  else if ((p[0] & 0xF8) == 0xF0) { cp = p[0] & 0x07; len = 4; }
  else { s += 1; return '?'; }
  for (int i = 1; i < len; ++i) {
    if (!p[i]) { s += i; return '?'; }
    cp = (cp << 6) | (p[i] & 0x3F);
  }
  s += len;
  return cp;
}
inline std::string utf8Encode(uint32_t cp) {
  std::string out;
  if (cp < 0x80) out.push_back((char)cp);
  else if (cp < 0x800) { out.push_back((char)(0xC0 | (cp >> 6))); out.push_back((char)(0x80 | (cp & 0x3F))); }
  else if (cp < 0x10000) {
    out.push_back((char)(0xE0 | (cp >> 12)));
    out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back((char)(0x80 | (cp & 0x3F)));
  } else {
    out.push_back((char)(0xF0 | (cp >> 18)));
    out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back((char)(0x80 | (cp & 0x3F)));
  }
  return out;
}
inline Vec2 rot2(Vec2 p, float deg) {
  float c = std::cos(deg2rad(deg)), s = std::sin(deg2rad(deg));
  return {c * p.x - s * p.y, s * p.x + c * p.y};
}

} // namespace loom
