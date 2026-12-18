// Loom GFX — procedural geometry. Everything is generated in code; no model files.
#pragma once
#include "../src/core.h"
#include <functional>
#include <vector>

namespace loom::gfx {

struct Vertex {
  Vec3 pos;
  Vec3 normal{0, 1, 0};
  Vec4 tangent{1, 0, 0, 1};
  Vec2 uv;
  Vec3 color{1, 1, 1}; // linear vertex colour, multiplied into albedo (white = unchanged)
};

struct Geometry {
  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;

  void append(const Geometry& g, const Mat4& model = Mat4());
  void transform(const Mat4& m);
  void flip();            // negate normals and reverse winding
  void orientOutward();   // for closed surfaces: make normals point away from the centroid
  void computeTangents(); // per-vertex tangent frames from UVs
  // Per-vertex colouring: fn(pos, normal, uv) -> linear RGB. One mesh can hold unlimited colours.
  void paint(const std::function<Vec3(const Vec3&, const Vec3&, const Vec2&)>& fn);
  void tint(Vec3 c);      // multiply existing vertex colours
};

// Hard-surface primitives (three.js-compatible conventions).
Geometry roundedBox(float w, float h, float d, float r, int seg = 3);
Geometry torus(float majorRadius, float tubeRadius, int tubularSeg = 96, int radialSeg = 16);
Geometry cylinder(float radiusTop, float radiusBottom, float height, int seg = 64, bool caps = true);
Geometry sphere(float radius, int segU = 48, int segV = 24);

// Sculpted surfaces: fn(u,v) with u,v in [0,1].
struct SurfaceOptions {
  bool closedU = false;
  bool closedV = false;
  bool flip = false;
  bool orientOutward = false;
};
Geometry parametric(int uSeg, int vSeg, const std::function<Vec3(float, float)>& fn,
                    const SurfaceOptions& opt = {});
Geometry lathe(const std::vector<Vec2>& profile, int seg = 96, bool orientOutward = true);

} // namespace loom::gfx
