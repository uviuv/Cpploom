// Loom Engine — 2.5D/3D compositor and film-style post processing.
#pragma once
#include "glutil.h"
#include "meshgen.h"
#include <vector>

namespace loom {

struct CameraState {
  Vec3 pos{0, 0, 3.2f};
  Vec3 target{0, 0, 0};
  Vec3 up{0, 1, 0};
  float fov = 32.f;
  float roll = 0.f;
  float nearZ = 0.05f;
  float farZ = 60.f;
  Mat4 view() const;
  Mat4 proj(float aspect, float jitterX = 0, float jitterY = 0) const;
};

struct BackgroundStyle {
  Color deep = Color::hex(0x030204);
  Color mid = Color::hex(0x3A0407);
  Color accent = Color::hex(0xFF3B1E);
  float intensity = 1.f;
  float speed = 1.f;
  float warp = 1.f;
  float seed = 0.f;
  float streaks = 0.5f;
  float glow = 0.5f;
};

struct PanelDraw {
  GLuint texture = 0;
  Vec2 size{1.2f, 0.8f}; // world units
  Vec3 pos{0, 0, 0};
  Vec3 rot{0, 0, 0}; // degrees
  float opacity = 1.f;
  float shadow = 0.55f;
  float radius = 0.035f; // shadow corner radius in world units
  float corner = 0.f;    // optional rounded-mask in UV units (0 = texture alpha only)
  Color tint{1, 1, 1, 1};
};

struct MeshDraw {
  int mesh = 0;
  Mat4 model;
  Color base = Color::hex(0xFF5A1F);
  Color accent = Color::hex(0xFFB36B);
  float metallic = 1.f;
  float roughness = 0.28f;
  float iridescence = 0.6f;
  float emissive = 0.05f;
};

struct RectDraw {
  Vec3 pos, rot;
  Vec2 size{0.1f, 0.1f};
  Color color{1, 0.5f, 0.2f, 1};
  float radius = 0.01f;
  bool additive = false;
  bool billboard = false;
};

struct GlowDraw {
  Vec3 pos;
  Vec2 size{0.5f, 0.5f};
  Color color{1, 0.3f, 0.1f, 0.4f};
  float falloff = 2.5f;
};

struct DustParticle {
  Vec3 pos;
  float size = 0.01f;
  Color color{1, 0.6f, 0.3f, 0.4f};
};

struct SceneFrame {
  CameraState camera;
  BackgroundStyle bg;
  std::vector<PanelDraw> panels;
  std::vector<MeshDraw> meshes;
  std::vector<RectDraw> rects;
  std::vector<GlowDraw> glows;
  std::vector<DustParticle> dust;

  bool dof = true;
  float focus = 3.2f;
  float dofStrength = 0.55f;
  float maxCoC = 6.f;
  float exposure = 1.f;
  float bloom = 0.55f;
  float bloomThreshold = 0.9f;
  float vignette = 0.35f;
  float grain = 0.012f;
  float chroma = 0.0012f;
};

// Project a world point to screen pixels (y down).
Vec2 projectPoint(const CameraState& cam, Vec3 world, float aspect, int width, int height);

class Renderer {
 public:
  bool init(int width, int height);
  void shutdown();
  int addMesh(MeshData&& mesh);
  void beginFrame();
  void subframe(const SceneFrame& scene, double time);
  void finishFrame(GLuint overlayTex, float overlayOpacity, std::vector<uint8_t>& outRGBA);
  int width() const { return width_; }
  int height() const { return height_; }

 private:
  struct TransparentItem {
    float distance;
    int kind; // 0 = panel, 1 = rect, 2 = glow, 3 = panel shadow
    int index;
  };
  void drawBackground(const SceneFrame& s);
  void drawMeshes(const SceneFrame& s, const Mat4& viewProj);
  void drawDust(const SceneFrame& s, const Mat4& view, const Mat4& viewProj);
  void drawTransparent(const SceneFrame& s, const Mat4& view, const Mat4& viewProj);
  void drawPanel(const PanelDraw& p, const Mat4& viewProj);
  void drawPanelShadow(const PanelDraw& p, const Mat4& viewProj);
  void drawRect(const RectDraw& r, const Mat4& viewProj, const Mat4& view);
  void drawGlow(const GlowDraw& g, const Mat4& viewProj, const Mat4& view);
  void blitTexture(GLuint tex, const Framebuffer& target, GLuint program, float scale = 1.f);
  void runBloom(GLuint sourceTex);
  void composite(GLuint sceneTex, GLuint overlayTex, float overlayOpacity, float time);

  int width_ = 0, height_ = 0;
  int samples_ = 0;
  float aspect_ = 1.f;
  SceneFrame last_;
  CameraState lastCamera_;
  double frameTime_ = 0;

  // programs
  GLuint bgProg_ = 0, panelProg_ = 0, shadowProg_ = 0, meshProg_ = 0, rectProg_ = 0,
         glowProg_ = 0, dustProg_ = 0, accumProg_ = 0, resolveProg_ = 0, brightProg_ = 0,
         downProg_ = 0, blurProg_ = 0, dofProg_ = 0, compositeProg_ = 0;
  ScreenPass screen_;
  QuadMesh quad_;
  GLuint emptyVao_ = 0;
  GLuint dustVao_ = 0, dustVbo_ = 0;
  std::vector<MeshData> meshes_;
  Framebuffer scene_, accum_, dof_, final_;
  Framebuffer bloom_[3][2]; // [level][pingpong]
  std::vector<uint8_t> readback_;
};

} // namespace loom
