// Loom Engine — GPU-accelerated 2D vector canvas (SSAA), the UI building block.
#pragma once
#include "core.h"
#include "font.h"
#include "glutil.h"
#include <vector>

namespace loom {

enum TextAlign { ALIGN_LEFT = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2 };

class Canvas {
 public:
  Canvas() = default;
  ~Canvas();

  // Logical size w*h, rendered internally at w*scale x h*scale.
  void begin(int w, int h, float scale = 2.0f);
  GLuint finish(); // generates mips, unbinds FBO, returns colour texture
  bool readPixels(std::vector<uint8_t>& rgba, bool flipY = true);
  GLuint texture() const { return fbo_.color; }
  int width() const { return width_; }
  int height() const { return height_; }
  float scale() const { return scale_; }
  int fbo_w() const { return fbo_.w; }
  int fbo_h() const { return fbo_.h; }

  void rect(float x, float y, float w, float h, float radius, Color fill);
  void rectGradient(float x, float y, float w, float h, float radius, Color top, Color bottom);
  void rectStroke(float x, float y, float w, float h, float radius, Color stroke, float strokeW);
  void circle(float cx, float cy, float r, Color fill);
  void polygon(const std::vector<Vec2>& pts, Color fill);
  void ring(float cx, float cy, float r, float strokeW, Color stroke);
  void line(float x1, float y1, float x2, float y2, float width, Color c);
  void polyline(const std::vector<Vec2>& pts, float width, Color c);
  void text(Font* font, const std::string& utf8, float x, float baseline, float px, Color color,
            int align = ALIGN_LEFT, float letterSpacing = 0.f, float lineHeight = 1.28f);
  void textGlow(Font* font, const std::string& utf8, float x, float baseline, float px,
                Color color, Color glow, int align = ALIGN_LEFT, float letterSpacing = 0.f,
                float lineHeight = 1.28f);
  float measure(Font* font, const std::string& utf8, float px, float letterSpacing = 0.f) {
    return measureText(font, utf8, px, letterSpacing, scale_);
  }
  float measureLines(Font* font, const std::string& s, float px, float tracking, float lh) {
    float best = 0;
    size_t pos = 0;
    while (pos <= s.size()) {
      size_t nl = s.find('\n', pos);
      std::string line = s.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
      best = std::max(best, measure(font, line, px, tracking));
      if (nl == std::string::npos) break;
      pos = nl + 1;
    }
    return best;
  }

  void pushTransform(const Mat3& m) { xformStack_.push_back(xform_); xform_ = xform_ * m; }
  void popTransform() { if (!xformStack_.empty()) { xform_ = xformStack_.back(); xformStack_.pop_back(); } }
  void pushClip(float x, float y, float w, float h);
  void popClip();
  void setAlpha(float a) { alpha_ = a; }
  float alpha() const { return alpha_; }

 private:
  struct Vertex { float x, y, u, v, r, g, b, a; };
  struct RectI { float x, y, w, h; };
  void initGL();
  void createTarget(int w, int h);
  void useTexture(GLuint tex);
  void flush();
  void applyClip();
  void emitVert(float x, float y, GLuint tex, float u = 0.5f, float v = 0.5f, Color c = Color());
  void emitQuad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Vec2 ua, Vec2 ub, Vec2 uc, Vec2 ud, Color col, GLuint tex);
  void roundRectPerimeter(float x, float y, float w, float h, float r, int seg, std::vector<Vec2>& out);
  GLuint whiteTex();

  Framebuffer fbo_;
  int width_ = 0, height_ = 0;
  float scale_ = 2.f;
  bool active_ = false;
  GLuint prog_ = 0, vao_ = 0, vbo_ = 0, white_ = 0;
  GLint uRes_ = -1, uTex_ = -1;
  std::vector<Vertex> verts_;
  GLuint curTex_ = 0;
  Mat3 xform_;
  std::vector<Mat3> xformStack_;
  float alpha_ = 1.f;
  std::vector<RectI> clips_;
};

} // namespace loom
