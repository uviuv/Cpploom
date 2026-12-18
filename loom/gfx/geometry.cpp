// Loom GFX — procedural geometry generators.
#include "geometry.h"
#include <algorithm>
#include <cmath>

namespace loom::gfx {

// ---------------------------------------------------------------- transforms
static void mat3FromMat4(const Mat4& m, float a[9]) { // column-major upper-left 3x3
  for (int c = 0; c < 3; ++c)
    for (int r = 0; r < 3; ++r) a[c * 3 + r] = m.m[c * 4 + r];
}
static void normalMat3(const Mat4& m, float out[9]) { // inverse-transpose, column-major
  float a[9];
  mat3FromMat4(m, a);
  float c00 = a[4] * a[8] - a[5] * a[7], c01 = a[5] * a[6] - a[3] * a[8], c02 = a[3] * a[7] - a[4] * a[6];
  float c10 = a[7] * a[2] - a[8] * a[1], c11 = a[8] * a[0] - a[6] * a[2], c12 = a[6] * a[1] - a[7] * a[0];
  float c20 = a[1] * a[5] - a[2] * a[4], c21 = a[2] * a[3] - a[0] * a[5], c22 = a[0] * a[4] - a[1] * a[3];
  float det = a[0] * c00 + a[1] * c01 + a[2] * c02;
  if (std::abs(det) < 1e-12f) {
    for (int i = 0; i < 9; ++i) out[i] = (i % 4 == 0) ? 1.f : 0.f;
    return;
  }
  float id = 1.f / det;
  // inverse = adj/det ; transpose of inverse = cofactor matrix / det (column-major layout)
  float inv[9] = {c00 * id, c10 * id, c20 * id, c01 * id, c11 * id, c21 * id, c02 * id, c12 * id, c22 * id};
  // transpose inv (row-major of inv^T in column-major): out[col*3+row] = inv[row*3+col]
  for (int c = 0; c < 3; ++c)
    for (int r = 0; r < 3; ++r) out[c * 3 + r] = inv[r * 3 + c];
}

void Geometry::transform(const Mat4& m) {
  float nm[9], a[9];
  normalMat3(m, nm);
  mat3FromMat4(m, a);
  for (auto& v : vertices) {
    v.pos = m.point(v.pos);
    v.normal = normalize(Vec3(nm[0] * v.normal.x + nm[3] * v.normal.y + nm[6] * v.normal.z,
                              nm[1] * v.normal.x + nm[4] * v.normal.y + nm[7] * v.normal.z,
                              nm[2] * v.normal.x + nm[5] * v.normal.y + nm[8] * v.normal.z));
    Vec3 t(a[0] * v.tangent.x + a[3] * v.tangent.y + a[6] * v.tangent.z,
           a[1] * v.tangent.x + a[4] * v.tangent.y + a[7] * v.tangent.z,
           a[2] * v.tangent.x + a[5] * v.tangent.y + a[8] * v.tangent.z);
    if (length(t) > 1e-8f) { t = normalize(t); v.tangent.x = t.x; v.tangent.y = t.y; v.tangent.z = t.z; }
  }
}

void Geometry::append(const Geometry& g, const Mat4& model) {
  Geometry t = g;
  t.transform(model);
  uint32_t base = (uint32_t)vertices.size();
  vertices.insert(vertices.end(), t.vertices.begin(), t.vertices.end());
  for (uint32_t i : t.indices) indices.push_back(base + i);
}

void Geometry::flip() {
  for (auto& v : vertices) v.normal = -v.normal;
  for (size_t i = 0; i + 2 < indices.size(); i += 3) std::swap(indices[i + 1], indices[i + 2]);
}

void Geometry::paint(const std::function<Vec3(const Vec3&, const Vec3&, const Vec2&)>& fn) {
  for (auto& v : vertices) v.color = fn(v.pos, v.normal, v.uv);
}

void Geometry::tint(Vec3 c) {
  for (auto& v : vertices) v.color = v.color * c;
}

void Geometry::orientOutward() {
  if (vertices.empty()) return;
  Vec3 c(0, 0, 0);
  for (const auto& v : vertices) c += v.pos;
  c = c / (float)vertices.size();
  double s = 0;
  for (const auto& v : vertices) s += dot(v.normal, v.pos - c);
  if (s < 0) flip();
}

void Geometry::computeTangents() {
  std::vector<Vec3> tan(vertices.size(), Vec3(0, 0, 0)), bit(vertices.size(), Vec3(0, 0, 0));
  for (size_t i = 0; i + 2 < indices.size(); i += 3) {
    uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
    const Vertex &v0 = vertices[i0], &v1 = vertices[i1], &v2 = vertices[i2];
    Vec3 e1 = v1.pos - v0.pos, e2 = v2.pos - v0.pos;
    float du1 = v1.uv.x - v0.uv.x, dv1 = v1.uv.y - v0.uv.y;
    float du2 = v2.uv.x - v0.uv.x, dv2 = v2.uv.y - v0.uv.y;
    float det = du1 * dv2 - du2 * dv1;
    if (std::abs(det) < 1e-12f) continue;
    float r = 1.f / det;
    Vec3 t = (e1 * dv2 - e2 * dv1) * r, b = (e2 * du1 - e1 * du2) * r;
    tan[i0] += t; tan[i1] += t; tan[i2] += t;
    bit[i0] += b; bit[i1] += b; bit[i2] += b;
  }
  for (size_t i = 0; i < vertices.size(); ++i) {
    const Vec3& n = vertices[i].normal;
    Vec3 t = tan[i] - n * dot(n, tan[i]);
    if (length(t) < 1e-8f) {
      Vec3 ax = std::abs(n.y) < 0.99f ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
      t = cross(ax, n);
    }
    t = normalize(t);
    float w = dot(cross(n, t), bit[i]) < 0 ? -1.f : 1.f;
    vertices[i].tangent = Vec4(t, w);
  }
}

// ---------------------------------------------------------------- helpers
static inline uint32_t gridIndex(int i, int j, int cols) { return (uint32_t)(j * cols + i); }

static void addGrid(Geometry& g, const std::vector<Vec3>& pos, const std::vector<Vec3>& nrm,
                    const std::vector<Vec2>& uv, int cols, int rows) {
  uint32_t base = (uint32_t)g.vertices.size();
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i) {
      size_t k = (size_t)j * cols + i;
      Vertex v;
      v.pos = pos[k];
      v.normal = nrm[k];
      v.uv = uv[k];
      g.vertices.push_back(v);
    }
  for (int j = 0; j + 1 < rows; ++j)
    for (int i = 0; i + 1 < cols; ++i) {
      uint32_t a = base + gridIndex(i, j, cols), b = base + gridIndex(i + 1, j, cols);
      uint32_t c = base + gridIndex(i + 1, j + 1, cols), d = base + gridIndex(i, j + 1, cols);
      g.indices.push_back(a); g.indices.push_back(b); g.indices.push_back(d);
      g.indices.push_back(b); g.indices.push_back(c); g.indices.push_back(d);
    }
}

