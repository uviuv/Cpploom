// Motion study: the same reflective copy, reduced to keywords, told with
// animated line-art, infographics, icons, parallax, camera moves and masks.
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

// ---------------------------------------------------------------- palette
static Color ink(float a = 1) { return Color::hex(0xF2EADF, a); }
static Color gold(float a = 1) { return Color::hex(0xC9A46A, a); }
static Color coral(float a = 1) { return Color::hex(0xD9654B, a); }
static Color cool(float a = 1) { return Color::hex(0x8FA6AD, a); }
static Color dim(float a = 1) { return Color::hex(0x7D848A, a); }

static Vec2 lerp2(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }

static void poly(Canvas& c, const std::vector<Vec2>& p, float w, Color col) {
  if (p.size() > 1) c.polyline(p, w, col);
}
static void label(Canvas& c, Font* f, const std::string& s, float x, float y, float px,
                  Color col, int align = ALIGN_LEFT, float track = 0) {
  c.text(f, s, x, y, px, col, align, track);
}
static void dashed(Canvas& c, Vec2 a, Vec2 b, float dash, float gap, float w, Color col) {
  Vec2 d = b - a;
  float len = length(d);
  if (len < 0.01f) return;
  d = d / len;
  for (float p = 0; p < len; p += dash + gap) {
    float e = std::min(len, p + dash);
    c.line(a.x + d.x * p, a.y + d.y * p, a.x + d.x * e, a.y + d.y * e, w, col);
  }
}
static void cross(Canvas& c, float x, float y, float s, Color col) {
  c.line(x - s, y, x + s, y, 1, col);
  c.line(x, y - s, x, y + s, 1, col);
}
static void cloud(Canvas& c, float x, float y, float s, Color col) {
  c.circle(x, y, s * .55f, col);
  c.circle(x + s * .52f, y + s * .10f, s * .42f, col);
  c.circle(x - s * .50f, y + s * .13f, s * .38f, col);
  c.circle(x + s * .12f, y - s * .18f, s * .46f, col);
}

static void drawGrid(Canvas& c) {
  for (int y = 60; y <= 840; y += 60)
    for (int x = 60; x <= 1540; x += 60) c.circle((float)x, (float)y, 1.2f, Color(1, 1, 1, 0.065f));
  for (int x = 160; x <= 1440; x += 320) c.line((float)x, 0, (float)x, 900, 1, Color(1, 1, 1, 0.04f));
  for (int y = 180; y <= 720; y += 180) c.line(0, (float)y, 1600, (float)y, 1, Color(1, 1, 1, 0.04f));
  for (int i = 0; i < 7; ++i) {
    float x = 180.f + i * 210.f;
    float y = 140.f + (i % 3) * 260.f;
    cross(c, x, y, 7, ink(0.18f));
  }
}

static void drawBackdrop(Canvas& c) {
  Vec2 k{1180, 450};
  c.ring(k.x, k.y, 312, 1.2f, ink(.13f));
  c.ring(k.x, k.y, 338, 1, ink(.06f));
  for (int i = 0; i < 24; ++i) {
    float a = TAU * i / 24.f;
    float r0 = i % 6 == 0 ? 300.f : 324.f;
    float r1 = i % 6 == 0 ? 286.f : 312.f;
    c.line(k.x + std::cos(a) * r0, k.y + std::sin(a) * r0, k.x + std::cos(a) * r1,
           k.y + std::sin(a) * r1, i % 6 == 0 ? 1.5f : 1.f, ink(i % 6 == 0 ? .24f : .12f));
  }
  c.line(1180, 100, 1180, 800, 1, ink(.08f));
  c.line(820, 450, 1540, 450, 1, ink(.08f));
}
static void frameMarks(Canvas& c, float W, float H) {
  Color col = ink(.22f);
  float m = 32, s = 20;
  c.line(m, m, m + s, m, 1.2f, col); c.line(m, m, m, m + s, 1.2f, col);
  c.line(W - m, m, W - m - s, m, 1.2f, col); c.line(W - m, m, W - m, m + s, 1.2f, col);
  c.line(m, H - m, m + s, H - m, 1.2f, col); c.line(m, H - m, m, H - m - s, 1.2f, col);
  c.line(W - m, H - m, W - m - s, H - m, 1.2f, col); c.line(W - m, H - m, W - m, H - m - s, 1.2f, col);
}

static void drawClock(Canvas& c, FontManager& f, float cx, float cy, float r, double u) {
  c.circle(cx, cy, r - 2, Color(0.02f, 0.035f, 0.045f, 0.55f));
  c.ring(cx, cy, r, 2.5f, ink(.55f));
  for (int i = 0; i < 12; ++i) {
    float a = TAU * i / 12.f - PI * .5f;
    float r0 = i % 3 == 0 ? r - 14 : r - 8;
    c.line(cx + std::cos(a) * r0, cy + std::sin(a) * r0, cx + std::cos(a) * r, cy + std::sin(a) * r,
           i % 3 == 0 ? 2.f : 1.f, ink(i % 3 == 0 ? .55f : .25f));
  }
  float ma = -PI * .5f + (float)u * 1.05f;
  float ha = -PI * .5f + (float)u * 0.09f + 1.1f;
  c.line(cx, cy, cx + std::cos(ma) * r * .72f, cy + std::sin(ma) * r * .72f, 4, ink(.92f));
  c.line(cx, cy, cx + std::cos(ha) * r * .48f, cy + std::sin(ha) * r * .48f, 4.5f, gold(.95f));
  c.circle(cx, cy, 4.5f, ink(.9f));
  label(c, f.mono(400), "TIME", cx, cy + r + 26, 13, dim(.5f), ALIGN_CENTER, 2.0f);
}

static void drawPin(Canvas& c, float x, float y, float a) {
  c.circle(x, y - 7, 5, gold(a));
  c.ring(x, y - 7, 11, 1.4f, gold(a * .55f));
  c.line(x, y - 1, x, y + 14, 1.5f, ink(a * .45f));
}

