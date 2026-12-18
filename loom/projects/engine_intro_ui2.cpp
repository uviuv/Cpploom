#include "engine_intro_ui.h"
#include <cmath>

namespace loom {
namespace intro {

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

static void field(Canvas& c, FontManager& f, float x, float y, float w, float h,
                  const std::string& k, const std::string& v) {
  c.rect(x, y, w, h, 9, Color::hex(0x1C1C22));
  c.rectStroke(x, y, w, h, 9, Color(1, 1, 1, 0.06f), 1);
  c.text(mono(f, 400), k, x + 12, y + h * .5f + 5, 13, Color(1, 1, 1, 0.34f));
  c.text(mono(f, 500), v, x + w - 12, y + h * .5f + 5, 13, Color::hex(0xE6E6EC), ALIGN_RIGHT);
}

static void chip(Canvas& c, FontManager& f, float x, float y, float w, float h,
                 const std::string& s, bool active) {
  c.rect(x, y, w, h, h * .5f, active ? Color::hex(0xF3F1EC) : Color::hex(0x1D1D24));
  if (!active) c.rectStroke(x, y, w, h, h * .5f, Color(1, 1, 1, 0.09f), 1);
  c.text(sans(f, active ? 650 : 500), s, x + w * .5f, y + h * .5f + 6, 17,
         active ? INK : Color::hex(0xD0D0D8), ALIGN_CENTER);
}

// ---------------------------------------------------------------- inspector
void inspectorCard(Canvas& c, FontManager& f) {
  float W = INSPECT_W, H = INSPECT_H;
  c.rect(0, 0, W, H, 30, Color::hex(0x15151A));
  c.rectStroke(0, 0, W, H, 30, Color(1, 1, 1, 0.10f), 1.2f);
  label(c, f, "场景 3D", 34, 52, 21, Color::whiteC(), 650);
  label(c, f, "SCENE", W - 34, 50, 10, Color(1, 1, 1, 0.35f), 600, 2.f, ALIGN_RIGHT, true);
  c.line(0, 76, W, 76, 1, Color(1, 1, 1, 0.08f));

  // Segmented tabs.
  c.rect(30, 94, W - 60, 40, 12, Color::hex(0x1D1D24));
  c.rect(30 + (W - 60) * .5f, 94, (W - 60) * .5f, 40, 12, Color::hex(0x2C2C35));
  c.rectStroke(30 + (W - 60) * .5f, 94, (W - 60) * .5f, 40, 12, Color(1, 1, 1, 0.10f), 1);
  label(c, f, "自动跟随", 30 + (W - 60) * .25f, 120, 15, Color(1, 1, 1, 0.55f), 500, 0, ALIGN_CENTER);
  label(c, f, "手动定位", 30 + (W - 60) * .75f, 120, 15, Color::whiteC(), 600, 0, ALIGN_CENTER);

  // Preview.
  float px = 30, py = 154, pw = W - 60, ph = 242;
  c.rect(px, py, pw, ph, 16, Color::hex(0x0B0B0F));
  c.rectGradient(px + 1, py + 1, pw - 2, ph - 2, 15, Color::hex(0x3A0508), Color::hex(0x0C0B0E));
  softGlow(c, px + pw * .7f, py + ph * .3f, 120, Color::hex(0xFF3B16, 0.55f));
  logoMark(c, px + pw * .5f - 44, py + ph * .5f - 54, 88, Color::hex(0xFF7A3A));
  label(c, f, "拖动偏移", px + pw * .5f, py + ph - 18, 11, Color(1, 1, 1, 0.45f), 500, 0, ALIGN_CENTER);

  // Swatches.
  label(c, f, "材质色调", 30, 432, 12, Color(1, 1, 1, 0.42f), 600, 1.2f);
  Color sw[5] = {Color::hex(0x2B2B33), Color::hex(0xB8B0A2), Color::hex(0xFFC46B),
                 Color::hex(0xFF5A20), Color::hex(0x4C7DFF)};
  for (int i = 0; i < 5; ++i) {
    c.rect(30 + i * 66, 448, 46, 46, 10, sw[i]);
    if (i == 3) c.rectStroke(28, 446, 50, 50, 11, ACCENT2, 2);
  }

  // Transform fields.
  label(c, f, "旋转", 30, 532, 12, Color(1, 1, 1, 0.42f), 600, 1.2f);
  field(c, f, 30, 546, 155, 44, "X", "18°");
  field(c, f, 202, 546, 155, 44, "Y", "-6°");
  field(c, f, 374, 546, 155, 44, "Z", "0°");

  // Slider.
  label(c, f, "放大倍数", 30, 632, 12, Color(1, 1, 1, 0.42f), 600, 1.2f);
  label(c, f, "1.24×", W - 30, 632, 12, Color(1, 1, 1, 0.7f), 500, 0, ALIGN_RIGHT, true);
  c.rect(30, 648, W - 60, 4, 2, Color(1, 1, 1, 0.12f));
  c.rect(30, 648, (W - 60) * .62f, 4, 2, ACCENT2);
  c.circle(30 + (W - 60) * .62f, 650, 9, Color::whiteC());

  // Toggle.
  c.rect(30, 676, 44, 24, 12, GREEN);
  c.circle(64, 688, 9, Color::whiteC());
  label(c, f, "景深", 88, 693, 13, Color(1, 1, 1, 0.65f), 500);
  label(c, f, "LIVE", W - 30, 693, 10, Color::hex(0x8CFFC8), 600, 2.f, ALIGN_RIGHT, true);
}

// ---------------------------------------------------------------- toolbar
void toolbarCard(Canvas& c, FontManager& f) {
  float W = TOOLBAR_W, H = TOOLBAR_H;
  c.rect(4, 8, W - 8, H - 16, (H - 16) * .5f, Color(0, 0, 0, 0.35f));
  c.rect(0, 0, W, H, H * .5f, Color::hex(0x15151A));
  c.rectStroke(0, 0, W, H, H * .5f, Color(1, 1, 1, 0.12f), 1.5f);
  // Window picker.
  c.rect(18, 24, 300, H - 48, (H - 48) * .5f, Color::hex(0x27272F));
  iconScreen(c, 44, 58, 46, Color::hex(0xF0F0F4));
  label(c, f, "窗口", 106, 104, 25, Color::whiteC(), 600);
  label(c, f, "ENGINE_INTRO", 214, 104, 11, Color(1, 1, 1, 0.35f), 600, 1.4f, ALIGN_LEFT, true);

  // Icon buttons.
  float cy = H * .5f;
  c.ring(420, cy, 40, 2.5f, GREEN);
  iconMic(c, 398, cy - 24, 44, Color::hex(0x9AF0B9));
  iconScreen(c, 500, cy - 22, 46, Color(1, 1, 1, 0.55f));
  iconSpeaker(c, 586, cy - 22, 46, Color(1, 1, 1, 0.55f));
  for (int i = 0; i < 3; ++i) c.circle(678 + i * 13, cy, 4.5f, Color(1, 1, 1, 0.45f));

  // Render button.
  c.rect(930, 22, 286, H - 44, (H - 44) * .5f, Color::hex(0xFF3B30));
  c.rectStroke(930, 22, 286, H - 44, (H - 44) * .5f, Color(1, 1, 1, 0.18f), 1.5f);
  c.circle(978, cy, 13, Color::whiteC());
  label(c, f, "RENDER", 1008, cy + 10, 28, Color::whiteC(), 750, 1.5f);
  label(c, f, "1080 · 60", 1008, cy + 34, 12, Color(1, 1, 1, 0.72f), 500, 1.2f, ALIGN_LEFT, true);
  iconGrid(c, 1188, cy - 13, 26, Color(1, 1, 1, 0.75f));
}

// ---------------------------------------------------------------- audio
void audioCard(Canvas& c, FontManager& f) {
  float W = AUDIO_W, H = AUDIO_H;
  c.rect(0, 0, W, H, 30, Color::hex(0x121217));
  c.rectStroke(0, 0, W, H, 30, Color(1, 1, 1, 0.10f), 1.2f);
  label(c, f, "AUDIO / engine_intro.wav", 44, 52, 17, Color::whiteC(), 600);
  label(c, f, "SYNTHESIZED IN C++  ·  120 BPM  ·  A MINOR  ·  48 kHz", W - 44, 50, 10,
        Color(1, 1, 1, 0.38f), 550, 1.5f, ALIGN_RIGHT, true);
  c.line(0, 74, W, 74, 1, Color(1, 1, 1, 0.08f));

  float x0 = 64, x1 = W - 64, wy = 300, top = 112, bot = 500;
  // Bar grid.
  for (int s = 0; s <= 32; s += 2) {
    float x = x0 + (x1 - x0) * s / 32.f;
    c.line(x, top, x, bot, s % 8 == 0 ? 1.2f : 0.7f, Color(1, 1, 1, s % 8 == 0 ? 0.12f : 0.055f));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "00:%02d", s);
    if (s % 4 == 0) c.text(mono(f, 400), buf, x + 6, 98, 11, Color(1, 1, 1, 0.28f));
  }
  // Waveform.
  int bars = 300;
  unsigned int rng = 0x9E3779B9u;
  float prevH = 0;
  for (int i = 0; i < bars; ++i) {
    float u = (float)i / (bars - 1);
    float x = x0 + (x1 - x0) * u;
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    float rnd = (float)(rng & 0xffff) / 65535.f;
    float beat = std::exp(-fractf(u * 64.f) * 5.f);
    float sect = 0.35f + 0.65f * smoothstepf(0.12f, 0.25f, u) * (1.f - smoothstepf(0.9f, 0.98f, u));
    float hgt = (0.15f + 0.85f * (0.45f * beat + 0.35f * rnd + 0.2f * prevH)) * sect;
    prevH = hgt;
    float bh = 12.f + hgt * 150.f;
    Color col = mix(Color::hex(0xFF7A2F), Color::hex(0xFF3B30), u);
    c.rect(x - 2, wy - bh, 4, bh * 2, 2, Color(col.r, col.g, col.b, 0.55f));
    if (i % 3 == 0) c.rect(x - 1, wy - bh * .75f, 2, bh * 1.5f, 1, Color(1, 0.92f, 0.82f, 0.25f));
  }
  // SFX lane.
  label(c, f, "SFX", x0, 546, 10, Color(1, 1, 1, 0.35f), 600, 2.f, ALIGN_LEFT, true);
  c.line(x0 + 60, 542, x1, 542, 1, Color(1, 1, 1, 0.08f));
  for (int i = 0; i < 9; ++i) {
    float u = 0.08f + i * 0.105f;
    float x = x0 + (x1 - x0) * u;
    c.rect(x, 532, 4 + (i % 3) * 10, 16, 5, Color::hex(0xFFC46B, 0.55f));
  }
  // Playhead.
  float ph = x0 + (x1 - x0) * (19.2f / 32.f);
  c.rect(ph - 1, top - 20, 2, bot - top + 36, 1, Color::hex(0xFF5A20));
  c.circle(ph, top - 24, 7, Color::hex(0xFF5A20));
  c.rect(ph + 8, top - 36, 76, 24, 6, Color::hex(0xFF5A20));
  label(c, f, "00:19.2", ph + 46, top - 19, 11, Color::whiteC(), 600, 0.5f, ALIGN_CENTER, true);
  label(c, f, "MUSIC", x0, 580, 10, Color(1, 1, 1, 0.3f), 600, 2.f, ALIGN_LEFT, true);
  label(c, f, "48 kHz / 16-bit stereo  ·  LOOP 32.0s", x1, 580, 10, Color(1, 1, 1, 0.3f), 500,
        1.2f, ALIGN_RIGHT, true);
  label(c, f, "120 BPM GRID  ·  BEAT-LOCKED KEYFRAMES", x0, 612, 10, Color::hex(0xFFC46B, 0.75f), 600,
        1.8f, ALIGN_LEFT, true);
}

// ---------------------------------------------------------------- timeline
static void clip(Canvas& c, FontManager& f, float x, float y, float w, float h, Color col,
                 const std::string& title, const std::string& sub, bool wave = false) {
  c.rect(x, y, w, h, 8, Color(col.r * .35f, col.g * .35f, col.b * .35f, 1));
  c.rect(x, y, w, h, 8, Color(col.r, col.g, col.b, 0.35f));
  c.rectStroke(x, y, w, h, 8, Color(col.r, col.g, col.b, 0.55f), 1);
  c.rect(x + 10, y + 8, 3, h - 16, 1.5f, col);
  c.text(sans(f, 550), title, x + 20, y + 24, 13, Color(1, 1, 1, 0.85f));
  if (!sub.empty()) c.text(mono(f, 400), sub, x + 20, y + h - 10, 9, Color(1, 1, 1, 0.45f));
  if (wave) {
    for (int i = 0; i < (int)(w / 5); ++i) {
      float hh = 4 + 10 * std::fabs(std::sin(i * 1.7f)) * (0.4f + 0.6f * std::sin(i * .31f + 1.f));
      hh = std::min(hh, h * .4f);
      c.rect(x + 8 + i * 5, y + h * .5f - hh * .5f, 2, hh, 1, Color(1, 1, 1, 0.28f));
    }
  }
}

void timelineCard(Canvas& c, FontManager& f) {
  float W = TIMELINE_W, H = TIMELINE_H;
  c.rect(0, 0, W, H, 24, Color::hex(0x0E0E12));
  c.rectStroke(0, 0, W, H, 24, Color(1, 1, 1, 0.08f), 1.2f);
  // Top bar.
  c.circle(34, 30, 6, Color::hex(0xFF5F57));
  c.circle(54, 30, 6, Color::hex(0xFEBC2E));
  c.circle(74, 30, 6, Color::hex(0x28C840));
  label(c, f, "loom  /  engine_intro.loom", 120, 36, 14, Color::hex(0xD5D5DE), 550, 0.5f, ALIGN_LEFT, true);
  c.rect(560, 16, 92, 30, 8, Color::hex(0x27272F));
  label(c, f, "TIMELINE", 606, 36, 10, Color(1, 1, 1, 0.65f), 600, 1.2f, ALIGN_CENTER, true);
  c.rect(662, 16, 68, 30, 8, Color::hex(0x1A1A20));
  label(c, f, "GRAPH", 696, 36, 10, Color(1, 1, 1, 0.35f), 600, 1.2f, ALIGN_CENTER, true);
  label(c, f, "120 BPM", W - 420, 36, 11, Color(1, 1, 1, 0.4f), 500, 1.2f, ALIGN_LEFT, true);
  c.rect(W - 178, 14, 144, 32, 8, Color::hex(0xFF3B30));
  label(c, f, "EXPORT  1080", W - 110, 36, 11, Color::whiteC(), 700, 1.2f, ALIGN_CENTER, true);
  c.line(0, 58, W, 58, 1, Color(1, 1, 1, 0.08f));

  // Media bin.
  float bx = 24, by = 74, bw = 330, bh = 520;
  c.rect(bx, by, bw, bh, 14, Color::hex(0x141419));
  label(c, f, "素材库", bx + 18, by + 30, 14, Color(1, 1, 1, 0.75f), 600);
  label(c, f, "12 ITEMS", bx + bw - 18, by + 28, 9, Color(1, 1, 1, 0.28f), 500, 1.2f, ALIGN_RIGHT, true);
  const Color tileCols[6] = {Color::hex(0x3C0508), Color::hex(0x101B3C), Color::hex(0x231A33),
                             Color::hex(0x2C1A10), Color::hex(0x0E2A28), Color::hex(0x2A1030)};
  for (int i = 0; i < 6; ++i) {
    float tx = bx + 18 + (i % 2) * 152, ty = by + 50 + (i / 2) * 140;
    c.rect(tx, ty, 140, 96, 8, tileCols[i]);
    c.rectGradient(tx, ty, 140, 96, 8, Color(tileCols[i].r * 1.4f, tileCols[i].g * 1.4f, tileCols[i].b * 1.4f, 1), Color(0.02f, 0.02f, 0.03f, 1));
    if (i % 3 == 0) c.text(sans(f, 850), "LOOM", tx + 12, ty + 64, 30, Color(1, 1, 1, 0.8f), ALIGN_LEFT, -2);
    else logoMark(c, tx + 48, ty + 22, 44, Color(1, 1, 1, 0.4f));
    c.text(mono(f, 400), i % 2 ? "knot_02" : "hero_01", tx + 8, ty + 112, 10, Color(1, 1, 1, 0.4f));
    c.text(mono(f, 400), "00:0" + std::to_string(i + 2), tx + 132, ty + 112, 9,
           Color(1, 1, 1, 0.25f), ALIGN_RIGHT);
  }
  label(c, f, "MEDIA", bx + 18, by + bh - 16, 9, Color(1, 1, 1, 0.25f), 600, 1.8f, ALIGN_LEFT, true);

  // Viewer.
  float vx = 374, vy = 74, vw = 1010, vh = 520;
  c.rect(vx, vy, vw, vh, 14, Color::hex(0x0A0A0D));
  c.rectStroke(vx, vy, vw, vh, 14, Color(1, 1, 1, 0.06f), 1);
  c.rect(vx + 24, vy + 40, vw - 48, 420, 10, Color::hex(0x050507));
  // Mini frame.
  float fx = vx + 130, fy = vy + 62, fw = 750, fh = 376;
  c.rect(fx, fy, fw, fh, 6, Color::hex(0x2A0407));
  c.rectGradient(fx, fy, fw, fh, 6, Color::hex(0x4A0508), Color::hex(0x09090C));
  c.circle(fx + fw * .78f, fy + fh * .25f, 120, Color::hex(0xFF3B16, 0.10f));
  c.text(sans(f, 900), "LOOM", fx + 48, fy + 210, 90, Color::hex(0xFFF6EC), ALIGN_LEFT, -5);
  c.text(f.serifItalic(), "motion, written.", fx + 52, fy + 258, 28, Color::hex(0xFFD9BE, 0.9f));
  c.circle(fx + fw - 100, fy + 190, 34, Color::hex(0xFF4A14, 0.8f));
  c.circle(fx + fw - 100, fy + 190, 10, Color::hex(0xFFF0E0));
  // Safe frame.
  c.rectStroke(fx + 20, fy + 20, fw - 40, fh - 40, 2, Color(1, 1, 1, 0.12f), 1);
  label(c, f, "00:00:18:12", vx + 24, vh + vy - 18, 11, Color(1, 1, 1, 0.5f), 500, 0.8f, ALIGN_LEFT, true);
  label(c, f, "4K  ·  60 FPS  ·  PREVIEW", vx + vw - 24, vh + vy - 18, 10, Color(1, 1, 1, 0.3f), 500,
        1.2f, ALIGN_RIGHT, true);
  // Transport row.
  c.circle(vx + 300, vy + 488, 26, Color(1, 1, 1, 0.10f));
  iconChevron(c, vx + 292, vy + 476, 16, Color::whiteC(), -1);
  c.circle(vx + 364, vy + 488, 30, ACCENT);
  iconPlay(c, vx + 354, vy + 472, 28, Color::whiteC());
  c.circle(vx + 428, vy + 488, 26, Color(1, 1, 1, 0.10f));
  iconChevron(c, vx + 422, vy + 476, 16, Color::whiteC(), 1);
  c.rect(vx + 490, vy + 492, 470, 3, 1.5f, Color(1, 1, 1, 0.16f));
  c.rect(vx + 490, vy + 492, 300, 3, 1.5f, ACCENT);
  c.circle(vx + 790, vy + 493, 6, ACCENT);

  // Inspector.
  float ix = 1396, iy = 74, iw = 680, ih = 520;
  c.rect(ix, iy, iw, ih, 14, Color::hex(0x141419));
  label(c, f, "全片设置", ix + 20, iy + 32, 15, Color(1, 1, 1, 0.78f), 600);
  label(c, f, "GLOBAL", ix + iw - 20, iy + 30, 9, Color(1, 1, 1, 0.28f), 500, 1.6f, ALIGN_RIGHT, true);
  const char* rows[5][2] = {{"分辨率", "1080p · 1920×1080"}, {"帧率", "60 FPS"},
                            {"背景", "流光丝绸 / 深红"}, {"景深", "ON  ·  5 samples"},
                            {"输出", "H.264  ·  HIGH"}};
  for (int i = 0; i < 5; ++i) {
    float y = iy + 62 + i * 52;
    label(c, f, rows[i][0], ix + 20, y, 12, Color(1, 1, 1, 0.38f), 500);
    c.rect(ix + 150, y - 20, iw - 170, 38, 8, Color::hex(0x1C1C23));
    label(c, f, rows[i][1], ix + 168, y + 5, 12, Color(1, 1, 1, 0.68f), 500, 0.5f, ALIGN_LEFT, true);
  }
  // Accent panel.
  c.rect(ix + 20, iy + 336, iw - 40, 154, 12, Color::hex(0x211016));
  c.rectStroke(ix + 20, iy + 336, iw - 40, 154, 12, Color::hex(0xFF3B30, 0.35f), 1.2f);
  label(c, f, "渲染队列", ix + 42, iy + 370, 13, Color::hex(0xFFB8A8), 600);
  label(c, f, "engine_intro  ·  1080p60", ix + 42, iy + 400, 11, Color(1, 1, 1, 0.45f), 500, 0.5f, ALIGN_LEFT, true);
  c.rect(ix + 42, iy + 434, iw - 84, 8, 4, Color(1, 1, 1, 0.10f));
  c.rect(ix + 42, iy + 434, (iw - 84) * .16f, 8, 4, Color::hex(0xFFC46B, 0.6f));
  c.text(mono(f, 500), "QUEUED", ix + iw - 42, iy + 426, 12, Color(1, 1, 1, 0.55f), ALIGN_RIGHT);
  label(c, f, "GPU · 0 / 1920 FRAMES", ix + 42, iy + 474, 9, Color(1, 1, 1, 0.3f), 500, 1.2f,
        ALIGN_LEFT, true);

  // Timeline area.
  float tx = 24, ty = 610, tw = W - 48, th = 540;
  c.rect(tx, ty, tw, th, 14, Color::hex(0x121217));
  label(c, f, "时间轴", tx + 18, ty + 30, 14, Color(1, 1, 1, 0.75f), 600);
  label(c, f, "00:00:18:12  /  00:00:32:00", tx + tw - 18, ty + 28, 10, Color(1, 1, 1, 0.32f),
        500, 0.6f, ALIGN_RIGHT, true);
  // Ruler.
  float rx = tx + 170, rw = tw - 196;
  c.rect(tx + 12, ty + 56, tw - 24, 40, 8, Color::hex(0x18181E));
  for (int s = 0; s <= 32; s += 2) {
    float x = rx + rw * s / 32.f;
    c.line(x, ty + 58, x, ty + 70, 1, Color(1, 1, 1, s % 8 == 0 ? 0.2f : 0.08f));
    if (s % 4 == 0) {
      std::string lbl = "0:" + std::string(s < 10 ? "0" : "") + std::to_string(s);
      c.text(mono(f, 400), lbl, x + 5, ty + 84, 10, Color(1, 1, 1, 0.32f));
    }
  }
  // Tracks.
  const char* trackNames[4] = {"字幕", "主轨道", "音频", "3D 场景"};
  float trackY[4] = {ty + 116, ty + 220, ty + 324, ty + 428};
  for (int i = 0; i < 4; ++i) {
    c.rect(tx + 12, trackY[i], tw - 24, 96, 8, Color(1, 1, 1, 0.025f));
    c.line(tx + 12, trackY[i] + 96, tx + tw - 12, trackY[i] + 96, 1, Color(1, 1, 1, 0.05f));
    label(c, f, trackNames[i], tx + 24, trackY[i] + 34, 12, Color(1, 1, 1, 0.5f), 500);
    label(c, f, i == 2 ? "WAV" : "LAYER", tx + 24, trackY[i] + 54, 8, Color(1, 1, 1, 0.22f), 500, 1.f,
          ALIGN_LEFT, true);
  }
  float t0 = rx, scale = rw / 32.f;
  auto xAt = [&](float s) { return t0 + s * scale; };
  clip(c, f, xAt(0.3f), trackY[0] + 12, xAt(5.6f) - xAt(0.3f), 66, Color::hex(0xFF6A3A), "标题：代码即画面", "00:00.3 – 00:05.6");
  clip(c, f, xAt(8.3f), trackY[0] + 12, xAt(13.f) - xAt(8.3f), 66, Color::hex(0xFF6A3A), "字幕：一体两面", "00:08.3 – 00:13.0");
  clip(c, f, xAt(17.5f), trackY[0] + 12, xAt(22.f) - xAt(17.5f), 66, Color::hex(0xFFC46B), "字幕：运动模糊", "00:17.5 – 00:22.0");
  clip(c, f, xAt(26.5f), trackY[0] + 12, xAt(30.f) - xAt(26.5f), 66, Color::hex(0xFFC46B), "字幕：从代码到成片", "00:26.5 – 00:30.0");
  clip(c, f, xAt(4.f), trackY[1] + 10, xAt(8.5f) - xAt(4.f), 76, Color::hex(0x4C7DFF), "代码 · 蓝图", "4.5s");
  clip(c, f, xAt(8.5f), trackY[1] + 10, xAt(13.f) - xAt(8.5f), 76, Color::hex(0x2C6BFF), "主视觉 · 3D", "4.5s");
  clip(c, f, xAt(13.f), trackY[1] + 10, xAt(17.5f) - xAt(13.f), 76, Color::hex(0xFF3B30), "运动 · 8K", "4.5s");
  clip(c, f, xAt(22.f), trackY[1] + 10, xAt(26.5f) - xAt(22.f), 76, Color::hex(0x4C7DFF), "编辑器 UI", "4.5s");
  clip(c, f, xAt(4.f), trackY[2] + 14, xAt(30.f) - xAt(4.f), 68, Color::hex(0x3A8F6A), "engine_intro.wav", "26.0s", true);
  clip(c, f, xAt(8.5f), trackY[3] + 14, xAt(17.5f) - xAt(8.5f), 68, Color::hex(0x7E5BFF), "3D 场景 · 铜结", "9.0s");
  clip(c, f, xAt(17.5f), trackY[3] + 14, xAt(26.5f) - xAt(17.5f), 68, Color::hex(0x7E5BFF), "3D 场景 · 主视觉", "9.0s");
  clip(c, f, xAt(26.5f), trackY[3] + 14, xAt(32.f) - xAt(26.5f), 68, Color::hex(0x7E5BFF), "3D 场景 · 片尾", "5.5s");

  // Playhead.
  float phx = xAt(18.0f);
  c.rect(phx - 1, ty + 48, 2, th - 64, 1, Color::hex(0xFF5A20));
  c.polygon({{phx - 7, ty + 48}, {phx + 7, ty + 48}, {phx, ty + 58}}, Color::hex(0xFF5A20));
  label(c, f, "PLAYHEAD", phx + 10, ty + 66, 8, Color::hex(0xFFA080), 600, 1.f, ALIGN_LEFT, true);

  // Bottom status.
  c.line(0, H - 18, W, H - 18, 1, Color(1, 1, 1, 0.05f));
}

// ---------------------------------------------------------------- settings
void settingsCard(Canvas& c, FontManager& f) {
  float W = SETTINGS_W, H = SETTINGS_H;
  c.rect(0, 0, W, H, 30, Color::hex(0x15151A));
  c.rectStroke(0, 0, W, H, 30, Color(1, 1, 1, 0.10f), 1.2f);
  label(c, f, "导出设置", 40, 56, 24, Color::whiteC(), 650);
  label(c, f, "EXPORT", W - 40, 54, 10, Color(1, 1, 1, 0.35f), 600, 2.f, ALIGN_RIGHT, true);
  c.line(0, 82, W, 82, 1, Color(1, 1, 1, 0.08f));

  label(c, f, "分辨率", 40, 132, 13, Color(1, 1, 1, 0.45f), 600, 1.2f);
  chip(c, f, 40, 150, 170, 46, "1080p", true);
  chip(c, f, 222, 150, 170, 46, "1440p", false);
  chip(c, f, 404, 150, 170, 46, "4K", false);

  label(c, f, "帧率", 40, 240, 13, Color(1, 1, 1, 0.45f), 600, 1.2f);
  chip(c, f, 40, 258, 120, 46, "30", false);
  chip(c, f, 172, 258, 120, 46, "60", true);
  label(c, f, "编码", 340, 240, 13, Color(1, 1, 1, 0.45f), 600, 1.2f);
  chip(c, f, 340, 258, 140, 46, "H.264", true);
  chip(c, f, 492, 258, 140, 46, "HEVC", false);

  label(c, f, "画质", 40, 348, 13, Color(1, 1, 1, 0.45f), 600, 1.2f);
  chip(c, f, 40, 366, 170, 46, "体积优先", false);
  chip(c, f, 222, 366, 170, 46, "高质量", false);
  chip(c, f, 404, 366, 170, 46, "极致", true);

  c.line(40, 444, W - 40, 444, 1, Color(1, 1, 1, 0.08f));
  label(c, f, "视频  H.264 / yuv420p / CRF 16", 40, 480, 12, Color(1, 1, 1, 0.42f), 500);
  label(c, f, "音频  AAC / 48 kHz / Stereo", 40, 506, 12, Color(1, 1, 1, 0.42f), 500);
  label(c, f, "输出  out/engine_intro.mp4", 40, 532, 12, Color(1, 1, 1, 0.42f), 500, 0.5f, ALIGN_LEFT, true);

  c.rect(40, 566, W - 80, 70, 16, Color::hex(0xFF3B30));
  c.rectStroke(40, 566, W - 80, 70, 16, Color(1, 1, 1, 0.16f), 1.4f);
  label(c, f, "开始渲染", W * .5f, 610, 22, Color::whiteC(), 700, 1.f, ALIGN_CENTER);
  iconPlay(c, W - 120, 592, 16, Color::whiteC());

  c.rect(40, 660, W - 80, 12, 6, Color(1, 1, 1, 0.08f));
  label(c, f, "RENDER QUEUE", 40, 700, 9, Color(1, 1, 1, 0.3f), 600, 1.6f, ALIGN_LEFT, true);
  label(c, f, "GPU", W - 40, 700, 9, Color(1, 1, 1, 0.35f), 600, 1.4f, ALIGN_RIGHT, true);

  c.text(sans(f, 900), "1080", W - 50, 430, 110, Color(1, 1, 1, 0.035f), ALIGN_RIGHT, -4);
}

} // namespace intro
} // namespace loom