// ---------------------------------------------------------------- primitives
Geometry roundedBox(float w, float h, float d, float r, int seg) {
  Geometry g;
  Vec3 half(w * .5f, h * .5f, d * .5f);
  r = clampf(r, 0.f, std::min(half.x, std::min(half.y, half.z)));
  Vec3 inner(half.x - r, half.y - r, half.z - r);
  const int n = std::max(1, seg);
  const int cols = n + 1;
  for (int face = 0; face < 6; ++face) {
    int axis = face / 2;
    float sgn = (face % 2) ? -1.f : 1.f;
    int ua = (axis + 1) % 3, va = (axis + 2) % 3;
    std::vector<Vec3> pos((size_t)cols * cols), nrm((size_t)cols * cols);
    std::vector<Vec2> uv((size_t)cols * cols);
    for (int j = 0; j < cols; ++j)
      for (int i = 0; i < cols; ++i) {
        float t1 = (float)i / n * 2.f - 1.f, t2 = (float)j / n * 2.f - 1.f;
        float p[3];
        float hv[3] = {half.x, half.y, half.z};
        p[axis] = sgn * hv[axis];
        p[ua] = t1 * hv[ua];
        p[va] = t2 * hv[va];
        Vec3 pp(p[0], p[1], p[2]);
        Vec3 q(clampf(pp.x, -inner.x, inner.x), clampf(pp.y, -inner.y, inner.y), clampf(pp.z, -inner.z, inner.z));
        Vec3 nn;
        if (r > 1e-6f) {
          nn = normalize(pp - q);
          pp = q + nn * r;
        } else {
          nn = Vec3(0, 0, 0);
          if (axis == 0) nn.x = sgn; else if (axis == 1) nn.y = sgn; else nn.z = sgn;
        }
        size_t k = (size_t)j * cols + i;
        pos[k] = pp; nrm[k] = nn; uv[k] = Vec2(t1 * .5f + .5f, t2 * .5f + .5f);
      }
    addGrid(g, pos, nrm, uv, cols, cols);
  }
  return g;
}