// ---------------------------------------------------------------- motifs
static void motifRush(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  std::vector<Vec2> path;
  for (int i = 0; i <= 140; ++i) {
    float x = 220.f + 1160.f * i / 140.f;
    float y = 520.f + 110.f * std::sin(i * .050f) + 24.f * std::sin(i * .017f);
    path.push_back({x, y});
  }
  poly(c, path, 2.5f, ink(.16f));
  float p = ease::inOutCubic(span(u, .2, 3.2));
  int n = std::max(2, (int)(path.size() * p));
  std::vector<Vec2> vis(path.begin(), path.begin() + n);
  poly(c, vis, 5, ink(1.f));
  Vec2 head = path[std::min((int)path.size() - 1, n - 1)];
  for (int i = 6; i >= 1; --i) c.circle(head.x, head.y, 5.f + i * 5.f, gold(.035f));
  c.circle(head.x, head.y, 11, gold(.85f));
  c.circle(head.x, head.y, 5, ink(1.f));
  c.ring(head.x, head.y, 24, 2, gold(.4f));
  int wp[3] = {42, 86, 122};
  for (int k = 0; k < 3; ++k) {
    Vec2 q = path[wp[k]];
    float a = p > (float)wp[k] / 140.f ? 1.f : .25f;
    c.ring(q.x, q.y, 15, 2.2f, gold(a * .8f));
    c.circle(q.x, q.y, 5, gold(a * 1.f));
    char buf[8];
    std::snprintf(buf, sizeof(buf), "0%d", k + 1);
    label(c, f.mono(500), buf, q.x, q.y - 30, 15, dim(a * .8f), ALIGN_CENTER, 1.4f);
  }
  drawClock(c, f, 1280, 210, 62, u);
  label(c, f.mono(400), "DESTINATIONS / 03", 250, 782, 13, dim(.42f), ALIGN_LEFT, 2.0f);
  c.line(250, 792, 250 + 110 * p, 792, 1, gold(.4f));
}

static void motifArrive(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  std::vector<Vec2> path;
  for (int i = 0; i <= 80; ++i) {
    float x = 220.f + 880.f * i / 80.f;
    float y = 520.f - 40.f * std::sin(i / 80.f * PI);
    path.push_back({x, y});
  }
  poly(c, path, 3, ink(.42f));
  Vec2 node{1180, 500};
  c.ring(node.x, node.y, 95, 3.5f, gold(.85f));
  c.ring(node.x, node.y, 74, 1.5f, gold(.4f));
  c.circle(node.x, node.y, 46, Color(0.03f, 0.05f, 0.06f, 0.85f));
  float chk = ease::outCubic(span(u, 1.0, 1.8));
  if (chk > 0.01f) {
    std::vector<Vec2> check = {{node.x - 25, node.y}, {node.x - 6, node.y + 20},
                               {node.x + 28, node.y - 22}};
    // draw partial check by sampling the polyline
    for (size_t i = 0; i + 1 < check.size(); ++i) {
      Vec2 a = check[i], b = check[i + 1];
      float seg = (i == 0 ? .45f : .55f);
      if (chk <= (float)i * .5f) continue;
      float q = std::min(1.f, (chk - (float)i * .5f) / seg);
      c.line(a.x, a.y, a.x + (b.x - a.x) * q, a.y + (b.y - a.y) * q, 4, ink(.9f));
    }
  }
  // looping progress bar
  float prog = fractf((float)u / 3.6f);
  float fill = ease::inOutCubic(prog);
  c.rect(240, 744, 900, 12, 6, Color(1, 1, 1, .12f));
  c.rect(240, 744, 900 * fill, 12, 6, gold(.85f));
  c.circle(240 + 900 * fill, 750, 8, gold(1.f));
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%d%%", (int)std::round(fill * 100));
  label(c, f.mono(500), buf, 240, 714, 16, ink(.75f), ALIGN_LEFT, 1.2f);
  if (fill > .96f) label(c, f.mono(500), "NEXT", 1140, 722, 14, coral(.8f), ALIGN_LEFT, 2.f);
  // pins fade in as the camera pulls back
  float pins = smoothstepf(2.6f, 4.4f, (float)u);
  for (int i = 0; i < 8; ++i) {
    float x = 1120.f + (i % 2) * 120.f + (i / 2) * 40.f;
    float y = 250.f + (i / 2) * 120.f;
    drawPin(c, x, y, pins * .8f);
    if (pins > .2f) dashed(c, node, {x, y}, 4, 8, 1, ink(.10f * pins));
  }
  label(c, f.mono(400), "100% / CONTINUE", 250, 782, 13, dim(.42f), ALIGN_LEFT, 2.0f);
}

static void motifScenery(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  c.circle(1230, 255, 92, gold(.13f));
  c.ring(1230, 255, 150, 1.5f, gold(.22f));
  cloud(c, 300, 220, 85, Color(1, 1, 1, .045f));
  cloud(c, 720, 180, 55, Color(1, 1, 1, .035f));
  cloud(c, 1040, 290, 70, Color(1, 1, 1, .04f));
  for (int j = 0; j < 3; ++j) {
    std::vector<Vec2> hill;
    for (int i = 0; i <= 60; ++i) {
      float x = 120.f + 1360.f * i / 60.f;
      float y = 630.f - j * 46.f + 30.f * std::sin(x / 180.f + j * 1.7f) +
                10.f * std::sin(x / 61.f + j);
      hill.push_back({x, y});
    }
    std::vector<Vec2> fill = hill;
    fill.push_back({1480, 780});
    fill.push_back({120, 780});
    c.polygon(fill, Color(0.035f, 0.10f, 0.12f, 0.16f + j * 0.07f));
    poly(c, hill, j == 2 ? 3.f : 2.f,
         Color(0.22f + j * .09f, 0.30f + j * .09f, 0.33f + j * .09f, 1.f));
  }
  c.line(150, 650, 1450, 650, 1, ink(.10f));
  // trees
  for (int i = 0; i < 2; ++i) {
    float x = 340.f + i * 130.f, y = 610.f;
    c.line(x, y, x, y - 44, 1.5f, ink(.25f));
    std::vector<Vec2> t1 = {{x - 22, y - 20}, {x, y - 70}, {x + 22, y - 20}};
    poly(c, t1, 1.5f, ink(.28f));
    c.line(x - 14, y - 38, x + 14, y - 38, 1, ink(.20f));
  }
  // eye
  float blink = 1.f - .82f * std::exp(-std::pow(((float)u - 2.8f) / .16f, 2.f));
  Vec2 e{1130, 410};
  float w = 230, h = 105.f * blink;
  std::vector<Vec2> up, lo;
  for (int i = 0; i <= 30; ++i) {
    float q = (float)i / 30.f;
    float x = e.x - w * .5f + w * q;
    float arc = std::sin(q * PI);
    up.push_back({x, e.y - h * .55f * arc});
    lo.push_back({x, e.y + h * .45f * arc});
  }
  poly(c, up, 3, ink(1.f));
  poly(c, lo, 3, ink(1.f));
  if (blink > .18f) {
    c.circle(e.x, e.y, 36 * blink, gold(.22f));
    c.ring(e.x, e.y, 34 * blink, 2.8f, gold(1.f));
    c.circle(e.x, e.y, 12 * blink, ink(1.f));
    c.circle(e.x - 4, e.y - 4, 2.5f, Color(0, 0, 0, .5f));
  } else {
    c.line(e.x - w * .42f, e.y, e.x + w * .42f, e.y, 2, ink(.65f));
  }
  label(c, f.mono(400), "LOOK", e.x, e.y + 104, 14, dim(.6f), ALIGN_CENTER, 2.f);
}

