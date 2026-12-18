#include "canvas.h"
#include <cstdio>

namespace loom {

static const char* kCanvasVS = R"(#version 300 es
layout(location=0) in vec2 a_pos;
layout(location=1) in vec2 a_uv;
layout(location=2) in vec4 a_color;
uniform vec2 u_res;
out vec2 v_uv;
out vec4 v_color;
void main(){
  vec2 ndc = vec2(a_pos.x / u_res.x * 2.0 - 1.0, 1.0 - a_pos.y / u_res.y * 2.0);
  gl_Position = vec4(ndc, 0.0, 1.0);
  v_uv = a_uv;
  v_color = a_color;
}
)";

static const char* kCanvasFS = R"(#version 300 es
precision mediump float;
uniform sampler2D u_tex;
in vec2 v_uv;
in vec4 v_color;
out vec4 outColor;
void main(){
  outColor = texture(u_tex, v_uv) * v_color;
}
)";

Canvas::~Canvas() {
  fbo_.destroy();
  if (prog_) glDeleteProgram(prog_);
  if (vbo_) glDeleteBuffers(1, &vbo_);
  if (vao_) glDeleteVertexArrays(1, &vao_);
  if (white_) glDeleteTextures(1, &white_);
}

void Canvas::initGL() {
  if (prog_) return;
  prog_ = makeProgram(kCanvasVS, kCanvasFS, "canvas");
  uRes_ = glGetUniformLocation(prog_, "u_res");
  uTex_ = glGetUniformLocation(prog_, "u_tex");
  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));
  glBindVertexArray(0);
}

GLuint Canvas::whiteTex() {
  if (white_) return white_;
  uint8_t px[4] = {255, 255, 255, 255};
  white_ = createTexture2D(1, 1, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px);
  return white_;
}

void Canvas::createTarget(int w, int h) {
  fbo_.destroy();
  int fw = std::max(1, (int)std::lround(w * scale_));
  int fh = std::max(1, (int)std::lround(h * scale_));
  if (!fbo_.create(fw, fh, false, false, true)) {
    std::fprintf(stderr, "[canvas] failed to create %dx%d target\n", fw, fh);
  }
  glBindTexture(GL_TEXTURE_2D, fbo_.color);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
#ifdef GL_TEXTURE_MAX_ANISOTROPY_EXT
  GLfloat maxAniso = 1.f;
  glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
  if (maxAniso > 1.f) glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
#endif
  glBindTexture(GL_TEXTURE_2D, 0);
}

void Canvas::begin(int w, int h, float scale) {
  initGL();
  width_ = w;
  height_ = h;
  scale_ = scale;
  int fw = std::max(1, (int)std::lround(w * scale));
  int fh = std::max(1, (int)std::lround(h * scale));
  if (fbo_.w != fw || fbo_.h != fh) createTarget(w, h);
  fbo_.bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_SCISSOR_TEST);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
  verts_.clear();
  verts_.reserve(65536);
  xformStack_.clear();
  clips_.clear();
  xform_ = Mat3::scale(scale_, scale_);
  alpha_ = 1.f;
  curTex_ = 0;
  active_ = true;
}

void Canvas::useTexture(GLuint tex) {
  if (curTex_ == tex) return;
  flush();
  curTex_ = tex;
}

void Canvas::emitVert(float x, float y, GLuint tex, float u, float v, Color c) {
  if (!active_) return;
  useTexture(tex);
  Vec2 p = xform_.apply({x, y});
  Vertex vv;
  vv.x = p.x; vv.y = p.y;
  vv.u = u; vv.v = v;
  vv.r = c.r; vv.g = c.g; vv.b = c.b; vv.a = c.a * alpha_;
  verts_.push_back(vv);
}

