// Script-driven showcase: copy + template + a recording inside a 3D window.
#include "audio.h"
#include "engine_intro_ui.h"
#include "film.h"
#include "script.h"
#include "video_clip.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <unordered_map>

namespace loom {
namespace {
using namespace intro;

struct DemoState {
  Script script;
  std::unordered_map<const ScriptScene*, std::shared_ptr<VideoClip>> clips;
  GLuint chrome = 0;
  GLuint placeholder = 0;
  std::vector<GLuint> cards;
  int knot = 0;
  CameraState lastCamera;
};

static int sceneIndex(const Script& s, const ScriptScene* scn) {
  for (int i = 0; i < (int)s.scenes.size(); ++i)
    if (&s.scenes[i] == scn) return i;
  return 0;
}

struct Place {
  Vec2 size;
  Vec3 pos, rot;
};
static Place windowPlace(const ScriptScene& scn, double t, int idx) {
  float u = span(t, scn.start, scn.end);
  float dir = (idx % 2) ? 1.f : -1.f;
  return {{1.90f, 1.06875f},
          {0.035f * dir, -0.02f, 0.f},
          {2.f, -8.f + 2.2f * dir + 1.4f * u, 0.f}};
}

static const ScriptScene* findType(const Script& s, const char* type) {
  for (auto& x : s.scenes)
    if (x.type == type) return &x;
  return nullptr;
}

static Script fallbackScript() {
  Script s;
  s.id = "showcase";
  s.title = "Screen to Scene";
  s.duration = 18.0;
  s.video = "out/engine_intro_720p.mp4";
  s.scenes = {
      {.type = "title", .start = 0, .end = 3.4, .text = "把你的录屏",
       .text2 = "变成产品片。", .sub = "Turn any screen recording into a film."},
      {.type = "screen", .start = 3.4, .end = 11.2, .videoIn = 4.0,
       .caption = "自动运镜 · 3D 窗口 · 电影级运动模糊",
       .title = "一条时间轴，包住整个画面。"},
      {.type = "features", .start = 11.2, .end = 15.2, .title = "全部由代码生成",
       .sub = "Every frame, generated.",
       .items = {{"2D Canvas", "矢量 UI 与中文排版"},
                 {"3D Scene", "透视、材质、景深"},
                 {"Beat Sync", "120 BPM 节拍对齐"},
                 {"FFmpeg", "1080p60 一次输出"}}},
      {.type = "outro", .start = 15.2, .end = 18.0, .text = "LOOM",
       .sub = "SCREEN → SCENE", .tagline = "录屏，也可以有电影感。"},
  };
  return s;
}

static void drawChrome(Canvas& c, FontManager& f, const Script& s) {
  float W = 1280, H = 720;
  c.rect(0, 0, W, 66, 0, Color::hex(0x0C0C10, 0.985f));
  c.rectGradient(0, 0, W, 62, 0, Color::hex(0x23232A), Color::hex(0x0E0E12));
  c.circle(30, 31, 6.5f, Color::hex(0xFF5F57));
  c.circle(52, 31, 6.5f, Color::hex(0xFEBC2E));
  c.circle(74, 31, 6.5f, Color::hex(0x28C840));
  c.text(f.sans(600), "SCREEN → SCENE  /  screen_recording.mp4", 100, 38, 17,
         Color(1, 1, 1, 0.72f), ALIGN_LEFT, 0.6f);
  c.rect(0, 66, W, 1.5f, 0, Color(1, 1, 1, 0.12f));
  c.rectStroke(0, 0, W, H, 28, Color(1, 1, 1, 0.24f), 3.f);

}

static void drawFeatureCard(Canvas& c, FontManager& f, int i,
                            const std::pair<std::string, std::string>& item) {
  float W = 620, H = 400;
  c.rect(0, 0, W, H, 28, Color::hex(0x202028));
  c.rectGradient(0, 0, W, H, 28, Color::hex(0x2A2A34), Color::hex(0x15151A));
  c.rectStroke(0, 0, W, H, 28, Color(1, 1, 1, 0.16f), 1.4f);
  char num[8];
  std::snprintf(num, sizeof(num), "0%d", i + 1);
  c.text(f.mono(500), num, 34, 58, 18, Color::hex(0xFFB070), ALIGN_LEFT, 2.f);
  c.rect(34, 82, 64, 2, 1, Color::hex(0xFF5A20));
  c.text(f.sans(650), item.first, 34, 182, 46, Color(1, 1, 1, 0.98f), ALIGN_LEFT, -0.5f);
  c.text(f.sans(400), item.second, 34, 238, 26, Color(1, 1, 1, 0.74f), ALIGN_LEFT, 0.5f);
  c.text(f.mono(400), "TEMPLATE", 34, 350, 11, Color(1, 1, 1, 0.28f), ALIGN_LEFT, 2.f);
  c.text(f.sans(900), num, W - 24, 370, 120, Color(1, 1, 1, 0.035f), ALIGN_RIGHT, -4.f);
}

static void style(SceneFrame& sc, Color deep, Color mid, Color accent, float intensity,
                  float speed, float t) {
  sc.bg.deep = deep; sc.bg.mid = mid; sc.bg.accent = accent;
  sc.bg.intensity = intensity; sc.bg.speed = speed;
  sc.bg.warp = 1.05f + 0.1f * std::sin((float)t * .13f);
  sc.bg.seed = 0.4f;
  sc.bg.streaks = 0.55f; sc.bg.glow = 0.6f;
}

static void addDust(SceneFrame& sc, double t, int n, Color tint) {
  for (int i = 0; i < n; ++i) {
    float fi = (float)i;
    DustParticle d;
    d.pos = {(hash11(fi * 1.7f + 3.f) - .5f) * 3.2f,
             (hash11(fi * 3.3f + 11.f) - .5f) * 1.6f,
             (hash11(fi * 5.1f + 7.f) - .5f) * 2.2f};
    d.pos.x += 0.03f * std::sin((float)t * .3f + fi);
    d.pos.y += 0.03f * std::sin((float)t * .25f + fi * 2.f);
    d.size = 0.004f + 0.011f * hash11(fi * 9.1f);
    d.color = Color(tint.r, tint.g, tint.b, 0.10f + 0.22f * hash11(fi * 4.7f));
    sc.dust.push_back(d);
  }
}

static void addGlow(SceneFrame& sc, Vec3 pos, Vec2 size, Color c, float falloff = 2.4f) {
  GlowDraw g; g.pos = pos; g.size = size; g.color = c; g.falloff = falloff;
  sc.glows.push_back(g);
}

static void addPanel(SceneFrame& sc, GLuint tex, Vec2 size, Vec3 pos, Vec3 rot,
                     float shadow, float corner = 0.f, float opacity = 1.f) {
  if (!tex) return;
  PanelDraw p;
  p.texture = tex; p.size = size; p.pos = pos; p.rot = rot;
  p.shadow = shadow; p.corner = corner; p.opacity = opacity; p.radius = 0.035f;
  sc.panels.push_back(p);
}

// ---------------------------------------------------------------- build
static void buildScene(SceneFrame& sc, Studio& s, DemoState& st, double t) {
  const ScriptScene* scn = st.script.at(t);
  if (!scn) return;
  CameraState cam;
  sc.dof = true; sc.dofStrength = 0.30f; sc.maxCoC = 5.f;
  sc.exposure = 1.10f; sc.bloom = 0.40f; sc.bloomThreshold = 0.95f;
  sc.vignette = 0.34f; sc.grain = 0.009f; sc.chroma = 0.0009f;

  if (scn->type == "title") {
    float u = span(t, scn->start, scn->end);
    float e = ease::inOutCubic(u);
    cam.pos = {lerpf(0.55f, 0.18f, e), lerpf(0.16f, 0.06f, e), lerpf(1.95f, 3.35f, e)};
    cam.target = {lerpf(0.45f, 0.04f, e), 0.f, 0.f};
    cam.fov = lerpf(40.f, 34.f, e);
    style(sc, Color::hex(0x040203), Color::hex(0x460609), Color::hex(0xFF3B16), 0.78f, 0.9f, t);
    Vec3 kp{0.80f, 0.02f, 0.28f};
    MeshDraw m;
    m.mesh = st.knot;
    m.model = Mat4::trs(kp, {8.f, -20.f + (float)t * 12.f, 16.f + (float)t * 7.f},
                        {0.84f, 0.84f, 0.84f});
    m.base = Color::hex(0xFF3804); m.accent = Color::hex(0xFFB070);
    m.metallic = 0.85f; m.roughness = 0.30f; m.iridescence = 0.55f;
    sc.meshes.push_back(m);
    addGlow(sc, kp, {1.8f, 1.8f}, Color::hex(0xFF3B16, 0.14f));
    addDust(sc, t, 46, Color::hex(0xFFC090));
    sc.focus = length(cam.pos - kp);
    sc.bloom = 0.34f;
  } else if (scn->type == "screen") {
    float u = span(t, scn->start, scn->end);
    int idx = sceneIndex(st.script, scn);
    float dir = (idx % 2) ? 1.f : -1.f;
    cam.pos = {0.05f * dir, 0.12f - 0.05f * u, 3.55f - 0.55f * u};
    cam.target = {0.f, -0.01f, 0.f};
    cam.fov = 33.f;
    style(sc, Color::hex(0x030102), Color::hex(0x360407), Color::hex(0xFF3B16), 0.52f, 0.8f, t);
    Place wp = windowPlace(*scn, t, idx);
    auto it = st.clips.find(scn);
    if (it == st.clips.end()) {
      auto clip = std::make_shared<VideoClip>();
      std::string vp = st.script.videoPathFor(*scn);
      clip->open(vp, 1280, 720, st.script.videoFps, scn->videoIn);
      it = st.clips.emplace(scn, clip).first;
    }
    GLuint vt = st.placeholder;
    if (it->second && it->second->ok()) {
      double local = t - scn->start;
      double q = std::floor(std::max(0.0, local) * st.script.videoFps) / st.script.videoFps;
      vt = it->second->textureAt(q);
    }
    addPanel(sc, vt, wp.size, wp.pos, wp.rot, 0.68f, 0.030f);
    Vec3 normal = normalize(Mat4::trs({0, 0, 0}, wp.rot, {1, 1, 1}).dir({0, 0, 1}));
    addPanel(sc, st.chrome, wp.size, wp.pos + normal * 0.012f, wp.rot, 0.0f, 0.030f);
    MeshDraw m;
    m.mesh = st.knot;
    m.model = Mat4::trs({1.22f, 0.34f, -0.62f}, {14.f, 30.f + (float)t * 10.f, 8.f},
                        {0.30f, 0.30f, 0.30f});
    m.base = Color::hex(0xFF3804); m.accent = Color::hex(0xFFB070);
    m.metallic = 0.85f; m.roughness = 0.28f;
    sc.meshes.push_back(m);
    addGlow(sc, {0.9f, 0.1f, -0.3f}, {2.0f, 1.4f}, Color::hex(0xFF5A20, 0.10f));
    addDust(sc, t, 38, Color::hex(0xFFC0A0));
    sc.focus = length(cam.pos - wp.pos);
    sc.bloom = 0.14f;
    sc.exposure = 1.10f;
  } else if (scn->type == "features") {
    float u = span(t, scn->start, scn->end);
    float a = (u - .5f) * 16.f;
    cam.pos = {std::sin(deg2rad(a)) * 0.35f, 0.14f, 3.55f - 0.35f * u};
    cam.target = {0.f, 0.f, 0.f};
    cam.fov = 34.f;
    style(sc, Color::hex(0x020309), Color::hex(0x0B1746), Color::hex(0x4C7DFF), 0.95f, 0.9f, t);
    Vec3 cardPos[4] = {{-0.66f, 0.28f, 0.15f}, {0.16f, 0.28f, 0.25f},
                       {-0.66f, -0.25f, 0.35f}, {0.16f, -0.25f, 0.45f}};
    Vec3 cardRot[4] = {{2.f, -14.f, 0.f}, {2.f, -9.f, 0.f}, {2.f, -12.f, 0.f}, {2.f, -7.f, 0.f}};
    for (int i = 0; i < (int)st.cards.size() && i < 4; ++i) {
      Vec3 p = cardPos[i];
      p.y += 0.012f * std::sin((float)t * .8f + i);
      addPanel(sc, st.cards[i], {0.76f, 0.49f}, p, cardRot[i], 0.55f);
    }
    MeshDraw m;
    m.mesh = st.knot;
    m.model = Mat4::trs({0.95f, 0.02f, -0.18f}, {20.f, 20.f + ((float)t - 11.2f) * 20.f, 12.f},
                        {0.55f, 0.55f, 0.55f});
    m.base = Color::hex(0x0B3BFF); m.accent = Color::hex(0xA8CCFF);
    m.metallic = 0.85f; m.roughness = 0.26f;
    sc.meshes.push_back(m);
    addGlow(sc, {0.9f, 0.0f, -0.1f}, {1.8f, 1.8f}, Color::hex(0x4C7DFF, 0.12f));
    addDust(sc, t, 40, Color::hex(0xA8C8FF));
    sc.focus = 3.3f;
    sc.exposure = 1.14f;
  } else {
    float u = span(t, scn->start, scn->end);
    cam.pos = {0.0f, 0.10f - 0.05f * u, 3.45f - 0.35f * u};
    cam.target = {0.f, 0.f, 0.f};
    cam.fov = 33.f;
    style(sc, Color::hex(0x040203), Color::hex(0x460609), Color::hex(0xFF3B16), 0.82f, 0.8f, t);
    MeshDraw m;
    m.mesh = st.knot;
    m.model = Mat4::trs({0.78f, 0.02f, 0.1f}, {8.f, 20.f + (float)t * 7.f, 18.f},
                        {0.58f, 0.58f, 0.58f});
    m.base = Color::hex(0xFF3804); m.accent = Color::hex(0xFFB070);
    m.metallic = 0.85f; m.roughness = 0.30f;
    sc.meshes.push_back(m);
    addGlow(sc, {0.3f, 0.02f, 0.0f}, {1.9f, 1.9f}, Color::hex(0xFF3B16, 0.10f));
    addDust(sc, t, 36, Color::hex(0xFFC0A0));
    sc.focus = length(cam.pos - Vec3(0, 0, 0));
  }
  sc.camera = cam;
  st.lastCamera = cam;
}

// ---------------------------------------------------------------- overlay
static void drawTitle(Canvas& c, FontManager& f, Studio& s, const ScriptScene& scn, double t) {
  float a = fadeWindow(t, scn.start + 0.15, scn.end - 0.05, 0.6, 0.4);
  if (a <= 0) return;
  float in = ease::outExpo(span(t, scn.start + 0.1, scn.start + 1.1));
  c.setAlpha(a * in);
  float x = s.W * 0.09f;
  if (!scn.kicker.empty())
    c.text(f.sans(600), scn.kicker, 64, s.H * 0.135f, s.H * 0.013f, Color(1, 1, 1, 0.55f), ALIGN_LEFT, 2.6f);
  c.textGlow(f.sans(750), scn.text, x, s.H * 0.44f + (1 - in) * 30.f, s.H * 0.088f,
             Color::hex(0xFFF8F0), Color::hex(0xFF5A20, 0.35f), ALIGN_LEFT, -1.f);
  c.textGlow(f.sans(750), scn.text2, x, s.H * 0.545f + (1 - in) * 36.f, s.H * 0.088f,
             Color::hex(0xFFF8F0), Color::hex(0xFF5A20, 0.35f), ALIGN_LEFT, -1.f);
  if (!scn.sub.empty())
    c.text(f.serifItalic(), scn.sub, x + 4, s.H * 0.635f, s.H * 0.032f, Color::hex(0xFFD8C0));
  c.rect(x + 4, s.H * 0.675f, 190.f * in, 2, 1, Color::hex(0xFF5A20));
  c.setAlpha(1.f);
}

static void drawScreenOverlay(Canvas& c, FontManager& f, Studio& s, DemoState& st,
                              const ScriptScene& scn, double t) {
  float a = fadeWindow(t, scn.start + 0.15, scn.end - 0.05, 0.35, 0.3);
  c.setAlpha(a);
  if (!scn.title.empty())
    c.text(f.sans(650), scn.title, 64, s.H * 0.110f, s.H * 0.034f, Color(1, 1, 1, 0.92f));
  c.text(f.mono(400), "SCREEN  TO  SCENE   /   LIVE COMPOSITE", 66, s.H * 0.148f, s.H * 0.011f,
         Color::hex(0xFFB89A, 0.7f), ALIGN_LEFT, 1.6f);
  int idx = sceneIndex(st.script, &scn);
  Place wp = windowPlace(scn, t, idx);
  Vec3 tr = Mat4::trs(wp.pos, wp.rot, {wp.size.x, wp.size.y, 1}).point({0.435f, 0.465f, 0.02f});
  Vec2 p = s.project(tr, st.lastCamera);
  double src = scn.videoIn + std::max(0.0, t - scn.start);
  int mm = (int)(src / 60.0), ss = (int)src % 60;
  int ff = (int)std::floor((src - std::floor(src)) * st.script.videoFps);
  int screenCount = 0, chapter = 0;
  for (int i = 0; i < (int)st.script.scenes.size(); ++i) {
    if (st.script.scenes[i].type == "screen") {
      ++screenCount;
      if (i <= idx) ++chapter;
    }
  }
  char tc[64];
  std::snprintf(tc, sizeof(tc), "CH %02d/%02d   SRC %02d:%02d:%02d", chapter, screenCount, mm, ss, ff);
  c.rect(p.x - 252, p.y - 14, 252, 28, 14, Color::hex(0x0C0C10, 0.92f));
  c.circle(p.x - 236, p.y, 4, Color::hex(0xFF3B30));
  c.text(f.mono(500), tc, p.x - 14, p.y + 5, 11, Color(1, 1, 1, 0.72f), ALIGN_RIGHT, 1.0f);
  c.setAlpha(1.f);
}

static void drawFeaturesOverlay(Canvas& c, FontManager& f, Studio& s, const ScriptScene& scn,
                                double t) {
  float a = fadeWindow(t, scn.start + 0.15, scn.end - 0.05, 0.35, 0.3);
  if (a <= 0) return;
  c.setAlpha(a);
  c.text(f.sans(700), scn.title, 64, s.H * 0.112f, s.H * 0.044f, Color(1, 1, 1, 0.94f));
  if (!scn.sub.empty())
    c.text(f.serifItalic(), scn.sub, 66, s.H * 0.177f, s.H * 0.027f, Color::hex(0xAFC4FF));
  c.setAlpha(1.f);
}

static void drawOutro(Canvas& c, FontManager& f, Studio& s, const ScriptScene& scn, double t) {
  float a = fadeWindow(t, scn.start + 0.2, scn.end - 0.05, 0.6, 0.5);
  if (a <= 0) return;
  float in = ease::outCubic(span(t, scn.start + 0.2, scn.start + 1.0));
  c.setAlpha(a * in);
  float cx = s.W * .5f;
  logoMark(c, cx - 32, s.H * 0.285f, 64, Color::hex(0xFFF8F0));
  c.text(f.sans(850), scn.text, cx, s.H * 0.56f, s.H * 0.105f, Color::hex(0xFFF8F0),
         ALIGN_CENTER, -2);
  c.text(f.sans(600), scn.sub, cx, s.H * 0.625f, s.H * 0.022f, Color(1, 1, 1, 0.65f),
         ALIGN_CENTER, 3.f);
  c.text(f.serifItalic(), scn.tagline, cx, s.H * 0.682f, s.H * 0.034f, Color::hex(0xFFD8BE),
         ALIGN_CENTER);
  c.text(f.mono(400), "COPY TO TIMELINE  ·  RECORDING TO 3D WINDOW  ·  FFMPEG", cx,
         s.H * 0.745f, s.H * 0.011f, Color(1, 1, 1, 0.62f), ALIGN_CENTER, 1.2f);
  c.rect(cx - 80, s.H * 0.766f, 160, 2, 1, Color::hex(0xFF5A20, 0.7f));
  c.setAlpha(1.f);
}

static void drawOverlay(Canvas& c, Studio& s, DemoState& st, double t) {
  FontManager& f = s.fonts;
  const ScriptScene* scn = st.script.at(t);
  if (!scn) return;
  int idx = 0;
  for (int i = 0; i < (int)st.script.scenes.size(); ++i)
    if (&st.script.scenes[i] == scn) idx = i + 1;
  c.text(f.sans(600), "LOOM  /  SHOWCASE", 64, 64, 17, Color(1, 1, 1, 0.55f), ALIGN_LEFT, 2.6f);
  char right[64];
  std::snprintf(right, sizeof(right), "%02d  /  %s", idx,
                scn->type == "title" ? "COPY" : scn->type == "screen" ? "RECORDING"
                : scn->type == "features" ? "TEMPLATES" : "OUTRO");
  c.text(f.sans(500), right, s.W - 64, 64, 17, Color(1, 1, 1, 0.40f), ALIGN_RIGHT, 2.2f);

  if (scn->type == "title") drawTitle(c, f, s, *scn, t);
  else if (scn->type == "screen") drawScreenOverlay(c, f, s, st, *scn, t);
  else if (scn->type == "features") drawFeaturesOverlay(c, f, s, *scn, t);
  else drawOutro(c, f, s, *scn, t);

  if (scn->type == "screen" && !scn->caption.empty()) {
    float a = fadeWindow(t, scn->start + 0.4, scn->end - 0.1, 0.35, 0.3);
    if (a > 0) captionPill(c, f, scn->caption,
                            scn->captionEn.empty() ? "Recorded footage. Rebuilt around it." : scn->captionEn,
                            s.W * .5f, s.H - 132.f, a);
  }

  c.text(f.mono(400), "120 BPM   /   1920×1080   /   60 FPS", 64, s.H - 26, 11,
         Color(1, 1, 1, 0.25f), ALIGN_LEFT, 1.2f);
  c.text(f.mono(400), "COPY TO FILM  /  LOOM 0.2", s.W - 64, s.H - 26, 11,
         Color(1, 1, 1, 0.22f), ALIGN_RIGHT, 1.2f);

  // Cuts and final fade.
  float flash = 0;
  for (auto& s2 : st.script.scenes) {
    if (&s2 == &st.script.scenes.front()) continue;
    flash = std::max(flash, (float)std::exp(-std::abs(t - s2.start) / 0.055));
  }
  if (flash > 0.01f) c.rect(0, 0, s.W, s.H, 0, Color(1, 0.96f, 0.92f, 0.13f * flash));
  if (t > st.script.duration - 0.45f)
    c.rect(0, 0, s.W, s.H, 0, Color(0, 0, 0, 0.9f * span(t, st.script.duration - 0.45, st.script.duration)));
}

// ---------------------------------------------------------------- score
static void score(Music& m, const Script& s) {
  static const int CH[4][5] = {{45, 57, 60, 64, 67}, {41, 53, 57, 60, 64},
                               {48, 55, 60, 64, 67}, {43, 55, 59, 62, 67}};
  static const int ROOT[4] = {33, 29, 36, 31};
  int ci = 0;
  bool first = true;
  for (size_t i = 0; i < s.scenes.size(); ++i) {
    const ScriptScene& sc = s.scenes[i];
    double dur = sc.end - sc.start;
    if (sc.type == "title") {
      m.chord(sc.start, dur + 0.2, {45, 57, 60, 64, 67}, Inst::Pad, 0.95f, 0.55f);
      m.subDrop(sc.start, 0.6f);
      m.impact(sc.start, 0.55f);
      m.note(Inst::Pluck, 81, sc.start + 0.8, 2.2, 0.35f, -0.2f);
      m.note(Inst::Pluck, 76, sc.start + 1.6, 1.8, 0.28f, 0.2f);
      m.riser(sc.start + dur - 1.2, sc.start + dur - 0.05, 0.7f);
      first = false;
    } else if (sc.type == "screen" || sc.type == "features") {
      if (!first) m.whoosh(sc.start - 0.08, 0.72f);
      int k = ci % 4;
      m.chord(sc.start, dur, {CH[k][0], CH[k][1], CH[k][2], CH[k][3], CH[k][4]},
              Inst::Pad, 0.85f, 0.55f);
      m.drums(sc.start, std::max(sc.start + 0.5, sc.end - 0.12), true, true, true, 1.0f);
      double beat = 60.0 / s.bpm;
      double bar = beat * 4.0;
      for (double bt = sc.start; bt < sc.end - 0.05; bt += bar) {
        double bd = std::min(bar, sc.end - bt);
        m.bassBar(bt, bd, ROOT[k], 0, 0.9f);
        m.arpBar(bt, bd,
                 {CH[k][1] + 12, CH[k][2] + 12, CH[k][3] + 12, CH[k][4] + 12}, 16,
                 Inst::Arp, 0.65f);
      }
      if (i % 2 == 0)
        m.note(Inst::Lead, CH[k][3] + 12, sc.start + dur * 0.55, 0.9, 0.38f, 0.15f);
      ci++;
      first = false;
    } else if (sc.type == "outro") {
      m.whoosh(sc.start - 0.08, 0.8f);
      m.chord(sc.start, std::max(0.5, dur), {45, 57, 60, 64, 67}, Inst::Pad, 1.0f, 0.6f);
      m.impact(sc.start, 0.7f);
      m.subDrop(sc.start, 0.5f);
      m.shimmer(sc.start + 0.3, 0.5f);
      m.note(Inst::Pluck, 84, sc.start + 0.9, 1.2, 0.35f, 0.1f);
    }
  }
}

} // namespace

Film makeScriptDemo() {
  auto state = std::make_shared<DemoState>();
  const char* env = std::getenv("LOOM_SCRIPT");
  std::string path = env && *env ? env : "projects/screen_to_scene.loom";
  if (!state->script.load(path)) {
    std::fprintf(stderr, "[showcase] using built-in fallback script\n");
    state->script = fallbackScript();
  }
  const Script& s = state->script;

  Film f;
  f.info = {s.id, s.title, 1920, 1080, s.fps, s.duration, s.bpm, 5, 0.5f};

  f.setup = [state](Studio& st) {
    const Script& s = state->script;
    state->chrome = st.canvas("window.chrome", 1280, 720, 1.35f, [&](Canvas& c) {
      drawChrome(c, st.fonts, s);
    });
    state->placeholder = st.canvas("video.placeholder", 1280, 720, 1.f, [&](Canvas& c) {
      c.rect(0, 0, 1280, 720, 28, Color::hex(0x0B0B0F));
      c.text(st.fonts.sans(650), "NO VIDEO", 640, 350, 54, Color::hex(0xFF5A20), ALIGN_CENTER);
      c.text(st.fonts.mono(400), "check script video path", 640, 395, 20,
             Color(1, 1, 1, 0.4f), ALIGN_CENTER);
    });
    const ScriptScene* feat = findType(s, "features");
    if (feat) {
      for (int i = 0; i < (int)feat->items.size() && i < 4; ++i) {
        state->cards.push_back(st.canvas("card" + std::to_string(i), 620, 400, 1.35f,
                                         [&](Canvas& c) { drawFeatureCard(c, st.fonts, i, feat->items[i]); }));
      }
    }
    KnotOptions ko;
    ko.pathSegments = 1400;
    ko.tubeSegments = 72;
    ko.tubeRadius = 0.32f;
    ko.lobes = 8;
    ko.lobeAmplitude = 0.09f;
    ko.twist = 4.5f;
    ko.ribFrequency = 180.f;
    ko.ribAmplitude = 0.052f;
    state->knot = st.knot(ko);


  };

  f.build = [state](SceneFrame& sc, Studio& st, double t) { buildScene(sc, st, *state, t); };
  f.overlay = [state](Canvas& c, Studio& st, double t) { drawOverlay(c, st, *state, t); };
  f.score = [state](Music& m) { score(m, state->script); };
  return f;
}

} // namespace loom