static void motifRiver(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  for (int j = 0; j < 7; ++j) {
    std::vector<Vec2> wave;
    for (int i = 0; i <= 90; ++i) {
      float x = 60.f + 1480.f * i / 90.f;
      float y = 245.f + j * 72.f + 28.f * std::sin(x / 125.f + (float)u * 1.5f + j * .9f) +
                8.f * std::sin(x / 43.f - (float)u * .7f + j);
      wave.push_back({x, y});
    }
    poly(c, wave, j % 3 == 0 ? 3.2f : 2.2f,
       Color(0.28f + j * .045f, 0.37f + j * .05f, 0.41f + j * .05f, 1.f));
  }
  // flow arrows
  for (int i = 0; i < 14; ++i) {
    float x = 100.f + fractf(hash11(i * 3.7f) + (float)u * .025f) * 1400.f;
    float y = 280.f + hash11(i * 8.1f) * 420.f;
    c.line(x, y, x + 20, y - 6, 2, ink(.28f));
    c.line(x + 20, y - 6, x + 12, y + 1, 2, ink(.28f));
  }
  // translucent water band
  std::vector<Vec2> wt, wb;
  for (int i = 0; i <= 60; ++i) {
    float x = 60.f + 1480.f * i / 60.f;
    wt.push_back({x, 430.f + 26.f * std::sin(x / 140.f + (float)u * 1.2f)});
    wb.push_back({x, 545.f + 22.f * std::sin(x / 120.f - (float)u * .9f)});
  }
  std::vector<Vec2> band = wt;
  band.insert(band.end(), wb.rbegin(), wb.rend());
  c.polygon(band, Color(0.03f, 0.12f, 0.15f, .30f));
  // buoy
  float bux = 720 + 22 * std::sin((float)u * .5f);
  c.circle(bux, 500, 9, coral(.85f));
  c.ring(bux, 500, 17, 1.8f, coral(.45f));
  c.line(bux, 500, bux, 555, 1, ink(.25f));
  // boat
  float bx = 1050 + 36 * std::sin((float)u * .38f);
  float by = 505 + 8 * std::sin((float)u * .8f);
  std::vector<Vec2> hull = {{bx - 44, by}, {bx + 44, by}, {bx + 28, by + 20}, {bx - 28, by + 20}};
  c.polygon(hull, ink(.75f));
  c.line(bx, by, bx, by - 78, 2, ink(.6f));
  std::vector<Vec2> sail = {{bx + 4, by - 72}, {bx + 4, by - 14}, {bx + 48, by - 18}};
  c.polygon(sail, gold(.6f));
  for (int i = 0; i < 3; ++i) c.line(bx - 40 + i * 26, by + 30, bx - 26 + i * 26, by + 30, 1, ink(.12f));
  // current gauge
  c.line(1350, 140, 1350, 300, 1.5f, ink(.3f));
  for (int i = 0; i <= 8; ++i) {
    float y = 150.f + i * 18.f;
    c.line(1342, y, i % 4 == 0 ? 1372 : 1360, y, 1.2f, ink(.35f));
  }
  c.circle(1350, 212, 5, gold(.95f));
  label(c, f.mono(400), "FLOW", 1350, 122, 13, dim(.45f), ALIGN_CENTER, 2.f);
  label(c, f.mono(400), "1.2 m/s", 1390, 218, 12, dim(.4f), ALIGN_LEFT, 1.f);
}

static void motifBank(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  for (int j = 0; j < 3; ++j) {
    std::vector<Vec2> wave;
    for (int i = 0; i <= 60; ++i) {
      float x = 100.f + 1400.f * i / 60.f;
      float y = 580.f + j * 26.f + (8.f - j * 2.f) * std::sin(x / 140.f + (float)u * .6f + j);
      wave.push_back({x, y});
    }
    poly(c, wave, j == 0 ? 2.5f : 1.8f,
       Color(0.30f + j * .05f, 0.40f + j * .05f, 0.44f + j * .05f, 1.f));
  }
  std::vector<Vec2> ground = {{0, 668}, {1600, 668}, {1600, 900}, {0, 900}};
  c.polygon(ground, Color(0.012f, 0.028f, 0.032f, .92f));
  c.line(100, 668, 1500, 668, 3, gold(.4f));
  // seated figure: head outline, curved back, bent legs, arm on knee
  c.ring(812, 452, 23, 3, ink(.8f));
  c.line(812, 475, 810, 488, 2.5f, ink(.7f));
  std::vector<Vec2> back = {{806, 490}, {778, 535}, {770, 590}, {800, 632}};
  poly(c, back, 4, ink(.8f));
  std::vector<Vec2> thigh = {{800, 632}, {862, 642}, {888, 668}};
  poly(c, thigh, 4, ink(.75f));
  std::vector<Vec2> shin = {{862, 642}, {858, 676}, {900, 676}};
  poly(c, shin, 3.5f, ink(.7f));
  std::vector<Vec2> arm = {{804, 520}, {766, 582}, {790, 624}};
  poly(c, arm, 3.5f, ink(.7f));
  // reflection
  std::vector<Vec2> refl = {{806, 676}, {778, 700}, {800, 726}};
  poly(c, refl, 2, ink(.12f));
  // ripples
  for (int i = 0; i < 3; ++i) {
    float ph = fractf((float)u / 2.4f + i * .33f);
    float r = 22.f + 80.f * ph;
    c.ring(1000, 668, r, 1.6f, ink((1 - ph) * .35f));
  }
  // reeds
  for (int i = 0; i < 6; ++i) {
    float x = 1120.f + i * 18.f;
    float y = 668.f - 40.f - i * 6.f;
    c.line(x, 668, x + 6, y, 1.8f, ink(.38f));
  }
  label(c, f.mono(400), "SIT / LISTEN", 1000, 724, 14, dim(.55f), ALIGN_CENTER, 1.8f);
}

