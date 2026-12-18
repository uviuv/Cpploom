// UI artwork for the Loom engine film — every pixel is drawn by code.
#pragma once
#include "canvas.h"
#include "font.h"

namespace loom {
namespace intro {

extern const Color CREAM;
extern const Color INK;
extern const Color INK2;
extern const Color MUTED;
extern const Color ACCENT;
extern const Color ACCENT2;
extern const Color GLASS;
extern const Color GLASS2;
extern const Color LINEC;
extern const Color CYAN;
extern const Color GREEN;

// Shared iconography ------------------------------------------------------
void logoMark(Canvas& c, float x, float y, float s, Color col);
void iconPlay(Canvas& c, float x, float y, float s, Color col);
void iconPlus(Canvas& c, float x, float y, float s, Color col);
void iconShare(Canvas& c, float x, float y, float s, Color col);
void iconMic(Canvas& c, float x, float y, float s, Color col);
void iconScreen(Canvas& c, float x, float y, float s, Color col);
void iconSpeaker(Canvas& c, float x, float y, float s, Color col);
void iconChevron(Canvas& c, float x, float y, float s, Color col, int dir);
void iconSliders(Canvas& c, float x, float y, float s, Color col);
void iconGrid(Canvas& c, float x, float y, float s, Color col);
void iconGear(Canvas& c, float x, float y, float s, Color col);
void iconCursor(Canvas& c, float x, float y, float s, float click, Color col);

// Panels ------------------------------------------------------------------
constexpr int HERO_W = 1400, HERO_H = 880;
void heroCard(Canvas& c, FontManager& f);

constexpr int CODE_W = 1500, CODE_H = 940;
void codeCard(Canvas& c, FontManager& f);

constexpr int PREVIEW_W = 1280, PREVIEW_H = 820;
void previewCard(Canvas& c, FontManager& f);

constexpr int INSPECT_W = 560, INSPECT_H = 720;
void inspectorCard(Canvas& c, FontManager& f);

constexpr int TOOLBAR_W = 1240, TOOLBAR_H = 200;
void toolbarCard(Canvas& c, FontManager& f);

constexpr int AUDIO_W = 1800, AUDIO_H = 640;
void audioCard(Canvas& c, FontManager& f);

constexpr int TIMELINE_W = 2100, TIMELINE_H = 1180;
void timelineCard(Canvas& c, FontManager& f);

constexpr int SETTINGS_W = 980, SETTINGS_H = 720;
void settingsCard(Canvas& c, FontManager& f);

// Small helpers used by the film.
void captionPill(Canvas& c, FontManager& f, const std::string& cn, const std::string& en,
                 float cx, float y, float alpha);
void cornerLabel(Canvas& c, FontManager& f, const std::string& left, const std::string& right,
                 int w, int h, float alpha);

} // namespace intro
} // namespace loom
