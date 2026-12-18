// A quiet typographic film for a piece of reflective prose.
// One continuous dusk shot; the copy fades in and out line by line.
#include "audio.h"
#include "film.h"
#include "script.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace loom {
namespace {

struct PoemState {
  Script script;
};

static std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) ++a;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
  return s.substr(a, b - a);
}

static std::vector<std::string> splitLines(const std::string& text) {
  std::vector<std::string> out;
  size_t pos = 0;
  while (pos <= text.size()) {
    size_t p = text.find("||", pos);
    std::string part = trim(text.substr(pos, p == std::string::npos ? std::string::npos : p - pos));
    if (!part.empty()) out.push_back(part);
    if (p == std::string::npos) break;
    pos = p + 2;
  }
  return out;
}

static void style(SceneFrame& sc, Color deep, Color mid, Color accent, float intensity,
                  float speed, double t) {
  sc.bg.deep = deep;
  sc.bg.mid = mid;
  sc.bg.accent = accent;
  sc.bg.intensity = intensity;
  sc.bg.speed = speed;
  sc.bg.warp = 0.9f + 0.06f * std::sin((float)t * 0.03f);
  sc.bg.seed = 0.9f;
  sc.bg.streaks = 0.22f;
  sc.bg.glow = 0.5f;
}

static void addDust(SceneFrame& sc, double t, int n) {
  for (int i = 0; i < n; ++i) {
    float fi = (float)i;
    DustParticle d;
    d.pos = {(hash11(fi * 1.7f + 3.f) - .5f) * 3.4f,
             (hash11(fi * 3.3f + 11.f) - .5f) * 1.8f,
             (hash11(fi * 5.1f + 7.f) - .5f) * 2.4f};
    d.pos.x += 0.025f * std::sin((float)t * 0.12f + fi * 0.7f);
    d.pos.y += 0.018f * std::sin((float)t * 0.09f + fi * 1.3f);
    d.size = 0.003f + 0.009f * hash11(fi * 9.1f);
    bool warm = (i % 3) != 0;
    d.color = warm ? Color(0.95f, 0.78f, 0.58f, 0.10f + 0.20f * hash11(fi * 4.7f))
                   : Color(0.62f, 0.76f, 0.86f, 0.08f + 0.16f * hash11(fi * 4.7f));
    sc.dust.push_back(d);
  }
}

static void drawMoon(Canvas& c, float W, float H, double t) {
  float mx = W * 0.785f + 8.f * std::sin((float)t * 0.022f);
  float my = H * 0.245f + 5.f * std::sin((float)t * 0.017f);
  float r = H * 0.086f;
  for (int i = 30; i >= 1; --i) {
    float k = (float)i / 30.f;
    c.circle(mx, my, r * (1.f + 1.25f * k), Color(0.97f, 0.81f, 0.58f, 0.008f));
  }
  c.ring(mx, my, r + 1.5f, 0.8f, Color(1.f, 0.94f, 0.82f, 0.20f));
  for (int i = 0; i < 18; ++i) {
    float k = (float)i / 17.f;
    Color col = mix(Color(0.89f, 0.79f, 0.63f, 0.96f), Color(1.f, 0.965f, 0.89f, 0.97f), k);
    c.circle(mx - r * 0.06f * (1.f - k), my - r * 0.06f * (1.f - k), r * (1.f - 0.045f * i), col);
  }
  c.circle(mx - r * .24f, my - r * .22f, r * .55f, Color(1.f, 0.975f, 0.90f, 0.10f));
  c.circle(mx - r * .28f, my + r * .22f, r * .13f, Color(0.86f, 0.76f, 0.62f, 0.22f));
  c.circle(mx + r * .30f, my + r * .05f, r * .09f, Color(0.88f, 0.79f, 0.65f, 0.18f));
  c.circle(mx + r * .05f, my - r * .34f, r * .07f, Color(0.90f, 0.82f, 0.70f, 0.15f));
}

static void buildScene(SceneFrame& sc, Studio& st, PoemState& state, double t) {
  (void)st;
  const Script& s = state.script;
  float dur = (float)std::max(1.0, s.duration);
  float u = (float)(t / dur);
  CameraState cam;
  cam.pos = {0.06f * std::sin((float)t * 0.021f),
             0.035f + 0.02f * std::sin((float)t * 0.013f), 3.55f - 0.28f * u};
  cam.target = {0.f, 0.f, 0.f};
  cam.fov = 34.f;
  sc.camera = cam;
  style(sc, Color::hex(0x04060C), Color::hex(0x0E1B2A), Color::hex(0xC98B5A), 0.56f, 0.22f, t);
  addDust(sc, t, 58);
  sc.dof = false;
  sc.exposure = 1.02f;
  sc.bloom = 0.34f;
  sc.bloomThreshold = 0.9f;
  sc.vignette = 0.44f;
  sc.grain = 0.014f;
  sc.chroma = 0.0006f;
  sc.focus = 3.2f;
}