static void motifDust(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  const float dotX = 1180, dotY = 720;
  float grow = ease::outCubic(span(u, .3, 2.2));
  float shrink = 1.f - ease::inOutCubic(span(u, 3.2, 5.2));
  float panelA = 1.f - smoothstepf(4.6f, 5.7f, (float)u);
  c.pushTransform(Mat3::translate(dotX, dotY) * Mat3::scale(shrink, shrink) *
                  Mat3::translate(-dotX, -dotY));
  c.setAlpha(panelA);
  c.rect(860, 250, 540, 290, 14, Color(0.04f, 0.075f, 0.09f, .62f));
  c.rectStroke(860, 250, 540, 290, 14, Color(1, 1, 1, .16f), 1.2f);
  label(c, f.mono(500), "ANXIETY / INDEX", 890, 288, 14, ink(.65f), ALIGN_LEFT, 2.f);
  const char* names[3] = {"未完成", "失误", "比较"};
  float vals[3] = {.86f, .62f, .94f};
  for (int i = 0; i < 3; ++i) {
    float y = 336.f + i * 58.f;
    label(c, f.sans(500), names[i], 890, y + 6, 26, ink(.88f), ALIGN_LEFT, 0.5f);
    c.rect(1010, y - 10, 300, 11, 5.5f, Color(1, 1, 1, .10f));
    c.rect(1010, y - 10, 300 * vals[i] * grow, 11, 5.5f, i == 1 ? coral(.8f) : gold(.9f));
    c.circle(1010 + 300 * vals[i] * grow, y - 4.5f, 5.5f, i == 1 ? coral(1.f) : gold(1.f));
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%d", (int)(vals[i] * 100));
    label(c, f.mono(500), buf, 1330, y + 4, 13, ink(.65f), ALIGN_LEFT, 0.5f);
  }
  c.popTransform();
  c.setAlpha(1);

  // time axis
  float ax = ease::inOutCubic(span(u, 2.6, 4.2));
  if (ax > .02f) {
    c.line(200, 720, 200 + 1300 * ax, 720, 2.5f, ink(.55f));
    int years[4] = {0, 10, 30, 50};
    for (int i = 0; i < 4; ++i) {
      float x = 200 + 1300 * (years[i] / 50.f);
      if (x > 200 + 1300 * ax) continue;
      c.line(x, 710, x, 730, 2, ink(.6f));
      char buf[8];
      std::snprintf(buf, sizeof(buf), "%d", years[i]);
      label(c, f.mono(500), buf, x, 756, 15, ink(.65f), ALIGN_CENTER, 0.5f);
    }
    label(c, f.mono(400), "YEARS", 1340, 754, 12, dim(.35f), ALIGN_RIGHT, 2.f);
  }
  // dust
  for (int i = 9; i >= 1; --i) c.circle(dotX, dotY, 3.f + i * 7.f, gold(.04f));
  c.circle(dotX, dotY, 4.5f, ink(1.f));
  label(c, f.mono(400), "A GRAIN OF DUST", dotX, dotY + 40, 12, dim(.45f), ALIGN_CENTER, 2.f);
}

static void motifTea(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  for (int i = 3; i >= 1; --i) c.circle(800, 470, 120.f + i * 50.f, gold(.012f));
  // saucer
  std::vector<Vec2> saucer = {{660, 596}, {940, 596}};
  poly(c, saucer, 2, ink(.35f));
  c.line(690, 612, 910, 612, 1, ink(.18f));
  // cup
  std::vector<Vec2> cup = {{704, 430}, {716, 545}, {740, 570}, {860, 570}, {884, 545}, {896, 430}};
  poly(c, cup, 4, ink(.88f));
  c.line(704, 430, 896, 430, 4, ink(.9f));
  c.polygon(cup, Color(0.80f, 0.62f, 0.38f, .10f));
  c.ring(916, 492, 38, 4, ink(.75f));
  // tea surface
  c.line(718, 440, 882, 440, 1, gold(.35f));
  // steam
  for (int k = 0; k < 3; ++k) {
    std::vector<Vec2> st;
    float baseX = 760.f + k * 38.f;
    for (int i = 0; i <= 22; ++i) {
      float q = (float)i / 22.f;
      float x = baseX + 12.f * std::sin(q * 5.2f + (float)u * 1.7f + k * 2.f) * q;
      float y = 404.f - 150.f * q;
      st.push_back({x, y});
    }
    poly(c, st, 2, ink(.16f + k * .03f));
  }
  // temperature gauge
  Vec2 g{1230, 300};
  c.ring(g.x, g.y, 78, 2.2f, ink(.5f));
  for (int i = 0; i <= 20; ++i) {
    float a = -PI * .5f + TAU * i / 20.f;
    float r0 = i % 5 == 0 ? 64.f : 70.f;
    c.line(g.x + std::cos(a) * r0, g.y + std::sin(a) * r0, g.x + std::cos(a) * 78,
           g.y + std::sin(a) * 78, 1.6f, ink(i % 5 == 0 ? .65f : .3f));
  }
  float mark = -PI * .5f + TAU * .68f;
  c.line(g.x + std::cos(mark) * 48, g.y + std::sin(mark) * 48, g.x + std::cos(mark) * 92,
         g.y + std::sin(mark) * 92, 3, coral(.85f));
  c.circle(g.x + std::cos(mark) * 92, g.y + std::sin(mark) * 92, 5, coral(.9f));
  label(c, f.sans(650), "65°", g.x, g.y + 10, 30, ink(.95f), ALIGN_CENTER, 0);
  label(c, f.mono(400), "TEMP", g.x, g.y + 108, 12, dim(.45f), ALIGN_CENTER, 2.f);
  label(c, f.mono(400), "TEA / 16:20", 710, 692, 12, dim(.4f), ALIGN_LEFT, 1.6f);
}