Geometry torus(float R, float r, int tubularSeg, int radialSeg) {
  Geometry g;
  const int cols = tubularSeg + 1, rows = radialSeg + 1;
  std::vector<Vec3> pos((size_t)cols * rows), nrm((size_t)cols * rows);
  std::vector<Vec2> uv((size_t)cols * rows);
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i) {
      float u = (float)i / tubularSeg * TAU, v = (float)j / radialSeg * TAU;
      float cu = std::cos(u), su = std::sin(u), cv = std::cos(v), sv = std::sin(v);
      size_t k = (size_t)j * cols + i;
      pos[k] = Vec3((R + r * cv) * cu, (R + r * cv) * su, r * sv);
      nrm[k] = Vec3(cv * cu, cv * su, sv);
      uv[k] = Vec2((float)i / tubularSeg, (float)j / radialSeg);
    }
  addGrid(g, pos, nrm, uv, cols, rows);
  return g;
}

Geometry cylinder(float radiusTop, float radiusBottom, float height, int seg, bool caps) {
  Geometry g;
  float hh = height * .5f;
  float drdy = (radiusTop - radiusBottom) / std::max(height, 1e-6f);
  // side
  {
    int cols = seg + 1, rows = 2;
    std::vector<Vec3> pos((size_t)cols * rows), nrm((size_t)cols * rows);
    std::vector<Vec2> uv((size_t)cols * rows);
    for (int j = 0; j < rows; ++j)
      for (int i = 0; i < cols; ++i) {
        float th = (float)i / seg * TAU;
        float rad = j == 0 ? radiusTop : radiusBottom, y = j == 0 ? hh : -hh;
        float c = std::cos(th), s = std::sin(th);
        size_t k = (size_t)j * cols + i;
        pos[k] = Vec3(rad * c, y, rad * s);
        nrm[k] = normalize(Vec3(c, -drdy, s));
        uv[k] = Vec2((float)i / seg, (float)j);
      }
    addGrid(g, pos, nrm, uv, cols, rows);
  }
  auto cap = [&](float rad, float y, float ny) {
    if (!caps || rad <= 1e-6f) return;
    uint32_t center = (uint32_t)g.vertices.size();
    Vertex c;
    c.pos = Vec3(0, y, 0); c.normal = Vec3(0, ny, 0); c.uv = Vec2(.5f, .5f);
    g.vertices.push_back(c);
    for (int i = 0; i <= seg; ++i) {
      float th = (float)i / seg * TAU;
      Vertex v;
      v.pos = Vec3(rad * std::cos(th), y, rad * std::sin(th));
      v.normal = Vec3(0, ny, 0);
      v.uv = Vec2(.5f + .5f * std::cos(th), .5f + .5f * std::sin(th));
      g.vertices.push_back(v);
    }
    for (int i = 0; i < seg; ++i) {
      g.indices.push_back(center);
      g.indices.push_back(center + 1 + i);
      g.indices.push_back(center + 2 + i);
    }
  };
  cap(radiusTop, hh, 1.f);
  cap(radiusBottom, -hh, -1.f);
  return g;
}