static void drawOverlay(Canvas& c, Studio& s, PoemState& state, double t) {
  const Script& sc = state.script;
  FontManager& f = s.fonts;
  float W = (float)s.W, H = (float)s.H;
  const ScriptScene* scn = sc.at(t);
  int total = (int)sc.scenes.size();
  int index = 0;
  if (scn) {
    for (int i = 0; i < total; ++i)
      if (&sc.scenes[i] == scn) index = i + 1;
  }

  // Dusk moon (behind the copy).
  drawMoon(c, W, H, t);

  // Editorial frame.
  float hud = fadeWindow(t, 0.8, sc.duration - 0.2, 1.0, 1.0);
  c.setAlpha(hud);
  c.text(f.sans(500), "给赶路的你", 64, 66, 16, Color(1, 0.95f, 0.88f, 0.58f), ALIGN_LEFT, 3.f);
  c.rect(64, 78, 42, 1, 0, Color(0.95f, 0.78f, 0.56f, 0.45f));
  c.text(f.mono(400), "SLOW DOWN", W - 64, 66, 11, Color(1, 1, 1, 0.30f), ALIGN_RIGHT, 2.2f);
  char chap[24];
  std::snprintf(chap, sizeof(chap), "%02d / %02d", index, total);
  c.text(f.mono(400), chap, W - 64, H - 34, 11, Color(1, 1, 1, 0.32f), ALIGN_RIGHT, 1.4f);
  c.rect(64, H - 40, W - 128, 1, 0, Color(1, 1, 1, 0.10f));
  c.rect(64, H - 40, (W - 128) * std::min(1.f, (float)(t / sc.duration)), 1, 0,
         Color(0.95f, 0.72f, 0.48f, 0.45f));
  c.setAlpha(1.f);

  if (!scn) return;
  std::vector<std::string> lines = splitLines(scn->text);
  if (lines.empty()) return;

  float px = H * 0.054f;
  if (px < 34.f) px = 34.f;
  float lh = px * 1.56f;
  float blockH = lh * (float)(lines.size() - 1);
  float center = H * 0.525f;
  float first = center - blockH * 0.5f + px * 0.34f;
  float a = fadeWindow(t, scn->start + 0.12, scn->end - 0.06, 0.9, 1.15);
  Font* serif = f.serif();
  for (int i = 0; i < (int)lines.size(); ++i) {
    float in = ease::outCubic(span(t, scn->start + 0.35 + i * 0.28, scn->start + 1.45 + i * 0.28));
    float alpha = a * in;
    if (alpha <= 0.001f) continue;
    c.setAlpha(alpha);
    float y = first + i * lh + (1.f - in) * 14.f;
    c.text(serif, lines[i], W * 0.5f, y, px, Color(0.97f, 0.94f, 0.88f), ALIGN_CENTER, 0.6f);
    c.setAlpha(1.f);
  }

  // A short rule under the block, growing with the scene.
  float rule = ease::outCubic(span(t, scn->start + 1.0, scn->start + 2.4)) * a;
  c.rect(W * .5f - 34, first + blockH + px * 0.78f, 68 * rule, 1.5f, 0,
         Color(0.95f, 0.76f, 0.54f, 0.5f * a));

  // Opening / closing darkness.
  if (t < 0.9) c.rect(0, 0, W, H, 0, Color(0, 0, 0, 0.9f * (1.f - (float)(t / 0.9))));
  if (t > sc.duration - 1.6)
    c.rect(0, 0, W, H, 0,
           Color(0, 0, 0, 0.9f * span(t, sc.duration - 1.6, sc.duration)));
}

static void score(Music& m, const Script& s) {
  static const int CH[4][5] = {{48, 55, 59, 62, 64}, {45, 52, 55, 59, 60},
                               {41, 53, 57, 60, 64}, {43, 55, 59, 62, 64}};
  static const int ROOT[4] = {36, 33, 29, 31};
  static const int MEL[5] = {64, 67, 69, 72, 76};
  int ci = 0;
  for (double t = 0; t < s.duration - 0.1; t += 8.0) {
    int k = ci % 4;
    m.chord(t, 8.6, {CH[k][0], CH[k][1], CH[k][2], CH[k][3], CH[k][4]}, Inst::Pad, 0.62f, 0.5f);
    m.note(Inst::Sub, ROOT[k], t, 8.0, 0.28f, 0.f);
    ci++;
  }
  for (size_t i = 0; i < s.scenes.size(); ++i) {
    const ScriptScene& sc = s.scenes[i];
    m.note(Inst::Pluck, MEL[i % 5], sc.start + 0.75, 3.2, 0.14f, (i % 2) ? 0.28f : -0.28f);
    if (i % 4 == 2)
      m.note(Inst::Pluck, MEL[(i + 2) % 5] + 12, sc.start + 2.1, 2.8, 0.08f,
             (i % 2) ? -0.22f : 0.22f);
  }
  m.shimmer(std::max(0.0, s.duration - 5.5), 0.30f);
}

} // namespace

Film makePoem() {
  auto state = std::make_shared<PoemState>();
  const char* env = std::getenv("LOOM_SCRIPT");
  std::string path = env && *env ? env : "projects/slow_down.loom";
  if (!state->script.load(path)) {
    std::fprintf(stderr, "[poem] using a short fallback instead of %s\n", path.c_str());
    state->script.id = "slow-down";
    state->script.title = "慢一点";
    state->script.duration = 20.0;
    state->script.fps = 30.0;
    state->script.bpm = 60.0;
    ScriptScene sc;
    sc.type = "poem";
    sc.start = 0;
    sc.end = 20;
    sc.text = "我们总在赶路，||忙着抵达下一个目的地，";
    state->script.scenes.push_back(sc);
  }
  const Script& s = state->script;

  Film film;
  film.info = {s.id, s.title, 1920, 1080, s.fps, s.duration, s.bpm, 4, 0.5f};
  film.setup = [](Studio&) {};
  film.build = [state](SceneFrame& sc, Studio& st, double t) { buildScene(sc, st, *state, t); };
  film.overlay = [state](Canvas& c, Studio& st, double t) { drawOverlay(c, st, *state, t); };
  film.score = [state](Music& m) { score(m, state->script); };
  return film;
}

} // namespace loom