static void motifMoon(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  for (int i = 0; i < 55; ++i) {
    float x = hash11(i * 2.3f + 1.f) * 1600.f;
    float y = hash11(i * 5.7f + 4.f) * 620.f;
    float tw = .4f + .45f * hash11(i * 9.1f) * (.6f + .4f * std::sin((float)u * 1.3f + i));
    c.circle(x, y, 1.2f + hash11(i) * 2.f, ink(tw));
  }
  cloud(c, 290, 250, 105, Color(1, 1, 1, .06f));
  cloud(c, 730, 190, 70, Color(1, 1, 1, .05f));
  cloud(c, 1260, 320, 92, Color(1, 1, 1, .065f));
  // road
  std::vector<Vec2> road = {{0, 760}, {380, 724}, {820, 704}, {1220, 690}, {1600, 674}};
  poly(c, road, 4.5f, Color(0.55f, 0.55f, 0.50f, 1.f));
  for (int i = 0; i < 26; ++i) {
    float q0 = i / 26.f, q1 = q0 + .022f;
    Vec2 a = lerp2(road[0], road[1], q0);
    Vec2 b = lerp2(road[0], road[1], q1);
    // center dashes are approximated along the last two segments
    float x = 120.f + q0 * 1360.f;
    float y = 780.f - 90.f * q0;
    c.line(x, y, x + 22, y - 1.5f, 1.4f, ink(.22f));
  }
  // foreground silhouette
  std::vector<Vec2> fg = {{0, 842}, {360, 790}, {760, 812}, {1180, 782}, {1600, 802},
                          {1600, 900}, {0, 900}};
  c.polygon(fg, Color(0.008f, 0.018f, 0.022f, .92f));
  // small constellation
  Vec2 ca{360, 190}, cb{440, 250}, cc{400, 320};
  c.line(ca.x, ca.y, cb.x, cb.y, 1, ink(.16f));
  c.line(cb.x, cb.y, cc.x, cc.y, 1, ink(.16f));
  c.circle(ca.x, ca.y, 2.5f, ink(.6f));
  c.circle(cb.x, cb.y, 2.f, ink(.5f));
  c.circle(cc.x, cc.y, 3.f, gold(.6f));
  // walking figure
  float fx = 870 + 26 * std::sin((float)u * .35f);
  float fy = 680;
  c.circle(fx, fy - 66, 12, ink(.85f));
  c.line(fx, fy - 54, fx, fy - 18, 4, ink(.8f));
  float swing = std::sin((float)u * 3.2f) * 12;
  c.line(fx, fy - 18, fx - 12 + swing, fy, 3.5f, ink(.8f));
  c.line(fx, fy - 18, fx + 12 - swing, fy, 3.5f, ink(.8f));
  c.line(fx, fy - 42, fx + 14, fy - 26, 2, ink(.5f));
  label(c, f.mono(400), "LOOK UP", 150, 682, 12, dim(.38f), ALIGN_LEFT, 2.f);
}

static void motifRelease(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  float tension = 1.f - ease::inOutCubic(span(u, 2.2, 3.0));
  Vec2 top{560, 260}, bot{560, 650};
  Vec2 mid{760 - 150 * (1 - tension), 455};
  // bow limb
  std::vector<Vec2> bow;
  for (int i = 0; i <= 30; ++i) {
    float q = (float)i / 30.f;
    float x = 560.f + 210.f * std::sin(q * PI);
    float y = 260.f + 390.f * q;
    bow.push_back({x, y});
  }
  poly(c, bow, 7, gold(.12f));
  poly(c, bow, 4.2f, ink(.78f));
  // tension gauge
  c.rect(1040, 186, 220, 6, 3, Color(1, 1, 1, .10f));
  c.rect(1040, 186, 220 * tension, 6, 3, gold(.8f));
  c.circle(1040 + 220 * tension, 189, 5, gold(1.f));
  label(c, f.mono(400), "TENSION", 1040, 170, 11, dim(.5f), ALIGN_LEFT, 2.f);
  // string
  c.line(top.x, top.y, mid.x, mid.y, 2.2f, ink(.62f));
  c.line(mid.x, mid.y, bot.x, bot.y, 2.2f, ink(.62f));
  // tension ticks
  for (int i = 0; i < 7; ++i) {
    float q = (i + 1) / 8.f;
    Vec2 a = lerp2(top, mid, q);
    Vec2 b = lerp2(mid, bot, q);
    c.line(a.x - 10 - 8 * tension, a.y, a.x + 4, a.y, 1, gold(.25f * tension));
    c.line(b.x - 10 - 8 * tension, b.y, b.x + 4, b.y, 1, gold(.25f * tension));
  }
  if (tension < .65f) {
    for (int i = 0; i < 26; ++i) {
      float a = hash11(i * 4.1f) * TAU;
      float r = 40.f + 160.f * hash11(i * 7.3f) * (1 - tension);
      float px = mid.x + std::cos(a) * r;
      float py = mid.y + std::sin(a) * r;
      c.circle(px, py, 1.5f + hash11(i) * 1.6f, gold((1 - tension) * .35f));
    }
  }
  const char* items[3] = {"允许", "意外", "眼泪与沉默"};
  for (int i = 0; i < 3; ++i) {
    float a = smoothstepf(1.6f + i * .35f, 2.1f + i * .35f, (float)u);
    float x = 1060, y = 330 + i * 82;
    c.circle(x, y - 6, 3.5f, gold(a * .8f));
    c.line(x + 16, y - 6, x + 16 + 40 * a, y - 6, 1, ink(a * .25f));
    label(c, f.sans(500), items[i], x + 70, y + 2, 28, ink(a * .9f), ALIGN_LEFT, 0.5f);
  }
}

static void motifAccept(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  for (int i = 5; i >= 1; --i) c.circle(560, 500, 120.f + i * 30.f, gold(.012f));
  std::vector<Vec2> profile = {
      {430, 670}, {442, 572}, {460, 506}, {496, 454}, {544, 420}, {598, 410},
      {642, 430}, {668, 462}, {656, 492}, {682, 510}, {664, 538}, {628, 566}, {640, 670}};
  c.line(538, 670, 642, 670, 2, ink(.3f));
  std::vector<Vec2> mirror;
  for (auto& p : profile) mirror.push_back({p.x + 18, p.y + 5});
  poly(c, mirror, 1.8f, ink(.15f));
  std::vector<Vec2> first(profile.begin(), profile.begin() + 9);
  std::vector<Vec2> second(profile.begin() + 10, profile.end());
  poly(c, first, 4, ink(1.f));
  poly(c, second, 4, ink(1.f));
  std::vector<Vec2> arc;
  for (int i = 0; i <= 48; ++i) {
    float a = deg2rad(18.f + 314.f * i / 48.f);
    arc.push_back({590 + std::cos(a) * 225.f, 492 + std::sin(a) * 225.f});
  }
  poly(c, arc, 2.2f, gold(.5f));
  c.circle(592, 460, 4, ink(.7f));      // eye
  c.line(610, 526, 646, 530, 1.5f, ink(.35f)); // jaw hint
  float p = ease::outCubic(span(u, 2.2, 3.4));
  if (p > 0.01f) {
    c.line(640, 670, 640 + 500 * p, 670, 2.5f, ink(.45f));
    for (int i = 0; i < 5; ++i) {
      float x = 680 + i * 96;
      if (x < 640 + 500 * p) c.circle(x, 670, 3.5f, gold(.6f));
    }
    Vec2 tip{640 + 500 * p, 670};
    c.line(tip.x - 18, tip.y - 9, tip.x, tip.y, 2.5f, gold(.9f));
    c.line(tip.x - 18, tip.y + 9, tip.x, tip.y, 2.5f, gold(.9f));
  }
  label(c, f.mono(400), "SELF / CONTINUE", 430, 712, 12, dim(.45f), ALIGN_LEFT, 2.f);
}

