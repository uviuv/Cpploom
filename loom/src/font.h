// Loom Engine — FreeType text engine with lazily packed glyph atlases.
#pragma once
#include "core.h"
#include "glutil.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include <memory>
#include <string>
#include <unordered_map>

namespace loom {

struct Glyph {
  float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
  int w = 0, h = 0;
  int bearingX = 0, bearingY = 0; // pixels, y-up from baseline
  float advance = 0;
  uint32_t glyphIndex = 0;
  GLuint texture = 0;
};

class FontAtlas {
 public:
  FontAtlas(int pxSize, int dim);
  ~FontAtlas();
  int pxSize() const { return pxSize_; }
  Glyph* find(uint32_t cp) {
    auto it = glyphs_.find(cp);
    return it == glyphs_.end() ? nullptr : &it->second;
  }
  // Returns null if the atlas is full.
  Glyph* add(uint32_t cp, FT_Face face);
  GLuint texture();
  bool empty() const { return glyphs_.empty(); }

 private:
  int pxSize_;
  int dim_;
  int penX_ = 8, penY_ = 8, rowH_ = 0;
  GLuint tex_ = 0;
  std::unordered_map<uint32_t, Glyph> glyphs_;
  bool hasWhite_ = false;
};

class Font {
 public:
  Font(FT_Face face, const std::string& label, int weight, Font* fallback = nullptr)
      : face_(face), label_(label), weight_(weight), fallback_(fallback) {}
  ~Font();
  FT_Face face() const { return face_; }
  const std::string& label() const { return label_; }
  int weight() const { return weight_; }
  Font* fallback() const { return fallback_; }
  void setFallback(Font* f) { fallback_ = f; }

  // Finds (rasterising on demand) a glyph at approximately pxSize.
  // May fall back to another font; `usedFont` returns the font that supplied it.
  Glyph* glyph(uint32_t cp, int pxSize, Font** usedFont = nullptr);
  bool hasGlyph(uint32_t cp) const;
  static int quantize(int px) {
    static const int buckets[] = {8, 10, 12, 14, 16, 18, 20, 22, 24, 27, 30, 34, 38, 42,
                                  48, 54, 60, 68, 76, 86, 96, 108, 120, 136, 152, 170, 190,
                                  212, 238, 266, 298};
    for (int b : buckets) if (px <= b) return b;
    return 298;
  }
  float ascent(float px) const;
  float descent(float px) const;
  float lineGap(float px) const;

 private:
  FT_Face face_;
  std::string label_;
  int weight_;
  Font* fallback_;
  std::unordered_map<int, std::unique_ptr<FontAtlas>> atlases_;
};

class FontManager {
 public:
  bool init(const std::string& assetDir);
  Font* load(const std::string& file, int faceIndex, int weight, const std::string& label);
  // Latin UI face (Inter variable) with CJK fallback.
  Font* sans(int weight);
  // Latin display serif italic (Instrument Serif) with serif CJK fallback.
  Font* serifItalic(int weight = 400);
  Font* serif(int weight = 400);
  // Monospace for code (JetBrains Mono) with CJK fallback.
  Font* mono(int weight = 400);
  const std::string& assetDir() const { return assetDir_; }
  FT_Library ft() const { return lib_; }

 private:
  Font* makeFont(const std::string& path, int index, int weight, const std::string& label,
                 bool setWeightAxis, bool setOpticalAxis, Font* fallback);
  FT_Library lib_ = nullptr;
  std::string assetDir_;
  std::vector<std::unique_ptr<Font>> fonts_;
  std::unordered_map<std::string, Font*> cache_;
  Font* cjkRegular_ = nullptr;
  Font* cjkBold_ = nullptr;
  Font* cjkSerifRegular_ = nullptr;
  Font* cjkSerifBold_ = nullptr;
};

// UTF-8 helpers for layout.
struct GlyphRun {
  Font* font = nullptr;
  Glyph* glyph = nullptr;
  uint32_t cp = 0;
  float x = 0;
};
float measureText(Font* font, const std::string& utf8, float px, float letterSpacing = 0,
                  float rasterScale = 1.f);
void layoutText(Font* font, const std::string& utf8, float px, float x, float baseline,
                float letterSpacing, std::vector<GlyphRun>& out, float rasterScale = 1.f);

} // namespace loom
