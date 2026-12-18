#include "engine_intro_ui.h"
#include <cmath>

namespace loom {
namespace intro {

const Color CREAM = Color::hex(0xF7F5F0);
const Color INK = Color::hex(0x121216);
const Color INK2 = Color::hex(0x55555C);
const Color MUTED = Color::hex(0x8A8A93);
const Color ACCENT = Color::hex(0xFF3B30);
const Color ACCENT2 = Color::hex(0xFF7A2F);
const Color GLASS = Color::hex(0x15151A);
const Color GLASS2 = Color::hex(0x1E1E24);
const Color LINEC = Color::hex(0x2B2B33);
const Color CYAN = Color::hex(0x63D8FF);
const Color GREEN = Color::hex(0x37D67A);

static Font* sans(FontManager& f, int w) { return f.sans(w); }
static Font* mono(FontManager& f, int w = 400) { return f.mono(w); }

static void label(Canvas& c, FontManager& f, const std::string& s, float x, float y, float px,
                  Color col, int weight = 500, float tracking = 0.f, int align = ALIGN_LEFT,
                  bool useMono = false) {
  c.text(useMono ? mono(f, weight) : sans(f, weight), s, x, y, px, col, align, tracking);
}

static void softGlow(Canvas& c, float cx, float cy, float r, Color col) {
  const int N = 22;
  for (int i = N; i >= 1; --i) {
    float t = (float)i / N;
    c.circle(cx, cy, r * t, Color(col.r, col.g, col.b, col.a * 0.055f));
  }
}

static void dashedLine(Canvas& c, float x1, float y1, float x2, float y2, float dash, float gap,
                       float w, Color col) {
  float dx = x2 - x1, dy = y2 - y1;
  float len = std::sqrt(dx * dx + dy * dy);
  if (len < 0.001f) return;
  dx /= len; dy /= len;
  for (float p = 0; p < len; p += dash + gap) {
    float e = std::min(len, p + dash);
    c.line(x1 + dx * p, y1 + dy * p, x1 + dx * e, y1 + dy * e, w, col);
  }
}

void logoMark(Canvas& c, float x, float y, float s, Color col) {
  float cx = x + s * .5f, cy = y + s * .5f;
  for (int i = 0; i < 3; ++i) {
    c.pushTransform(Mat3::translate(cx, cy) * Mat3::rotate(60.f * i) *
                    Mat3::translate(-cx, -cy));
    c.rectStroke(cx - s * .52f, cy - s * .27f, s * 1.04f, s * .54f, s * .27f, col, s * .12f);
    c.popTransform();
  }
}

void iconPlay(Canvas& c, float x, float y, float s, Color col) {
  c.polygon({{x, y}, {x + s, y + s * .5f}, {x, y + s}}, col);
}
void iconPlus(Canvas& c, float x, float y, float s, Color col) {
  c.line(x + s * .5f, y, x + s * .5f, y + s, s * .1f, col);
  c.line(x, y + s * .5f, x + s, y + s * .5f, s * .1f, col);
}
void iconShare(Canvas& c, float x, float y, float s, Color col) {
  c.line(x + s * .5f, y, x + s * .5f, y + s * .58f, s * .09f, col);
  c.line(x + s * .5f, y, x + s * .78f, y + s * .22f, s * .09f, col);
  c.line(x + s * .5f, y, x + s * .22f, y + s * .22f, s * .09f, col);
  c.rectStroke(x, y + s * .45f, s, s * .55f, s * .12f, col, s * .08f);
}
void iconMic(Canvas& c, float x, float y, float s, Color col) {
  c.rectStroke(x + s * .33f, y, s * .34f, s * .6f, s * .17f, col, s * .09f);
  std::vector<Vec2> arc;
  for (int i = 0; i <= 20; ++i) {
    float a = deg2rad(0.f + 180.f * i / 20.f);
    arc.push_back({x + s * .5f + s * .42f * std::cos(PI - a), y + s * .55f +
                   s * .42f * std::sin(PI - a) * .9f});
  }
  c.polyline(arc, s * .08f, col);
  c.line(x + s * .5f, y + s * .9f, x + s * .5f, y + s, s * .08f, col);
}
void iconScreen(Canvas& c, float x, float y, float s, Color col) {
  c.rectStroke(x, y + s * .08f, s, s * .66f, s * .12f, col, s * .08f);
  c.line(x + s * .34f, y + s * .86f, x + s * .66f, y + s * .86f, s * .07f, col);
  c.line(x + s * .5f, y + s * .74f, x + s * .5f, y + s * .9f, s * .07f, col);
}
void iconSpeaker(Canvas& c, float x, float y, float s, Color col) {
  c.polygon({{x, y + s * .35f}, {x + s * .25f, y + s * .35f}, {x + s * .52f, y + s * .1f},
             {x + s * .52f, y + s * .9f}, {x + s * .25f, y + s * .65f}, {x, y + s * .65f}}, col);
  c.polyline({{x + s * .66f, y + s * .32f}, {x + s * .78f, y + s * .5f},
              {x + s * .66f, y + s * .68f}}, s * .08f, col);
  c.polyline({{x + s * .8f, y + s * .2f}, {x + s * .95f, y + s * .5f},
              {x + s * .8f, y + s * .8f}}, s * .08f, col);
}
void iconChevron(Canvas& c, float x, float y, float s, Color col, int dir) {
  if (dir < 0)
    c.polyline({{x + s * .62f, y}, {x + s * .32f, y + s * .5f}, {x + s * .62f, y + s}}, s * .1f, col);
  else
    c.polyline({{x + s * .38f, y}, {x + s * .68f, y + s * .5f}, {x + s * .38f, y + s}}, s * .1f, col);
}
void iconSliders(Canvas& c, float x, float y, float s, Color col) {
  for (int i = 0; i < 3; ++i) {
    float yy = y + s * (.18f + .32f * i);
    c.line(x, yy, x + s, yy, s * .08f, col);
    float kx = x + s * (.25f + .25f * i);
    c.circle(kx, yy, s * .13f, col);
  }
}
void iconGrid(Canvas& c, float x, float y, float s, Color col) {
  for (int i = 0; i < 2; ++i)
    for (int j = 0; j < 2; ++j) c.circle(x + s * (.25f + .5f * i), y + s * (.25f + .5f * j), s * .09f, col);
}
void iconGear(Canvas& c, float x, float y, float s, Color col) {
  c.ring(x + s * .5f, y + s * .5f, s * .32f, s * .1f, col);
  for (int i = 0; i < 8; ++i) {
    float a = TAU * i / 8.f;
    c.line(x + s * .5f + std::cos(a) * s * .38f, y + s * .5f + std::sin(a) * s * .38f,
           x + s * .5f + std::cos(a) * s * .48f, y + s * .5f + std::sin(a) * s * .48f, s * .09f, col);
  }
}
void iconCursor(Canvas& c, float x, float y, float s, float click, Color col) {
  std::vector<Vec2> p = {{0, 0}, {0, s * 1.05f}, {s * .26f, s * .82f}, {s * .44f, s * 1.24f},
                         {s * .60f, s * 1.16f}, {s * .42f, s * .77f}, {s * .74f, s * .76f}};
  for (auto& v : p) { v.x += x; v.y += y; }
  if (click > 0.01f) {
    c.ring(x + s * .2f, y + s * .45f, s * (.4f + .9f * click), s * .06f,
           Color(1, 1, 1, (1 - click) * .35f));
  }
  // Soft shadow.
  std::vector<Vec2> sh = p;
  for (auto& v : sh) { v.x += s * .06f; v.y += s * .08f; }
  c.polygon(sh, Color(0, 0, 0, 0.35f));
  c.polygon(p, col);
}

// ---------------------------------------------------------------- hero card
void heroCard(Canvas& c, FontManager& f) {
  float W = HERO_W, H = HERO_H;
  c.rect(0, 0, W, H, 38, CREAM);
  c.rectStroke(0, 0, W, H, 38, Color(1, 1, 1, 0.5f), 2.f);
  // Window chrome.
  c.circle(56, 52, 7, Color::hex(0xFF5F57));
  c.circle(80, 52, 7, Color::hex(0xFEBC2E));
  c.circle(104, 52, 7, Color::hex(0x28C840));
  label(c, f, "LOOM  /  STUDIO", W * .5f, 58, 12, MUTED, 500, 2.5f, ALIGN_CENTER, true);
  iconShare(c, W - 98, 40, 24, INK2);
  iconPlus(c, W - 56, 40, 24, INK2);
  c.line(40, 82, W - 40, 82, 1, Color::hex(0x121216, 0.10f));

  // Navigation.
  logoMark(c, 44, 104, 40, INK);
  label(c, f, "LOOM", 96, 132, 19, INK, 800, 3.f);
  label(c, f, "Index", W - 360, 126, 16, INK2, 500);
  label(c, f, "Archive", W - 260, 126, 16, INK2, 500);
  label(c, f, "Info", W - 160, 126, 16, INK2, 500);

  // Right-side stage for the live 3D object.
  c.rect(820, 160, 520, 610, 24, Color::hex(0xEFEBE2, 0.55f));
  for (int gy = 0; gy < 8; ++gy)
    for (int gx = 0; gx < 12; ++gx)
      c.circle(860 + gx * 40, 210 + gy * 40, 1.8f, Color::hex(0x121216, 0.10f));
  c.text(sans(f, 900), "01", W - 60, 780, 250, Color::hex(0x121216, 0.055f), ALIGN_RIGHT, -12);
  label(c, f, "LIVE 3D VIEWPORT", W - 80, 720, 11, Color::hex(0x121216, 0.35f), 600, 2.f,
        ALIGN_RIGHT, true);

  // Editorial content.
  label(c, f, "STUDY  01 / 03", 96, 236, 13, MUTED, 500, 2.2f, ALIGN_LEFT, true);
  c.text(sans(f, 900), "LOOM", 90, 434, 208, INK, ALIGN_LEFT, -9);
  c.text(f.serifItalic(), "motion, written.", 96, 508, 54, Color::hex(0x1D1D22));
  c.rect(100, 548, 640, 2, 1, INK);
  label(c, f, "程序化动态图形引擎", 100, 596, 22, INK2, 400);
  label(c, f, "LINUX NATIVE  /  SOURCE AVAILABLE", 100, 630, 13, ACCENT, 650, 2.4f, ALIGN_LEFT, true);
  c.rect(100, 668, 154, 50, 25, ACCENT);
  label(c, f, "RENDER", 124, 700, 13, Color::whiteC(), 700, 2.5f, ALIGN_LEFT, true);
  iconPlay(c, 212, 684, 12, Color::whiteC());
  label(c, f, "SOURCE AVAILABLE  /  v0.1", 96, 826, 11, Color::hex(0x121216, 0.4f), 500, 1.6f,
        ALIGN_LEFT, true);
  // Page dots.
  c.circle(W - 118, 806, 4, Color::hex(0x121216, 0.25f));
  c.circle(W - 100, 806, 4, ACCENT);
  c.circle(W - 82, 806, 4, Color::hex(0x121216, 0.25f));
}

// ---------------------------------------------------------------- code card
struct Seg { const char* s; Color col; };
static void codeLine(Canvas& c, FontManager& f, float x, float y, int lineNo,
                     std::initializer_list<Seg> segs, float px = 24.f) {
  float cx = x;
  Font* fm = mono(f, 400);
  for (auto& sg : segs) {
    c.text(fm, sg.s, cx, y, px, sg.col);
    cx += c.measure(fm, sg.s, px);
  }
  if (lineNo > 0) {
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%d", lineNo);
    c.text(mono(f, 400), buf, x - 58, y, 19, Color::hex(0x121216, 0.0f));
    c.text(mono(f, 400), buf, x - 58, y, 19, Color(1, 1, 1, 0.24f), ALIGN_RIGHT);
  }
}

void codeCard(Canvas& c, FontManager& f) {
  using C = Color;
  const C kw = Color::hex(0xFF7B72), ty = Color::hex(0x74D6FF), str = Color::hex(0xFFC46B),
          num = Color::hex(0x9FE08A), fn = Color::hex(0xC7A8FF), plain = Color::hex(0xD8D8DF),
          punct = Color::hex(0x8B8B98), com = Color::hex(0x666670);
  float W = CODE_W, H = CODE_H;
  c.rect(0, 0, W, H, 28, Color::hex(0x0D0D11));
  c.rectStroke(0, 0, W, H, 28, Color(1, 1, 1, 0.09f), 1.5f);
  c.circle(34, 32, 6.5f, Color::hex(0xFF5F57));
  c.circle(56, 32, 6.5f, Color::hex(0xFEBC2E));
  c.circle(78, 32, 6.5f, Color::hex(0x28C840));
  label(c, f, "timeline.cpp  —  loom", W * .5f, 38, 14, Color::hex(0xC9C9D2), 450, 0.5f, ALIGN_CENTER, true);
  label(c, f, "C++17", W - 40, 38, 12, Color(1, 1, 1, 0.32f), 500, 1.5f, ALIGN_RIGHT, true);
  c.rect(0, 62, W, 1, 0, Color(1, 1, 1, 0.08f));
  c.rect(0, 63, 220, 2, 1, Color::hex(0xFF7B72, 0.7f));

  float baseY = 122, lh = 35.f, x = 94;
  // Active line wash.
  c.rect(24, baseY + 9 * lh - 26, W - 48, 34, 8, Color(1, 1, 1, 0.045f));
  c.rect(24, baseY + 9 * lh - 26, 3, 34, 1.5f, ACCENT);

  codeLine(c, f, x, baseY + 0 * lh, 1, {{"// loom / timeline.cpp  ·  32s @ 120 BPM", com}});
  codeLine(c, f, x, baseY + 1 * lh, 2, {{"#include", kw}, {" <loom/loom.h>", Color::hex(0xA8A8B4)}});
  codeLine(c, f, x, baseY + 3 * lh, 4, {{"Film", ty}, {" intro() {", plain}});
  codeLine(c, f, x, baseY + 4 * lh, 5, {{"  Film", ty}, {" f;", plain}});
  codeLine(c, f, x, baseY + 5 * lh, 6, {{"  f.info = {", plain}, {"1920", num}, {", ", punct},
                                        {"1080", num}, {", ", punct}, {"60", num}, {"};", punct}});
  codeLine(c, f, x, baseY + 6 * lh, 7, {{"  f.bpm  = ", plain}, {"120", num}, {";", punct}});
  codeLine(c, f, x, baseY + 8 * lh, 9, {{"  f.setup = [](Studio", plain}, {"&", punct},
                                        {" s) {", plain}});
  codeLine(c, f, x, baseY + 9 * lh, 10, {{"    s.canvas(", plain}, {"\"hero\"", str}, {", ", punct},
                                          {"1400", num}, {", ", punct}, {"880", num}, {");", punct}});
  codeLine(c, f, x, baseY + 10 * lh, 11, {{"    s.knot({", plain}, {".p", fn}, {" = ", punct},
                                           {"2", num}, {", ", punct}, {".q", fn}, {" = ", punct},
                                           {"3", num}, {"});", punct}});
  codeLine(c, f, x, baseY + 11 * lh, 12, {{"  };", plain}});
  codeLine(c, f, x, baseY + 13 * lh, 14, {{"  // five subframes, true motion blur", com}});
  codeLine(c, f, x, baseY + 14 * lh, 15, {{"  f.build = [](SceneFrame", plain}, {"&", punct},
                                           {" sc, ", plain}, {"double", ty}, {" t) {", plain}});
  codeLine(c, f, x, baseY + 15 * lh, 16, {{"    sc.camera.orbit(", plain}, {"18.0", num}, {", ", punct},
                                           {"3.0", num}, {", t);", plain}});
  codeLine(c, f, x, baseY + 16 * lh, 17, {{"    sc.panel(hero, ", plain}, {"1.55", num}, {", ", punct},
                                           {"0.97", num}, {");", plain}});
  codeLine(c, f, x, baseY + 17 * lh, 18, {{"    sc.mesh(knot, copper());", plain}});
  c.rect(x + 306, baseY + 17 * lh - 20, 2, 26, 1, Color::hex(0xFFB36B, 0.9f));
  codeLine(c, f, x, baseY + 18 * lh, 19, {{"    sc.beatPulse(t);", plain}});
  codeLine(c, f, x, baseY + 19 * lh, 20, {{"  };", plain}});
  codeLine(c, f, x, baseY + 20 * lh, 21, {{"  return", kw}, {" f;", plain}});
  codeLine(c, f, x, baseY + 21 * lh, 22, {{"}", plain}});

  // Status bar.
  c.rect(0, H - 64, W, 64, 0, Color(1, 1, 1, 0.03f));
  c.rect(0, H - 64, W, 1, 0, Color(1, 1, 1, 0.07f));
  c.circle(40, H - 32, 5, GREEN);
  label(c, f, "GPU RENDERER", 54, H - 26, 11, Color::hex(0xB9FFD4, 0.8f), 500, 1.8f, ALIGN_LEFT, true);
  label(c, f, "5 SUBFRAMES", 230, H - 26, 11, Color(1, 1, 1, 0.35f), 500, 1.4f, ALIGN_LEFT, true);
  label(c, f, "1920 × 1080", 390, H - 26, 11, Color(1, 1, 1, 0.35f), 500, 1.2f, ALIGN_LEFT, true);
  label(c, f, "60 FPS", 550, H - 26, 11, Color(1, 1, 1, 0.35f), 500, 1.2f, ALIGN_LEFT, true);
  label(c, f, "ln 18, col 24", W - 40, H - 26, 11, Color(1, 1, 1, 0.28f), 400, 0.5f, ALIGN_RIGHT, true);
}

// ---------------------------------------------------------------- preview card
void previewCard(Canvas& c, FontManager& f) {
  float W = PREVIEW_W, H = PREVIEW_H;
  c.rect(0, 0, W, H, 28, Color::hex(0xF3F1EC));
  c.rectStroke(0, 0, W, H, 28, Color(1, 1, 1, 0.6f), 2.f);
  c.circle(34, 30, 6, Color::hex(0xFF5F57));
  c.circle(54, 30, 6, Color::hex(0xFEBC2E));
  c.circle(74, 30, 6, Color::hex(0x28C840));
  label(c, f, "LOOM / Preview", W * .5f, 35, 12, Color::hex(0x4A4A52), 500, 0.5f, ALIGN_CENTER, true);
  iconShare(c, W - 84, 18, 22, Color::hex(0x4A4A52));
  iconPlus(c, W - 44, 18, 22, Color::hex(0x4A4A52));
  c.line(0, 54, W, 54, 1, Color::hex(0x121216, 0.10f));

  // Toolbar.
  label(c, f, "1920 × 1080", 28, 82, 12, Color::hex(0x33333A), 600, 0.5f, ALIGN_LEFT, true);
  label(c, f, "60 FPS", 150, 82, 12, Color::hex(0x33333A), 500, 0.5f, ALIGN_LEFT, true);
  label(c, f, "100%", W - 28, 82, 12, Color::hex(0x33333A), 500, 0.5f, ALIGN_RIGHT, true);
  c.line(0, 100, W, 100, 1, Color::hex(0x121216, 0.08f));

  // Viewport.
  float vx = 34, vy = 116, vw = 780, vh = 442;
  c.rect(vx, vy, vw, vh, 16, Color::hex(0x08080B));
  c.pushClip(vx, vy, vw, vh);
  c.rect(vx, vy, vw, vh, 16, Color::hex(0x250306));
  c.rectGradient(vx, vy, vw, vh, 16, Color::hex(0x3C0508), Color::hex(0x0B0506));
  // Soft light.
  softGlow(c, vx + vw * .78f, vy + vh * .22f, 170, Color::hex(0xFF3B16, 0.55f));
  softGlow(c, vx + vw * .2f, vy + vh * .8f, 130, Color::hex(0xFF7A2F, 0.45f));
  c.text(sans(f, 900), "LOOM", vx + 70, vy + vh * .54f, 92, Color::hex(0xFFF8F0), ALIGN_LEFT, -4);
  c.text(f.serifItalic(), "motion, written.", vx + 74, vy + vh * .70f, 26, Color::hex(0xFFDDC4, 0.9f));
  c.circle(vx + vw - 100, vy + vh * .45f, 38, Color::hex(0xFF4A14, 0.85f));
  c.circle(vx + vw - 100, vy + vh * .45f, 12, Color::hex(0xFFF3E6));
  // Safe area + crop marks.
  dashedLine(c, vx + 34, vy + 30, vx + vw - 34, vy + 30, 8, 6, 1, Color(1, 1, 1, 0.16f));
  dashedLine(c, vx + 34, vy + vh - 30, vx + vw - 34, vy + vh - 30, 8, 6, 1, Color(1, 1, 1, 0.16f));
  c.line(vx + 34, vy + vh * .5f - 8, vx + 34, vy + vh * .5f + 8, 1, Color(1, 1, 1, 0.25f));
  c.line(vx + vw - 34, vy + vh * .5f - 8, vx + vw - 34, vy + vh * .5f + 8, 1, Color(1, 1, 1, 0.25f));
  c.circle(vx + 26, vy + 24, 4, ACCENT);
  label(c, f, "REC  00:00:08:12", vx + 40, vy + 29, 10, Color(1, 1, 1, 0.55f), 500, 1.2f, ALIGN_LEFT, true);
  label(c, f, "1920 × 1080  ·  sRGB", vx + vw - 24, vy + vh - 18, 10, Color(1, 1, 1, 0.38f), 500,
        1.f, ALIGN_RIGHT, true);
  c.popClip();

  // Properties.
  float px = 848, py = 116, pw = 398;
  label(c, f, "PROPERTIES", px, py + 16, 11, Color::hex(0x7C7C84), 600, 2.f, ALIGN_LEFT, true);
  label(c, f, "Camera", px + 120, py + 16, 12, Color::hex(0x222228), 600);
  c.line(px, py + 34, px + pw, py + 34, 1, Color::hex(0x121216, 0.10f));
  const char* rows[3] = {"POSITION", "TARGET", "FOV"};
  for (int r = 0; r < 3; ++r) {
    float y = py + 66 + r * 92;
    label(c, f, rows[r], px, y, 10, Color::hex(0x8A8A92), 600, 1.6f, ALIGN_LEFT, true);
    c.rect(px, y + 14, pw, 44, 10, Color::hex(0xFFFFFF));
    c.rectStroke(px, y + 14, pw, 44, 10, Color::hex(0x121216, 0.10f), 1);
    const char* vals[3][3] = {{"0.12", "-0.40", "3.20"}, {"0.00", "0.02", "0.00"}, {"34.0", "—", "—"}};
    for (int i = 0; i < 3; ++i) {
      label(c, f, vals[r][i], px + 16 + i * 122, y + 43, 13, Color::hex(0x26262C), 500, 0.f, ALIGN_LEFT, true);
      if (i < 2) c.line(px + 120 + i * 122, y + 24, px + 120 + i * 122, y + 49, 1, Color::hex(0x121216, 0.08f));
    }
  }
  // Mini scene card.
  c.rect(px, py + 356, pw, 190, 14, Color::hex(0x111116));
  c.rectGradient(px + 10, py + 366, pw - 20, 170, 10, Color::hex(0x3B0508), Color::hex(0x0A0A0D));
  logoMark(c, px + 268, py + 410, 64, Color::hex(0xFF6A2A));
  label(c, f, "LIVE 3D", px + 28, py + 394, 10, Color(1, 1, 1, 0.55f), 600, 1.8f, ALIGN_LEFT, true);
  label(c, f, "GPU", px + pw - 28, py + 394, 10, Color::hex(0x8CFFC0), 600, 1.4f, ALIGN_RIGHT, true);

  // Bottom transport.
  float ty = 600;
  c.line(0, ty - 16, W, ty - 16, 1, Color::hex(0x121216, 0.08f));
  c.circle(56, ty + 26, 22, Color::hex(0x121216));
  iconChevron(c, 49, ty + 14, 15, Color::whiteC(), -1);
  c.circle(116, ty + 26, 24, ACCENT);
  iconPlay(c, 108, ty + 14, 22, Color::whiteC());
  c.circle(176, ty + 26, 22, Color::hex(0x121216));
  iconChevron(c, 168, ty + 14, 15, Color::whiteC(), 1);
  // Clip strip.
  c.rect(230, ty + 14, 900, 24, 8, Color::hex(0x121216, 0.08f));
  for (int i = 0; i < 7; ++i) {
    c.rect(236 + i * 126, ty + 16, 118, 20, 5, i == 3 ? ACCENT : Color::hex(0x121216, 0.30f));
  }
  c.rect(230 + 500, ty + 8, 2, 36, 1, Color::hex(0x121216));
  c.circle(231 + 500, ty + 8, 4, Color::hex(0x121216));
  label(c, f, "00:08:12", 230, ty + 66, 11, Color::hex(0x6A6A72), 500, 0.5f, ALIGN_LEFT, true);

  label(c, f, "1920×1080", W - 28, ty + 66, 11, Color::hex(0x6A6A72), 500, 0.5f, ALIGN_RIGHT, true);
  c.rect(0, H - 110, W, 1, 0, Color::hex(0x121216, 0.08f));
  label(c, f, "FRAME  512 / 1920", 28, H - 62, 10, Color::hex(0x8A8A92), 500, 1.4f, ALIGN_LEFT, true);
  label(c, f, "5× SUBFRAMES  ·  MOTION BLUR ON", W - 28, H - 62, 10, Color::hex(0x8A8A92), 500, 1.4f,
        ALIGN_RIGHT, true);
}

// ---------------------------------------------------------------- overlays
void captionPill(Canvas& c, FontManager& f, const std::string& cn, const std::string& en,
                 float cx, float y, float alpha) {
  float cnW = c.measure(sans(f, 600), cn, 30, 0.5f);
  float enW = c.measure(sans(f, 400), en, 19, 0.3f);
  float w = std::max(cnW, enW) + 92;
  float h = 92;
  float x = cx - w * .5f;
  c.setAlpha(alpha);
  c.rect(x + 4, y + 8, w, h, 22, Color(0, 0, 0, 0.28f));
  c.rect(x, y, w, h, 22, Color::hex(0x14141A, 0.88f));
  c.rectStroke(x, y, w, h, 22, Color(1, 1, 1, 0.12f), 1);
  c.rect(x + 24, y + 30, 3, 40, 1.5f, ACCENT);
  c.text(sans(f, 600), cn, cx + 8, y + 44, 30, Color::whiteC(), ALIGN_CENTER, 0.5f);
  c.text(sans(f, 400), en, cx + 8, y + 76, 19, Color(1, 1, 1, 0.55f), ALIGN_CENTER, 0.3f);
  c.setAlpha(1.f);
}

void cornerLabel(Canvas& c, FontManager& f, const std::string& left, const std::string& right,
                 int w, int h, float alpha) {
  c.setAlpha(alpha);
  c.text(sans(f, 600), left, 64, 64, 18, Color(1, 1, 1, 0.62f), ALIGN_LEFT, 2.6f);
  c.text(sans(f, 500), right, w - 64, 64, 18, Color(1, 1, 1, 0.38f), ALIGN_RIGHT, 2.2f);
  c.setAlpha(1.f);
}

} // namespace intro
} // namespace loom