static void motifOutro(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  double u = t - s.start;
  c.line(100, 700, 1500, 700, 1, ink(.12f));
  c.circle(1230, 620, 76, gold(.14f));
  c.ring(1230, 620, 120, 1.5f, gold(.25f));
  std::vector<Vec2> path = {{180, 760}, {520, 720}, {900, 706}, {1240, 690}};
  poly(c, path, 1.5f, ink(.16f));
  for (int i = 0; i < 9; ++i) {
    float x = 200.f + i * 150.f;
    float y = 760.f - i * 8.f;
    c.circle(x, y, 3.f, gold(.35f + .08f * std::sin((float)u + i)));
  }
  c.circle(1420, 700, 6, gold(.9f));
  c.ring(1420, 700, 16, 1.5f, gold(.35f));
}

// ---------------------------------------------------------------- camera
static CameraState cameraFor(const ScriptScene& s, double t) {
  double u = span(t, s.start, s.end);
  CameraState c;
  c.target = {0, 0, 0};
  c.fov = 34;
  c.nearZ = .05f; c.farZ = 60;
  if (s.type == "rush") {
    c.pos = {-0.30f + 0.55f * (float)u, 0.03f, 3.65f};
    c.target = {-0.08f + 0.16f * (float)u, 0.0f, 0.f};
  } else if (s.type == "arrive") {
    c.pos = {0.02f, 0.06f, 3.85f};
    c.target = {0.05f, 0.f, 0.f};
  } else if (s.type == "scenery") {
    c.pos = {-0.32f + 0.62f * (float)u, 0.08f, 3.55f};
    c.target = {-0.05f + 0.12f * (float)u, 0.f, 0.f};
  } else if (s.type == "river") {
    c.pos = {-0.22f + 0.42f * (float)u, -0.20f, 3.35f};
    c.target = {0.f, -0.08f, 0.f};
  } else if (s.type == "bank") {
    c.pos = {0.04f, -0.11f, 3.18f};
    c.target = {0.f, -0.04f, 0.f};
  } else if (s.type == "dust") {
    c.pos = {0.04f, 0.06f, 3.95f - 0.55f * (float)u};
    c.target = {0.f, -0.02f, 0.f};
  } else if (s.type == "tea") {
    c.pos = {0.16f, 0.02f, 3.02f};
    c.target = {0.16f, 0.f, -0.06f};
  } else if (s.type == "moon") {
    c.pos = {0.02f, 0.06f, 3.55f};
    c.target = {0.f, 0.24f, 0.f};
  } else if (s.type == "release") {
    c.pos = {-0.12f + 0.1f * (float)u, 0.04f, 3.45f};
    c.target = {0.f, 0.f, 0.f};
  } else if (s.type == "accept") {
    c.pos = {0.f, 0.03f, 3.6f - 0.35f * (float)u};
    c.target = {0.02f, 0.f, 0.f};
  } else {
    c.pos = {0.f, 0.05f, 3.4f};
    c.target = {0.f, 0.f, 0.f};
  }
  return c;
}

// ---------------------------------------------------------------- state / build
struct MotionState {
  Script script;
  std::unique_ptr<Canvas> gfx;
  std::unique_ptr<Canvas> grid;
  GLuint gfxTex = 0;
  GLuint gridTex = 0;
  int frame = -1;
  CameraState lastCamera;
};

static void style(SceneFrame& sc, double t) {
  sc.bg.deep = Color::hex(0x040609);
  sc.bg.mid = Color::hex(0x0A1A22);
  sc.bg.accent = Color::hex(0xC9A46A);
  sc.bg.intensity = 0.62f;
  sc.bg.speed = 0.16f;
  sc.bg.warp = 0.78f + 0.05f * std::sin((float)t * 0.04f);
  sc.bg.seed = 0.5f;
  sc.bg.streaks = 0.12f;
  sc.bg.glow = 0.34f;
}
static void addDust(SceneFrame& sc, double t) {
  for (int i = 0; i < 55; ++i) {
    float fi = (float)i;
    DustParticle d;
    d.pos = {(hash11(fi * 1.7f + 3.f) - .5f) * 3.6f,
             (hash11(fi * 3.3f + 11.f) - .5f) * 1.9f,
             (hash11(fi * 5.1f + 7.f) - .5f) * 2.4f};
    d.pos.x += .02f * std::sin((float)t * .18f + fi);
    d.pos.y += .015f * std::sin((float)t * .13f + fi * 2.f);
    d.size = .003f + .008f * hash11(fi * 9.1f);
    d.color = Color(.95f, .8f, .62f, .08f + .16f * hash11(fi * 4.7f));
    sc.dust.push_back(d);
  }
}

static void drawMotif(Canvas& c, FontManager& f, const ScriptScene& s, double t) {
  float a = fadeWindow(t, s.start + .04, s.end - .02, .55, .55);
  c.setAlpha(a);
  drawBackdrop(c);
  if (s.type == "rush") motifRush(c, f, s, t);
  else if (s.type == "arrive") motifArrive(c, f, s, t);
  else if (s.type == "scenery") motifScenery(c, f, s, t);
  else if (s.type == "river") motifRiver(c, f, s, t);
  else if (s.type == "bank") motifBank(c, f, s, t);
  else if (s.type == "dust") motifDust(c, f, s, t);
  else if (s.type == "tea") motifTea(c, f, s, t);
  else if (s.type == "moon") motifMoon(c, f, s, t);
  else if (s.type == "release") motifRelease(c, f, s, t);
  else if (s.type == "accept") motifAccept(c, f, s, t);
  else motifOutro(c, f, s, t);
  c.setAlpha(1.f);
}