void Canvas::emitQuad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Vec2 ua, Vec2 ub, Vec2 uc, Vec2 ud,
                      Color col, GLuint tex) {
  if (!active_) return;
  useTexture(tex);
  Vec2 pa = xform_.apply(a), pb = xform_.apply(b), pc = xform_.apply(c), pd = xform_.apply(d);
  Vertex vv;
  auto push = [&](Vec2 p, Vec2 uv) {
    vv.x = p.x; vv.y = p.y; vv.u = uv.x; vv.v = uv.y;
    vv.r = col.r; vv.g = col.g; vv.b = col.b; vv.a = col.a * alpha_;
    verts_.push_back(vv);
  };
  push(pa, ua); push(pb, ub); push(pc, uc);
  push(pa, ua); push(pc, uc); push(pd, ud);
}

void Canvas::flush() {
  if (verts_.empty()) {
    curTex_ = 0;
    return;
  }
  GLuint tex = curTex_ ? curTex_ : whiteTex();
  glUseProgram(prog_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, verts_.size() * sizeof(Vertex), verts_.data(), GL_STREAM_DRAW);
  glBindTexture(GL_TEXTURE_2D, tex);
  glUniform2f(uRes_, (float)fbo_.w, (float)fbo_.h);
  glUniform1i(uTex_, 0);
  glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts_.size());
  glBindVertexArray(0);
  verts_.clear();
  curTex_ = 0;
}

void Canvas::applyClip() {
  flush();
  if (clips_.empty()) {
    glDisable(GL_SCISSOR_TEST);
    return;
  }
  const RectI& r = clips_.back();
  int x = (int)std::lround(r.x * scale_);
  int y = (int)std::lround((height_ - r.y - r.h) * scale_);
  int w = (int)std::lround(r.w * scale_);
  int h = (int)std::lround(r.h * scale_);
  x = std::max(0, x); y = std::max(0, y);
  w = std::max(0, std::min(fbo_.w - x, w));
  h = std::max(0, std::min(fbo_.h - y, h));
  glEnable(GL_SCISSOR_TEST);
  glScissor(x, y, w, h);
}

void Canvas::pushClip(float x, float y, float w, float h) {
  RectI r{x, y, w, h};
  if (!clips_.empty()) {
    const RectI& p = clips_.back();
    float x0 = std::max(r.x, p.x), y0 = std::max(r.y, p.y);
    float x1 = std::min(r.x + r.w, p.x + p.w), y1 = std::min(r.y + r.h, p.y + p.h);
    r = {x0, y0, std::max(0.f, x1 - x0), std::max(0.f, y1 - y0)};
  }
  clips_.push_back(r);
  applyClip();
}
void Canvas::popClip() {
  if (!clips_.empty()) clips_.pop_back();
  applyClip();
}

bool Canvas::readPixels(std::vector<uint8_t>& rgba, bool flipY) {
  flush();
  if (!fbo_.fbo) return false;
  rgba.resize((size_t)fbo_.w * fbo_.h * 4);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo_.fbo);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, fbo_.w, fbo_.h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  if (flipY) {
    size_t row = (size_t)fbo_.w * 4;
    std::vector<uint8_t> tmp(row);
    for (int y = 0; y < fbo_.h / 2; ++y) {
      memcpy(tmp.data(), rgba.data() + (size_t)y * row, row);
      memcpy(rgba.data() + (size_t)y * row, rgba.data() + (size_t)(fbo_.h - 1 - y) * row, row);
      memcpy(rgba.data() + (size_t)(fbo_.h - 1 - y) * row, tmp.data(), row);
    }
  }
  return true;
}

