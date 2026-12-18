#include "film.h"
#include <cstdio>

namespace loom {

GLuint Studio::canvas(const std::string& name, int w, int h, float scale,
                      const std::function<void(Canvas&)>& draw) {
  auto it = named_.find(name);
  if (it != named_.end()) return it->second;
  auto c = std::make_unique<Canvas>();
  c->begin(w, h, scale);
  if (draw) draw(*c);
  GLuint tex = c->finish();
  named_[name] = tex;
  canvases_.push_back(std::move(c));
  return tex;
}

GLuint Studio::canvas(const std::string& name) const {
  auto it = named_.find(name);
  return it == named_.end() ? 0 : it->second;
}

GLuint Studio::solid(const std::string& name, int px, Color color, float radius) {
  return canvas(name, px, px, 1.f, [&](Canvas& c) {
    c.rect(0, 0, (float)px, (float)px, radius, color);
  });
}

int Studio::knot(const KnotOptions& opt) {
  if (knotMesh_ >= 0) return knotMesh_;
  knotMesh_ = renderer.addMesh(makeTorusKnot(opt));
  return knotMesh_;
}

int Studio::sphere(int segU, int segV, float radius) {
  if (sphereMesh_ >= 0) return sphereMesh_;
  sphereMesh_ = renderer.addMesh(makeSphere(segU, segV, radius));
  return sphereMesh_;
}

} // namespace loom