static void buildScene(SceneFrame& sc, Studio& st, MotionState& state, double t) {
  const ScriptScene* scn = state.script.at(t);
  if (!scn) return;
  CameraState cam = cameraFor(*scn, t);
  sc.camera = cam;
  style(sc, t);

  // Grid layer behind everything.
  PanelDraw gp;
  gp.texture = state.gridTex;
  gp.size = {6.0f, 3.375f};
  gp.pos = {0, 0, -1.8f};
  gp.rot = {0, 0, 0};
  gp.shadow = 0;
  gp.opacity = 1.f;
  gp.tint = Color(1.30f, 1.30f, 1.30f);
  sc.panels.push_back(gp);

  // Dynamic 2D graphics layer, redrawn per output frame.
  int fi = (int)std::llround(t * state.script.fps);
  if (fi != state.frame || !state.gfxTex) {
    state.frame = fi;
    state.gfx->begin(1600, 900, 1.25f);
    drawMotif(*state.gfx, st.fonts, *scn, t);
    state.gfxTex = state.gfx->finish();
  }
  PanelDraw mp;
  mp.texture = state.gfxTex;
  mp.size = {5.6f, 3.15f};
  mp.pos = {0, 0, -0.12f};
  mp.rot = {0, 0, 0};
  mp.shadow = 0;
  mp.opacity = 1.f;
  mp.tint = Color(1.18f, 1.18f, 1.18f);
  sc.panels.push_back(mp);

  // 3D moon in the moon scene: parallaxes against the clouds in the 2D layer.
  if (scn->type == "moon") {
    RectDraw moon;
    moon.pos = {0.95f, 0.55f, -0.85f};
    moon.size = {0.30f, 0.30f};
    moon.radius = 0.15f;
    moon.color = Color::hex(0xF6E8CC);
    moon.billboard = true;
    sc.rects.push_back(moon);
    const Vec3 craters[3] = {{0.043f, 0.035f, 0.01f}, {-0.05f, -0.02f, 0.012f},
                             {0.01f, -0.055f, 0.014f}};
    const float craterR[3] = {0.022f, 0.016f, 0.019f};
    for (int i = 0; i < 3; ++i) {
      RectDraw cr;
      cr.pos = moon.pos + craters[i];
      cr.size = {craterR[i] * 2, craterR[i] * 2};
      cr.radius = craterR[i];
      cr.color = Color::hex(0xDCC49C, 0.55f);
      cr.billboard = true;
      sc.rects.push_back(cr);
    }
    GlowDraw gl;
    gl.pos = moon.pos;
    gl.size = {1.0f, 1.0f};
    gl.color = Color::hex(0xF2D9A8, 0.09f);
    gl.falloff = 2.2f;
    sc.glows.push_back(gl);
  }
  if (scn->type == "tea") {
    GlowDraw gl;
    gl.pos = {0.2f, -0.02f, -0.5f};
    gl.size = {1.8f, 1.2f};
    gl.color = Color::hex(0xE7B56F, 0.10f);
    gl.falloff = 2.2f;
    sc.glows.push_back(gl);
  }
  GlowDraw ambient;
  ambient.pos = {-0.75f, 0.05f, -1.45f};
  ambient.size = {3.6f, 3.6f};
  Color warm = (scn->type == "river" || scn->type == "moon") ? Color::hex(0x5C8C9A, .06f)
                                                             : Color::hex(0xC9A46A, .07f);
  ambient.color = warm;
  ambient.falloff = 1.6f;
  sc.glows.push_back(ambient);
  addDust(sc, t);
  sc.dof = false;
  sc.exposure = 1.30f;
  sc.bloom = 0.56f;
  sc.bloomThreshold = 0.9f;
  sc.vignette = 0.42f;
  sc.grain = 0.012f;
  sc.chroma = 0.0007f;
  sc.focus = 3.2f;
  state.lastCamera = cam;
}

// ---------------------------------------------------------------- overlay
static void drawMask(Canvas& c, const Script& s, double t, float W, float H) {
  Color dark = Color::hex(0x070D12, 0.90f);
  float maxR = std::sqrt(W * W + H * H) * 0.62f;
  for (size_t i = 1; i < s.scenes.size(); ++i) {
    double d = t - s.scenes[i].start;
    if (d < -0.25 || d > 0.40) continue;
    if (d < 0) {
      float p = smoothstepf(-0.25f, 0.f, (float)d);
      c.circle(W * .5f, H * .5f, maxR * p, dark);
    } else {
      float r = maxR * smoothstepf(0.f, 0.38f, (float)d);
      float R = maxR * 1.15f;
      if (r < R) c.ring(W * .5f, H * .5f, (R + r) * .5f, R - r, dark);
    }
  }
}

static void drawKeyword(Canvas& c, FontManager& f, Studio& s, const ScriptScene& scn, double t) {
  double u = t - scn.start;
  float W = (float)s.W, H = (float)s.H;
  float px = H * .074f;
  Font* key = f.sans(650);
  float x = W * .075f;
  float y = H * .535f;
  float a = fadeWindow(t, scn.start + .2, scn.end - .05, .6, .55);
  if (a <= 0) return;
  float p = ease::outCubic(span(u, .3, 1.0));
  float track = lerpf(8.f, 0.f, p);
  float tw = c.measure(key, scn.text, px, track);
  c.setAlpha(a);
  c.pushClip(x - 8, y - px * 1.12f, (tw + 20) * p, px * 1.45f);
  c.text(key, scn.text, x, y, px, ink(.96f), ALIGN_LEFT, track);
  c.popClip();
  // underline
  c.rect(x, y + px * .28f, 54 * p, 2, 1, gold(.55f));
  if (!scn.sub.empty()) {
    float sa = smoothstepf(.65f, 1.05f, (float)u) * a;
    c.setAlpha(sa);
    Font* sf = (scn.type == "scenery" || scn.type == "tea" || scn.type == "release")
                   ? f.serif()
                   : f.sans(500);
    c.text(sf, scn.sub, x + 2, y + px * .62f, px * .27f,
           scn.type == "scenery" ? ink(.82f) : ink(.78f), ALIGN_LEFT, 1.2f);
  }
  c.setAlpha(1.f);
}