GLuint Canvas::finish() {
  flush();
  glDisable(GL_SCISSOR_TEST);
  glBindTexture(GL_TEXTURE_2D, fbo_.color);
  glGenerateMipmap(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  active_ = false;
  return fbo_.color;
}

// ---------------------------------------------------------------- primitives
void Canvas::roundRectPerimeter(float x, float y, float w, float h, float r, int seg,
                                std::vector<Vec2>& out) {
  out.clear();
  r = std::max(0.f, std::min(r, std::min(w, h) * 0.5f));
  if (r <= 0.01f) {
    out.push_back({x, y});
    out.push_back({x + w, y});
    out.push_back({x + w, y + h});
    out.push_back({x, y + h});
    return;
  }
  auto arc = [&](float cx, float cy, float a0, float a1) {
    for (int i = 0; i <= seg; ++i) {
      float a = deg2rad(lerpf(a0, a1, (float)i / seg));
      out.push_back({cx + r * std::cos(a), cy + r * std::sin(a)});
    }
  };
  // Clockwise in screen space (y down).
  arc(x + w - r, y + r, -90, 0);
  arc(x + w - r, y + h - r, 0, 90);
  arc(x + r, y + h - r, 90, 180);
  arc(x + r, y + r, 180, 270);
}

void Canvas::rect(float x, float y, float w, float h, float radius, Color fill) {
  std::vector<Vec2> pts;
  int seg = radius > 24 ? 12 : 8;
  roundRectPerimeter(x, y, w, h, radius, seg, pts);
  if (pts.size() < 3) return;
  GLuint tex = whiteTex();
  useTexture(tex);
  Vec2 pc = xform_.apply({x + w * .5f, y + h * .5f});
  Vertex cv;
  cv.x = pc.x; cv.y = pc.y; cv.u = .5f; cv.v = .5f;
  cv.r = fill.r; cv.g = fill.g; cv.b = fill.b; cv.a = fill.a * alpha_;
  for (size_t i = 0; i < pts.size(); ++i) {
    Vec2 a = xform_.apply(pts[i]);
    Vec2 b = xform_.apply(pts[(i + 1) % pts.size()]);
    Vertex va = cv, vb = cv;
    va.x = a.x; va.y = a.y;
    vb.x = b.x; vb.y = b.y;
    verts_.push_back(cv);
    verts_.push_back(va);
    verts_.push_back(vb);
  }
}

void Canvas::rectGradient(float x, float y, float w, float h, float radius, Color top,
                          Color bottom) {
  std::vector<Vec2> pts;
  int seg = radius > 24 ? 12 : 8;
  roundRectPerimeter(x, y, w, h, radius, seg, pts);
  if (pts.size() < 3) return;
  GLuint tex = whiteTex();
  useTexture(tex);
  GLuint t = whiteTex();
  auto colAt = [&](float py) {
    float t2 = h > 0 ? saturate((py - y) / h) : 0;
    return mix(top, bottom, t2);
  };
  Vec2 center{x + w * .5f, y + h * .5f};
  Color cc = colAt(center.y);
  Vec2 pc = xform_.apply(center);
  Vertex cv;
  cv.x = pc.x; cv.y = pc.y; cv.u = .5f; cv.v = .5f;
  cv.r = cc.r; cv.g = cc.g; cv.b = cc.b; cv.a = cc.a * alpha_;
  for (size_t i = 0; i < pts.size(); ++i) {
    Vec2 a = pts[i], b = pts[(i + 1) % pts.size()];
    Vec2 pa = xform_.apply(a), pb = xform_.apply(b);
    Color ca = colAt(a.y), cb = colAt(b.y);
    Vertex va; va.x = pa.x; va.y = pa.y; va.u = .5f; va.v = .5f;
    va.r = ca.r; va.g = ca.g; va.b = ca.b; va.a = ca.a * alpha_;
    Vertex vb; vb.x = pb.x; vb.y = pb.y; vb.u = .5f; vb.v = .5f;
    vb.r = cb.r; vb.g = cb.g; vb.b = cb.b; vb.a = cb.a * alpha_;
    verts_.push_back(cv);
    verts_.push_back(va);
    verts_.push_back(vb);
  }
  (void)t; (void)tex;
}

void Canvas::rectStroke(float x, float y, float w, float h, float radius, Color stroke,
                        float strokeW) {
  if (strokeW <= 0) return;
  std::vector<Vec2> outer, inner;
  int seg = radius > 24 ? 12 : 8;
  roundRectPerimeter(x, y, w, h, radius, seg, outer);
  float r2 = std::max(0.f, radius - strokeW);
  roundRectPerimeter(x + strokeW, y + strokeW, std::max(0.f, w - 2 * strokeW),
                     std::max(0.f, h - 2 * strokeW), r2, seg, inner);
  if (outer.size() != inner.size()) return;
  size_t n = outer.size();
  GLuint tex = whiteTex();
  useTexture(tex);
  Vertex vv;
  vv.u = .5f; vv.v = .5f;
  vv.r = stroke.r; vv.g = stroke.g; vv.b = stroke.b; vv.a = stroke.a * alpha_;
  auto push = [&](Vec2 p) {
    Vec2 q = xform_.apply(p);
    vv.x = q.x; vv.y = q.y;
    verts_.push_back(vv);
  };
  for (size_t i = 0; i < n; ++i) {
    size_t j = (i + 1) % n;
    push(outer[i]); push(outer[j]); push(inner[j]);
    push(outer[i]); push(inner[j]); push(inner[i]);
  }
}

void Canvas::polygon(const std::vector<Vec2>& pts, Color fill) {
  if (pts.size() < 3) return;
  GLuint tex = whiteTex();
  useTexture(tex);
  Vertex vv;
  vv.u = .5f; vv.v = .5f;
  vv.r = fill.r; vv.g = fill.g; vv.b = fill.b; vv.a = fill.a * alpha_;
  auto push = [&](Vec2 p) {
    Vec2 q = xform_.apply(p);
    vv.x = q.x; vv.y = q.y;
    verts_.push_back(vv);
  };
  for (size_t i = 1; i + 1 < pts.size(); ++i) {
    push(pts[0]); push(pts[i]); push(pts[i + 1]);
  }
}

void Canvas::circle(float cx, float cy, float r, Color fill) {
  int seg = std::max(16, (int)(r * 1.2f));
  seg = std::min(seg, 96);
  GLuint tex = whiteTex();
  useTexture(tex);
  Vertex cv;
  Vec2 pc = xform_.apply({cx, cy});
  cv.x = pc.x; cv.y = pc.y; cv.u = .5f; cv.v = .5f;
  cv.r = fill.r; cv.g = fill.g; cv.b = fill.b; cv.a = fill.a * alpha_;
  for (int i = 0; i < seg; ++i) {
    float a0 = TAU * i / seg, a1 = TAU * (i + 1) / seg;
    Vec2 p0 = xform_.apply({cx + r * std::cos(a0), cy + r * std::sin(a0)});
    Vec2 p1 = xform_.apply({cx + r * std::cos(a1), cy + r * std::sin(a1)});
    Vertex v0 = cv, v1 = cv;
    v0.x = p0.x; v0.y = p0.y; v1.x = p1.x; v1.y = p1.y;
    verts_.push_back(cv); verts_.push_back(v0); verts_.push_back(v1);
  }
}

void Canvas::ring(float cx, float cy, float r, float strokeW, Color stroke) {
  int seg = std::max(24, (int)(r * 1.4f));
  seg = std::min(seg, 128);
  GLuint tex = whiteTex();
  useTexture(tex);
  Vertex vv;
  vv.u = .5f; vv.v = .5f;
  vv.r = stroke.r; vv.g = stroke.g; vv.b = stroke.b; vv.a = stroke.a * alpha_;
  float ri = std::max(0.f, r - strokeW);
  for (int i = 0; i < seg; ++i) {
    float a0 = TAU * i / seg, a1 = TAU * (i + 1) / seg;
    Vec2 o0 = xform_.apply({cx + r * std::cos(a0), cy + r * std::sin(a0)});
    Vec2 o1 = xform_.apply({cx + r * std::cos(a1), cy + r * std::sin(a1)});
    Vec2 i0 = xform_.apply({cx + ri * std::cos(a0), cy + ri * std::sin(a0)});
    Vec2 i1 = xform_.apply({cx + ri * std::cos(a1), cy + ri * std::sin(a1)});
    Vertex a = vv, b = vv, c = vv, d = vv;
    a.x = o0.x; a.y = o0.y; b.x = o1.x; b.y = o1.y;
    c.x = i1.x; c.y = i1.y; d.x = i0.x; d.y = i0.y;
    verts_.push_back(a); verts_.push_back(b); verts_.push_back(c);
    verts_.push_back(a); verts_.push_back(c); verts_.push_back(d);
  }
}

void Canvas::line(float x1, float y1, float x2, float y2, float width, Color c) {
  Vec2 d{x2 - x1, y2 - y1};
  float len = length(d);
  if (len < 0.001f) return;
  Vec2 n{-d.y / len * width * .5f, d.x / len * width * .5f};
  Vec2 p0{x1 + n.x, y1 + n.y}, p1{x2 + n.x, y2 + n.y};
  Vec2 p2{x2 - n.x, y2 - n.y}, p3{x1 - n.x, y1 - n.y};
  GLuint tex = whiteTex();
  useTexture(tex);
  Vec2 a = xform_.apply(p0), b = xform_.apply(p1), d2 = xform_.apply(p2), e = xform_.apply(p3);
  Vertex vv;
  vv.u = .5f; vv.v = .5f;
  vv.r = c.r; vv.g = c.g; vv.b = c.b; vv.a = c.a * alpha_;
  auto push = [&](Vec2 p) { vv.x = p.x; vv.y = p.y; verts_.push_back(vv); };
  push(a); push(b); push(d2);
  push(a); push(d2); push(e);
}

void Canvas::polyline(const std::vector<Vec2>& pts, float width, Color c) {
  for (size_t i = 0; i + 1 < pts.size(); ++i) {
    line(pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, width, c);
    if (i + 2 < pts.size()) circle(pts[i + 1].x, pts[i + 1].y, width * .5f, c);
  }
}

// ---------------------------------------------------------------- text
void Canvas::text(Font* font, const std::string& utf8, float x, float baseline, float px,
                  Color color, int align, float letterSpacing, float lineHeight) {
  if (!font) return;
  int q = Font::quantize((int)std::lround(px * scale_));
  float raster = (float)q / px; // exact raster scale for this text
  std::vector<GlyphRun> runs;
  float y = baseline;
  size_t pos = 0;
  while (pos <= utf8.size()) {
    size_t nl = utf8.find('\n', pos);
    std::string line = utf8.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
    float w = measureText(font, line, px, letterSpacing, raster);
    float x0 = x;
    if (align == ALIGN_CENTER) x0 -= w * .5f;
    else if (align == ALIGN_RIGHT) x0 -= w;
    runs.clear();
    layoutText(font, line, px, x0, y, letterSpacing, runs, raster);
    for (auto& r : runs) {
      Glyph* g = r.glyph;
      if (!g || g->w <= 0 || g->h <= 0) continue;
      float gl = r.x + g->bearingX / raster;
      float gt = y - g->bearingY / raster;
      float gw = g->w / raster;
      float gh = g->h / raster;
      emitQuad({gl, gt}, {gl + gw, gt}, {gl + gw, gt + gh}, {gl, gt + gh},
               {g->u0, g->v0}, {g->u1, g->v0}, {g->u1, g->v1}, {g->u0, g->v1}, color,
               g->texture ? g->texture : whiteTex());
    }
    if (nl == std::string::npos) break;
    pos = nl + 1;
    y += px * lineHeight;
  }
}

void Canvas::textGlow(Font* font, const std::string& utf8, float x, float baseline, float px,
                      Color color, Color glow, int align, float letterSpacing, float lineHeight) {
  float saved = alpha_;
  const Vec2 offsets[] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}, {-1.4f, -1.4f},
                          {1.4f, -1.4f}, {-1.4f, 1.4f}, {1.4f, 1.4f}};
  for (auto& o : offsets) {
    alpha_ = saved * 0.12f;
    Color g = glow;
    g.a = glow.a;
    text(font, utf8, x + o.x, baseline + o.y, px, g, align, letterSpacing, lineHeight);
  }
  alpha_ = saved * 0.35f;
  text(font, utf8, x, baseline, px, glow, align, letterSpacing, lineHeight);
  alpha_ = saved;
  text(font, utf8, x, baseline, px, color, align, letterSpacing, lineHeight);
}

} // namespace loom
