// Loom GFX — scene description: PBR materials, camera, lights, node hierarchy.
#pragma once
#include "../src/core.h"
#include "color.h"
#include "geometry.h"
#include "texture.h"
#include <memory>
#include <string>
#include <vector>

namespace loom::gfx {

// Backwards-compatible aliases into color.h (hex / sRGB 0..1 / HSV -> linear RGB).
inline Vec3 linearFromHex(uint32_t rgb, float scale = 1.f) { return hexColor(rgb, scale); }
inline Vec3 linearFromRgb(float r, float g, float b, float scale = 1.f) { return srgb01ToLinear(r, g, b, scale); }
inline Vec3 hsvToLinear(float hueDeg, float sat, float val, float scale = 1.f) { return hsv(hueDeg, sat, val, scale); }

struct Material {
  Vec3 baseColor{0.8f, 0.8f, 0.8f}; // linear
  float metalness = 0.f;
  float roughness = 0.5f;
  Vec3 emissive{0, 0, 0};
  float emissiveIntensity = 1.f;
  int albedoMap = -1; // TextureId returned by Renderer::addTexture (-1 = none)
  int normalMap = -1;
  float normalScale = 1.f;
  Vec2 uvScale{1, 1}, uvOffset{0, 0};
  float opacity = 1.f;
};

// Convenience constructor: sRGB hex colour + metalness + roughness.
inline Material pbr(uint32_t hex, float metalness = 0.f, float roughness = 0.5f) {
  Material m;
  m.baseColor = linearFromHex(hex);
  m.metalness = metalness;
  m.roughness = roughness;
  return m;
}

// PBR material from any linear RGB colour (mixColor / ramp / kelvin / hsl / hexColor ...).
inline Material pbrColor(Vec3 linear, float metalness = 0.f, float roughness = 0.5f) {
  Material m;
  m.baseColor = linear;
  m.metalness = metalness;
  m.roughness = roughness;
  return m;
}
// PBR material from any HSV colour (hue degrees, sat/val 0..1).
inline Material pbrHsv(float hueDeg, float sat, float val, float metalness = 0.f, float roughness = 0.5f) {
  return pbrColor(hsv(hueDeg, sat, val), metalness, roughness);
}

struct Camera {
  Vec3 pos{0, 0, 5}, target{0, 0, 0}, up{0, 1, 0};
  float fov = 35.f, nearZ = 0.05f, farZ = 200.f, roll = 0.f;
  Mat4 view() const;
  Mat4 proj(float aspect) const;
};

struct DirectionalLight {
  Vec3 toLight{0.4f, 0.7f, 0.5f}; // direction from the scene toward the light
  Vec3 color{1, 1, 1};            // linear
  float intensity = 1.f;
};

struct Node {
  std::string name;
  Vec3 position{0, 0, 0}, rotation{0, 0, 0}, scale{1, 1, 1}; // rotation in degrees (Z*Y*X, like Mat4::trs)
  int mesh = -1, material = -1;
  std::vector<std::unique_ptr<Node>> children;

  Node& add(const std::string& name = "");
  Node& add(const std::string& name, int mesh, int material);
  Node* find(const std::string& name);
  Mat4 local() const { return Mat4::trs(position, rotation, scale); }
};

struct Scene {
  Camera camera;
  std::vector<DirectionalLight> lights;
  std::vector<Material> materials; // referenced by Node::material
  Node root;
  float envIntensity = 1.f;
  float envRotation = 0.f; // degrees around +Y (rotates the studio environment)
  float exposure = 1.f;
  bool gradientBackground = false;
  Vec3 backgroundTop{0, 0, 0};
  Vec3 backgroundBottom{0, 0, 0};
};

} // namespace loom::gfx