static void drawOutro(Canvas& c, FontManager& f, Studio& s, const ScriptScene& scn, double t) {
  float a = fadeWindow(t, scn.start + .15, scn.end - .02, .8, .6);
  if (a <= 0) return;
  float in = ease::outCubic(span(t, scn.start + .15, scn.start + 1.3));
  c.setAlpha(a * in);
  float cx = s.W * .5f;
  c.text(f.serifItalic(), scn.text, cx, s.H * .50f, s.H * .12f, ink(.96f), ALIGN_CENTER, 0);
  c.text(f.sans(500), scn.sub, cx, s.H * .575f, s.H * .023f, ink(.72f), ALIGN_CENTER, 3.f);
  c.text(f.mono(400), "SLOW DOWN / A MOTION STUDY", cx, s.H * .63f, s.H * .011f, dim(.6f),
         ALIGN_CENTER, 2.f);
  c.rect(cx - 70, s.H * .665f, 140, 1, 0, gold(.4f));
  c.setAlpha(1.f);
}

static void drawOverlay(Canvas& c, Studio& s, MotionState& state, double t) {
  FontManager& f = s.fonts;
  const Script& sc = state.script;
  const ScriptScene* scn = sc.at(t);
  if (!scn) return;
  int idx = 0;
  for (int i = 0; i < (int)sc.scenes.size(); ++i)
    if (&sc.scenes[i] == scn) idx = i + 1;

  if (scn->type == "outro") {
    drawOutro(c, f, s, *scn, t);
  } else {
    float kx = s.W * .075f, ky = s.H * .535f;
    char sec[32];
    std::snprintf(sec, sizeof(sec), "SECTION %02d / %02d", idx, (int)sc.scenes.size());
    c.text(f.mono(400), sec, kx, ky - s.H * .072f, 11, gold(.55f), ALIGN_LEFT, 2.2f);
    c.line(kx, ky - s.H * .058f, kx + 42, ky - s.H * .058f, 1, gold(.35f));
    char big[8];
    std::snprintf(big, sizeof(big), "%02d", idx);
    c.text(f.sans(850), big, s.W - 58, s.H * .935f, s.H * .24f, Color(1, 1, 1, .07f),
           ALIGN_RIGHT, -10.f);
    drawKeyword(c, f, s, *scn, t);
  }

  drawMask(c, sc, t, (float)s.W, (float)s.H);

  float hud = fadeWindow(t, .7, sc.duration - .2, 1.0, 1.0);
  c.setAlpha(hud);
  c.text(f.sans(500), "LOOM / MOTION STUDY", 64, 64, 12, ink(.62f), ALIGN_LEFT, 2.4f);
  char right[24];
  std::snprintf(right, sizeof(right), "%02d / %02d", idx, (int)sc.scenes.size());
  c.text(f.mono(400), right, s.W - 64, 64, 12, dim(.65f), ALIGN_RIGHT, 1.4f);
  c.rect(64, s.H - 38, s.W - 128, 1, 0, Color(1, 1, 1, .09f));
  c.rect(64, s.H - 38, (s.W - 128) * std::min(1.f, (float)(t / sc.duration)), 1, 0, gold(.38f));
  frameMarks(c, (float)s.W, (float)s.H);
  c.setAlpha(1.f);

  if (t < .8) c.rect(0, 0, s.W, s.H, 0, Color(0, 0, 0, .92f * (1 - (float)(t / .8))));
  if (t > sc.duration - 1.4)
    c.rect(0, 0, s.W, s.H, 0, Color(0, 0, 0, .92f * span(t, sc.duration - 1.4, sc.duration)));
}

// ---------------------------------------------------------------- score
static void score(Music& m, const Script& s) {
  static const int CH[4][5] = {{38, 50, 53, 57, 60}, {34, 46, 50, 53, 57},
                               {29, 41, 45, 48, 52}, {36, 48, 52, 55, 62}};
  static const int ROOT[4] = {38, 34, 29, 36};
  static const int MEL[5] = {69, 72, 74, 77, 81};
  for (size_t i = 0; i < s.scenes.size(); ++i) {
    const ScriptScene& sc = s.scenes[i];
    int k = (int)i % 4;
    double dur = sc.end - sc.start;
    m.chord(sc.start, dur, {CH[k][0], CH[k][1], CH[k][2], CH[k][3], CH[k][4]},
            Inst::Pad, .82f, .5f);
    m.note(Inst::Sub, ROOT[k] - 12, sc.start, dur, .32f, 0.f);
    m.note(Inst::Pluck, MEL[i % 5], sc.start + .55, 2.4, .20f, (i % 2) ? .26f : -.26f);
    m.drum(Drum::Kick, sc.start, .26f);
    if (i > 0) m.whoosh(sc.start - .08, .55f);
  }
  m.shimmer(std::max(0.0, s.duration - 5.0), .25f);
}

} // namespace

Film makeMotion() {
  auto state = std::make_shared<MotionState>();
  const char* env = std::getenv("LOOM_SCRIPT");
  std::string path = env && *env ? env : "projects/motion_study.loom";
  if (!state->script.load(path)) {
    std::fprintf(stderr, "[motion] using fallback instead of %s\n", path.c_str());
    state->script.id = "motion-study";
    state->script.title = "慢一点";
    state->script.duration = 24;
    state->script.fps = 30;
    state->script.bpm = 80;
    ScriptScene sc;
    sc.type = "rush"; sc.start = 0; sc.end = 12; sc.text = "赶路"; sc.sub = "RUSH";
    state->script.scenes.push_back(sc);
    sc = ScriptScene();
    sc.type = "outro"; sc.start = 12; sc.end = 24; sc.text = "慢一点"; sc.sub = "给赶路的你";
    state->script.scenes.push_back(sc);
  }
  const Script& s = state->script;

  Film film;
  film.info = {s.id, s.title, 1920, 1080, s.fps, s.duration, s.bpm, 4, .5f};
  film.setup = [state](Studio& st) {
    state->gfx = std::make_unique<Canvas>();
    state->grid = std::make_unique<Canvas>();
    state->grid->begin(1600, 900, 1.0f);
    drawGrid(*state->grid);
    state->gridTex = state->grid->finish();
    (void)st;
  };
  film.build = [state](SceneFrame& sc, Studio& st, double t) {
    buildScene(sc, st, *state, t);
  };
  film.overlay = [state](Canvas& c, Studio& st, double t) {
    drawOverlay(c, st, *state, t);
  };
  film.score = [state](Music& m) { score(m, state->script); };
  return film;
}

} // namespace loom
