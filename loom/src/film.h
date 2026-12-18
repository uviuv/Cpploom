// Loom Engine — film API: the authoring surface for projects.
#pragma once
#include "canvas.h"
#include "font.h"
#include "renderer.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace loom {

struct FilmInfo {
  std::string id = "untitled";
  std::string title = "Untitled";
  int width = 1920;
  int height = 1080;
  double fps = 60.0;
  double duration = 30.0;
  double bpm = 120.0;
  int samples = 5;       // temporal subframes (motion blur + AA)
  float shutter = 0.5f;  // fraction of the frame interval
};

class Studio {
 public:
  Studio(Renderer& renderer, FontManager& fonts, int width, int height)
      : renderer(renderer), fonts(fonts), W(width), H(height) {}
  Renderer& renderer;
  FontManager& fonts;
  int W, H;

  // Build a canvas once; returns its texture. Contents are cached.
  GLuint canvas(const std::string& name, int w, int h, float scale,
                const std::function<void(Canvas&)>& draw);
  GLuint canvas(const std::string& name) const;
  // Create a one-off solid rounded texture (for animated fills, badges...).
  GLuint solid(const std::string& name, int px, Color color, float radius = 0.f);
  int knot(const KnotOptions& opt);
  int sphere(int segU = 48, int segV = 32, float radius = 1.f);
  Vec2 project(Vec3 world, const CameraState& cam) const {
    return projectPoint(cam, world, (float)W / (float)H, W, H);
  }

 private:
  std::vector<std::unique_ptr<Canvas>> canvases_;
  std::unordered_map<std::string, GLuint> named_;
  int knotMesh_ = -1;
  int sphereMesh_ = -1;
};

// Gentle helpers used by projects.
inline float beatOf(double t, double bpm) { return (float)(t * bpm / 60.0); }
inline float beatPulse(double t, double bpm, float sharpness = 7.f) {
  float b = fractf(beatOf(t, bpm));
  return std::exp(-b * sharpness);
}
inline float barPulse(double t, double bpm, float sharpness = 5.f) {
  float b = fractf((float)(t * bpm / 240.0));
  return std::exp(-b * sharpness);
}
inline float kickEnv(double t, double bpm) { return beatPulse(t, bpm, 9.f); }

struct Film {
  FilmInfo info;
  std::function<void(Studio&)> setup;
  std::function<void(SceneFrame&, Studio&, double)> build;
  std::function<void(Canvas&, Studio&, double)> overlay;
  // Optional score; may be empty.
  std::function<void(class Music&)> score;
};

// Projects.
Film makeEngineIntro();
Film makeHello();
Film makeScriptDemo();
Film makePoem();
Film makeMotion();

} // namespace loom
