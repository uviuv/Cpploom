#include "font.h"
#include <cstdio>
#include <vector>

namespace loom {

FontAtlas::FontAtlas(int pxSize, int dim) : pxSize_(pxSize), dim_(dim) {
  glGenTextures(1, &tex_);
  glBindTexture(GL_TEXTURE_2D, tex_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, dim_, dim_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  // A fully-white 8x8 block at the origin gives solid shapes a texel to sample.
  std::vector<uint8_t> white(8 * 8 * 4, 255);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 8, 8, GL_RGBA, GL_UNSIGNED_BYTE, white.data());
  glBindTexture(GL_TEXTURE_2D, 0);
  hasWhite_ = true;
}

FontAtlas::~FontAtlas() {
  if (tex_) glDeleteTextures(1, &tex_);
}

GLuint FontAtlas::texture() { return tex_; }

Glyph* FontAtlas::add(uint32_t cp, FT_Face face) {
  FT_Set_Pixel_Sizes(face, 0, (FT_UInt)pxSize_);
  if (FT_Load_Char(face, cp, FT_LOAD_RENDER | FT_LOAD_NO_HINTING | FT_LOAD_TARGET_NORMAL))
    return nullptr;
  FT_GlyphSlot g = face->glyph;
  int bw = (int)g->bitmap.width;
  int bh = (int)g->bitmap.rows;
  if (bw == 0 || bh == 0) {
    // Whitespace / combining glyph: cache metrics only.
    Glyph gl;
    gl.w = gl.h = 0;
    gl.advance = g->advance.x / 64.f;
    gl.bearingX = g->bitmap_left;
    gl.bearingY = g->bitmap_top;
    gl.glyphIndex = g->glyph_index;
    gl.texture = tex_;
    glyphs_[cp] = gl;
    return &glyphs_[cp];
  }
  const int pad = 2;
  if (penX_ + bw + pad > dim_) {
    penX_ = 8;
    penY_ += rowH_ + pad;
    rowH_ = 0;
  }
  if (penY_ + bh + pad > dim_) {
    std::fprintf(stderr, "[font] atlas %dpx full while adding U+%04X\n", pxSize_, cp);
    return nullptr;
  }
  int x = penX_, y = penY_;
  penX_ += bw + pad;
  rowH_ = std::max(rowH_, bh);

  std::vector<uint8_t> rgba((size_t)bw * bh * 4, 0);
  FT_Bitmap& bm = g->bitmap;
  if (bm.pixel_mode == FT_PIXEL_MODE_GRAY) {
    for (int yy = 0; yy < bh; ++yy) {
      const uint8_t* src = bm.buffer + yy * bm.pitch;
      uint8_t* dst = rgba.data() + (size_t)yy * bw * 4;
      for (int xx = 0; xx < bw; ++xx) {
        dst[xx * 4 + 0] = 255;
        dst[xx * 4 + 1] = 255;
        dst[xx * 4 + 2] = 255;
        dst[xx * 4 + 3] = src[xx];
      }
    }
  } else if (bm.pixel_mode == FT_PIXEL_MODE_MONO) {
    for (int yy = 0; yy < bh; ++yy) {
      const uint8_t* src = bm.buffer + yy * bm.pitch;
      for (int xx = 0; xx < bw; ++xx) {
        int bit = (src[xx >> 3] >> (7 - (xx & 7))) & 1;
        uint8_t* dst = rgba.data() + ((size_t)yy * bw + xx) * 4;
        dst[0] = dst[1] = dst[2] = 255;
        dst[3] = bit ? 255 : 0;
      }
    }
  } else {
    return nullptr;
  }
  glBindTexture(GL_TEXTURE_2D, tex_);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, bw, bh, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  Glyph gl;
  gl.u0 = (float)(x + 0.25f) / dim_;
  gl.v0 = (float)(y + 0.25f) / dim_;
  gl.u1 = (float)(x + bw - 0.25f) / dim_;
  gl.v1 = (float)(y + bh - 0.25f) / dim_;
  gl.w = bw;
  gl.h = bh;
  gl.bearingX = g->bitmap_left;
  gl.bearingY = g->bitmap_top;
  gl.advance = g->advance.x / 64.f;
  gl.glyphIndex = g->glyph_index;
  gl.texture = tex_;
  glyphs_[cp] = gl;
  return &glyphs_[cp];
}

Font::~Font() {
  atlases_.clear();
  if (face_) FT_Done_Face(face_);
}

bool Font::hasGlyph(uint32_t cp) const {
  if (!face_) return false;
  return FT_Get_Char_Index(face_, cp) != 0;
}

Glyph* Font::glyph(uint32_t cp, int pxSize, Font** usedFont) {
  int q = quantize(pxSize);
  if (!hasGlyph(cp)) {
    if (fallback_) return fallback_->glyph(cp, q, usedFont);
    if (usedFont) *usedFont = this;
    return nullptr;
  }
  auto& atlasPtr = atlases_[q];
  if (!atlasPtr) {
    // Large CJK runs need more than 1024²; 2048² holds ~500 glyphs at 86 px.
    int dim = q >= 64 ? 2048 : 1024;
    atlasPtr = std::make_unique<FontAtlas>(q, dim);
  }
  Glyph* g = atlasPtr->find(cp);
  if (!g) g = atlasPtr->add(cp, face_);
  if (!g && fallback_) return fallback_->glyph(cp, q, usedFont);
  if (usedFont) *usedFont = this;
  return g;
}

float Font::ascent(float px) const {
  if (!face_) return px * 0.8f;
  FT_Set_Pixel_Sizes(face_, 0, (FT_UInt)quantize((int)px));
  return face_->size->metrics.ascender / 64.f;
}
float Font::descent(float px) const {
  if (!face_) return px * 0.2f;
  FT_Set_Pixel_Sizes(face_, 0, (FT_UInt)quantize((int)px));
  return -face_->size->metrics.descender / 64.f;
}
float Font::lineGap(float px) const {
  if (!face_) return 0;
  FT_Set_Pixel_Sizes(face_, 0, (FT_UInt)quantize((int)px));
  return face_->size->metrics.height / 64.f;
}

// ------------------------------------------------------------------ manager
bool FontManager::init(const std::string& assetDir) {
  assetDir_ = assetDir;
  if (FT_Init_FreeType(&lib_)) {
    std::fprintf(stderr, "[font] FreeType init failed\n");
    return false;
  }
  auto openCJK = [&](const char* file, int idx, const char* label, bool bold) -> Font* {
    std::string path = std::string("/usr/share/fonts/opentype/noto/") + file;
    FT_Face face = nullptr;
    if (FT_New_Face(lib_, path.c_str(), idx, &face) != 0) {
      // Older distro layout fallback.
      path = std::string("/usr/share/fonts/truetype/noto/") + file;
      if (FT_New_Face(lib_, path.c_str(), idx, &face) != 0) return nullptr;
    }
    FT_Select_Charmap(face, FT_ENCODING_UNICODE);
    auto f = std::make_unique<Font>(face, label, bold ? 700 : 400, nullptr);
    Font* ptr = f.get();
    fonts_.push_back(std::move(f));
    return ptr;
  };
  cjkRegular_ = openCJK("NotoSansCJK-Regular.ttc", 2, "NotoSansCJKSC-Regular", false);
  cjkBold_ = openCJK("NotoSansCJK-Bold.ttc", 2, "NotoSansCJKSC-Bold", true);
  cjkSerifRegular_ = openCJK("NotoSerifCJK-Regular.ttc", 2, "NotoSerifCJKSC-Regular", false);
  cjkSerifBold_ = openCJK("NotoSerifCJK-Bold.ttc", 2, "NotoSerifCJKSC-Bold", true);
  if (!cjkRegular_) std::fprintf(stderr, "[font] warning: no CJK font found\n");
  std::printf("[loom] fonts: CJK=%s %s %s\n", cjkRegular_ ? "yes" : "no",
              cjkBold_ ? "bold" : "-", cjkSerifRegular_ ? "serif" : "-");
  return true;
}

Font* FontManager::makeFont(const std::string& path, int index, int weight,
                            const std::string& label, bool setWeightAxis,
                            bool setOpticalAxis, Font* fallback) {
  FT_Face face = nullptr;
  if (FT_New_Face(lib_, path.c_str(), index, &face) != 0) {
    std::fprintf(stderr, "[font] cannot open %s [%d]\n", path.c_str(), index);
    return nullptr;
  }
  FT_Select_Charmap(face, FT_ENCODING_UNICODE);
  FT_MM_Var* mm = nullptr;
  if ((setWeightAxis || setOpticalAxis) && FT_Get_MM_Var(face, &mm) == 0) {
    std::vector<FT_Fixed> coords(mm->num_axis);
    for (FT_UInt i = 0; i < mm->num_axis; ++i) coords[i] = mm->axis[i].def;
    for (FT_UInt i = 0; i < mm->num_axis; ++i) {
      std::string name = mm->axis[i].name;
      if (setWeightAxis && name == "Weight") {
        FT_Fixed v = (FT_Fixed)clampf((float)weight, (float)(mm->axis[i].minimum / 65536),
                                      (float)(mm->axis[i].maximum / 65536)) << 16;
        coords[i] = v;
      }
      if (setOpticalAxis && (name == "Optical size" || name == "OpticalSize")) {
        coords[i] = (FT_Fixed)mm->axis[i].maximum;
      }
    }
    FT_Set_Var_Design_Coordinates(face, mm->num_axis, coords.data());
    FT_Done_MM_Var(lib_, mm);
  }
  auto f = std::make_unique<Font>(face, label, weight, fallback);
  Font* ptr = f.get();
  fonts_.push_back(std::move(f));
  return ptr;
}

Font* FontManager::load(const std::string& file, int faceIndex, int weight,
                        const std::string& label) {
  std::string path = file;
  if (path[0] != '/') path = assetDir_ + "/" + file;
  auto f = makeFont(path, faceIndex, weight, label, true, true, nullptr);
  return f;
}

Font* FontManager::sans(int weight) {
  std::string key = "sans:" + std::to_string(weight);
  auto it = cache_.find(key);
  if (it != cache_.end()) return it->second;
  Font* cjk = weight >= 650 ? cjkBold_ : cjkRegular_;
  Font* f = makeFont(assetDir_ + "/Inter-Variable.ttf", 0, weight, "Inter-" + std::to_string(weight),
                     true, true, cjk);
  cache_[key] = f;
  return f;
}
Font* FontManager::serifItalic(int weight) {
  std::string key = "serifItalic:" + std::to_string(weight);
  auto it = cache_.find(key);
  if (it != cache_.end()) return it->second;
  Font* f = makeFont(assetDir_ + "/InstrumentSerif-Italic.ttf", 0, 400, "InstrumentSerif-Italic",
                     false, false, cjkSerifRegular_);
  cache_[key] = f;
  return f;
}
Font* FontManager::serif(int weight) {
  std::string key = "serif:" + std::to_string(weight);
  auto it = cache_.find(key);
  if (it != cache_.end()) return it->second;
  Font* cjk = weight >= 650 ? cjkSerifBold_ : cjkSerifRegular_;
  Font* f = makeFont(assetDir_ + "/InstrumentSerif-Regular.ttf", 0, 400, "InstrumentSerif",
                     false, false, cjk);
  cache_[key] = f;
  return f;
}
Font* FontManager::mono(int weight) {
  std::string key = "mono:" + std::to_string(weight);
  auto it = cache_.find(key);
  if (it != cache_.end()) return it->second;
  Font* f = makeFont(assetDir_ + "/JetBrainsMono-Variable.ttf", 0, weight,
                     "JetBrainsMono-" + std::to_string(weight), true, false, cjkRegular_);
  cache_[key] = f;
  return f;
}

// ------------------------------------------------------------------ layout
void layoutText(Font* font, const std::string& utf8, float px, float x, float baseline,
                float letterSpacing, std::vector<GlyphRun>& out, float rasterScale) {
  if (!font) return;
  int q = Font::quantize((int)std::lround(px * rasterScale));
  const char* s = utf8.c_str();
  float pen = x;
  Font* prevFont = nullptr;
  uint32_t prevGlyph = 0;
  bool first = true;
  while (*s) {
    uint32_t cp = utf8Decode(s);
    Font* used = font;
    Glyph* g = font->glyph(cp, q, &used);
    if (!g) continue;
    if (!first && used == prevFont && prevGlyph) {
      FT_Vector k;
      if (FT_Get_Kerning(used->face(), prevGlyph, g->glyphIndex, FT_KERNING_UNFITTED, &k) == 0)
        pen += k.x / 64.f / rasterScale;
    }
    GlyphRun run;
    run.font = used;
    run.glyph = g;
    run.cp = cp;
    run.x = pen;
    out.push_back(run);
    pen += g->advance / rasterScale + letterSpacing;
    prevFont = used;
    prevGlyph = g->glyphIndex;
    first = false;
  }
}

float measureText(Font* font, const std::string& utf8, float px, float letterSpacing,
                  float rasterScale) {
  if (!font) return 0;
  int q = Font::quantize((int)std::lround(px * rasterScale));
  const char* s = utf8.c_str();
  float pen = 0;
  Font* prevFont = nullptr;
  uint32_t prevGlyph = 0;
  bool first = true;
  while (*s) {
    uint32_t cp = utf8Decode(s);
    if (cp == '\n') { first = true; prevFont = nullptr; continue; }
    Font* used = font;
    Glyph* g = font->glyph(cp, q, &used);
    if (!g) continue;
    if (!first && used == prevFont && prevGlyph) {
      FT_Vector k;
      if (FT_Get_Kerning(used->face(), prevGlyph, g->glyphIndex, FT_KERNING_UNFITTED, &k) == 0)
        pen += k.x / 64.f / rasterScale;
    }
    pen += g->advance / rasterScale + letterSpacing;
    prevFont = used;
    prevGlyph = g->glyphIndex;
    first = false;
  }
  return pen;
}

} // namespace loom
