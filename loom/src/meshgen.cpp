#include "meshgen.h"

namespace loom {

static Vec3 knotCenter(float p, float q, float u) {
  float a = u * TAU;
  float r = 2.f + std::cos(q * a);
  return {r * std::cos(p * a), r * std::sin(p * a), std::sin(q * a)};
}

MeshData makeTorusKnot(const KnotOptions& opt) {
  MeshData mesh;
  const int nu = opt.pathSegments;
  const int nv = opt.tubeSegments;
  const float du = 1.f / (float)nu;

  // Centre frames via parallel transport.
  std::vector<Vec3> C((size_t)nu + 1);
  std::vector<Vec3> T((size_t)nu + 1), N((size_t)nu + 1), B((size_t)nu + 1);
  for (int i = 0; i <= nu; ++i) {
    float u = (float)i / (float)nu;
    C[i] = knotCenter(opt.p, opt.q, u);
    Vec3 t = normalize(knotCenter(opt.p, opt.q, u + du * .25f) -
                       knotCenter(opt.p, opt.q, u - du * .25f));
    T[i] = t;
  }
  Vec3 n = normalize(cross(T[0], Vec3(0, 0, 1)));
  if (length(n) < 0.1f) n = normalize(cross(T[0], Vec3(0, 1, 0)));
  for (int i = 0; i <= nu; ++i) {
    if (i > 0) {
      n = normalize(n - T[i] * dot(n, T[i]));
      if (length(n) < 0.1f) {
        n = normalize(cross(T[i], Vec3(0, 1, 0)));
        if (length(n) < 0.1f) n = normalize(cross(T[i], Vec3(1, 0, 0)));
      }
    }
    N[i] = n;
    B[i] = normalize(cross(T[i], N[i]));
  }

  // Grid of positions; seam columns/rows are duplicated.
  std::vector<Vec3> pos((size_t)(nu + 1) * (nv + 1));
  std::vector<float> uvs((size_t)(nu + 1) * (nv + 1) * 2);
  float maxRad = 0.0001f;
  for (int i = 0; i <= nu; ++i) {
    float u = (float)i / (float)nu;
    for (int j = 0; j <= nv; ++j) {
      float v = (float)j / (float)nv;
      float theta = v * TAU;
      float lobe = 1.f + opt.lobeAmplitude * std::cos(opt.lobes * theta + opt.twist * u * TAU);
      float rib = 1.f + opt.ribAmplitude * std::sin(opt.ribFrequency * u * TAU + theta * 1.5f);
      float rr = opt.tubeRadius * lobe * rib;
      Vec3 p = C[i] + N[i] * (std::cos(theta) * rr) + B[i] * (std::sin(theta) * rr);
      pos[(size_t)i * (nv + 1) + j] = p;
      uvs[((size_t)i * (nv + 1) + j) * 2 + 0] = u;
      uvs[((size_t)i * (nv + 1) + j) * 2 + 1] = v;
      maxRad = std::max(maxRad, length(p));
    }
  }
  float s = opt.scale / maxRad;
  for (auto& p : pos) p = p * s;

  // Indices.
  mesh.indices.reserve((size_t)nu * nv * 6);
  for (int i = 0; i < nu; ++i) {
    for (int j = 0; j < nv; ++j) {
      uint32_t a = (uint32_t)((size_t)i * (nv + 1) + j);
      uint32_t b = (uint32_t)((size_t)(i + 1) * (nv + 1) + j);
      uint32_t c = (uint32_t)((size_t)(i + 1) * (nv + 1) + j + 1);
      uint32_t d = (uint32_t)((size_t)i * (nv + 1) + j + 1);
      mesh.indices.push_back(a); mesh.indices.push_back(b); mesh.indices.push_back(c);
      mesh.indices.push_back(a); mesh.indices.push_back(c); mesh.indices.push_back(d);
    }
  }

  // Smooth normals by area-weighted accumulation.
  std::vector<Vec3> normals(pos.size());
  for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    uint32_t ia = mesh.indices[i], ib = mesh.indices[i + 1], ic = mesh.indices[i + 2];
    Vec3 fn = cross(pos[ib] - pos[ia], pos[ic] - pos[ia]);
    normals[ia] += fn;
    normals[ib] += fn;
    normals[ic] += fn;
  }
  for (auto& nn : normals) nn = normalize(nn);

  // Tangents from the path direction.
  mesh.vertices.resize(pos.size() * 11);
  for (int i = 0; i <= nu; ++i) {
    for (int j = 0; j <= nv; ++j) {
      size_t idx = (size_t)i * (nv + 1) + j;
      Vec3 p = pos[idx];
      Vec3 t;
      if (i == 0) t = pos[(size_t)1 * (nv + 1) + j] - p;
      else if (i == nu) t = p - pos[(size_t)(nu - 1) * (nv + 1) + j];
      else t = pos[(size_t)(i + 1) * (nv + 1) + j] - pos[(size_t)(i - 1) * (nv + 1) + j];
      t = normalize(t);
      Vec3 nn = normals[idx];
      float* v = &mesh.vertices[idx * 11];
      v[0] = p.x; v[1] = p.y; v[2] = p.z;
      v[3] = nn.x; v[4] = nn.y; v[5] = nn.z;
      v[6] = t.x; v[7] = t.y; v[8] = t.z;
      v[9] = uvs[idx * 2]; v[10] = uvs[idx * 2 + 1];
    }
  }
  return mesh;
}

MeshData makeSphere(int segU, int segV, float radius) {
  MeshData mesh;
  for (int y = 0; y <= segV; ++y) {
    float v = (float)y / segV;
    float phi = v * PI;
    for (int x = 0; x <= segU; ++x) {
      float u = (float)x / segU;
      float theta = u * TAU;
      Vec3 p{std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta)};
      Vec3 t{std::cos(theta), 0, -std::sin(theta)};
      float* vert = nullptr;
      mesh.vertices.resize(mesh.vertices.size() + 11);
      vert = &mesh.vertices[mesh.vertices.size() - 11];
      vert[0] = p.x * radius; vert[1] = p.y * radius; vert[2] = p.z * radius;
      vert[3] = p.x; vert[4] = p.y; vert[5] = p.z;
      vert[6] = t.x; vert[7] = t.y; vert[8] = t.z;
      vert[9] = u; vert[10] = v;
    }
  }
  for (int y = 0; y < segV; ++y) {
    for (int x = 0; x < segU; ++x) {
      uint32_t a = y * (segU + 1) + x;
      uint32_t b = (y + 1) * (segU + 1) + x;
      uint32_t c = (y + 1) * (segU + 1) + x + 1;
      uint32_t d = y * (segU + 1) + x + 1;
      mesh.indices.insert(mesh.indices.end(), {a, b, c, a, c, d});
    }
  }
  return mesh;
}

} // namespace loom