Geometry sphere(float radius, int segU, int segV) {
  Geometry g;
  const int cols = segU + 1, rows = segV + 1;
  std::vector<Vec3> pos((size_t)cols * rows), nrm((size_t)cols * rows);
  std::vector<Vec2> uv((size_t)cols * rows);
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i) {
      float u = (float)i / segU, v = (float)j / segV;
      float th = u * TAU, ph = v * PI;
      Vec3 n(std::sin(ph) * std::cos(th), std::cos(ph), std::sin(ph) * std::sin(th));
      size_t k = (size_t)j * cols + i;
      pos[k] = n * radius; nrm[k] = n; uv[k] = Vec2(u, v);
    }
  addGrid(g, pos, nrm, uv, cols, rows);
  return g;
}

Geometry parametric(int uSeg, int vSeg, const std::function<Vec3(float, float)>& fn,
                    const SurfaceOptions& opt) {
  Geometry g;
  const int cols = uSeg + 1, rows = vSeg + 1;
  std::vector<Vec3> p((size_t)cols * rows);
  auto eval = [&](int i, int j) -> Vec3 {
    float u = (float)i / uSeg, v = (float)j / vSeg;
    if (opt.closedU && i == uSeg) u = 0.f;
    if (opt.closedV && j == vSeg) v = 0.f;
    return fn(u, v);
  };
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i) p[(size_t)j * cols + i] = eval(i, j);
  auto at = [&](int i, int j) -> Vec3 {
    if (opt.closedU) i = ((i % uSeg) + uSeg) % uSeg;
    else i = std::max(0, std::min(uSeg, i));
    if (opt.closedV) j = ((j % vSeg) + vSeg) % vSeg;
    else j = std::max(0, std::min(vSeg, j));
    return p[(size_t)j * cols + i];
  };
  std::vector<Vec3> nrm((size_t)cols * rows);
  std::vector<Vec2> uv((size_t)cols * rows);
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i) {
      Vec3 du = at(i + 1, j) - at(i - 1, j), dv = at(i, j + 1) - at(i, j - 1);
      Vec3 n = cross(du, dv);
      if (length(n) < 1e-12f) n = Vec3(0, 1, 0);
      n = normalize(n);
      if (opt.flip) n = -n;
      size_t k = (size_t)j * cols + i;
      nrm[k] = n;
      uv[k] = Vec2((float)i / uSeg, (float)j / vSeg);
    }
  addGrid(g, p, nrm, uv, cols, rows);
  if (opt.orientOutward) g.orientOutward();
  return g;
}

Geometry lathe(const std::vector<Vec2>& profile, int seg, bool orientOutward) {
  SurfaceOptions opt;
  opt.closedU = true;
  opt.orientOutward = orientOutward;
  int rows = std::max(3, (int)(profile.size() - 1) * 2);
  return parametric(seg, rows, [&](float u, float v) {
    float t = v * (float)(profile.size() - 1);
    int i = std::min((int)t, (int)profile.size() - 2);
    float f = t - (float)i;
    float rad = lerpf(profile[i].x, profile[i + 1].x, f);
    float y = lerpf(profile[i].y, profile[i + 1].y, f);
    float th = u * TAU;
    return Vec3(rad * std::cos(th), y, rad * std::sin(th));
  }, opt);
}

} // namespace loom::gfx
