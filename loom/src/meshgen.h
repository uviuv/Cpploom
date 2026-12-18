// Loom Engine — procedural geometry.
#pragma once
#include "glutil.h"

namespace loom {

struct KnotOptions {
  float p = 2.f;
  float q = 3.f;
  int pathSegments = 1200;
  int tubeSegments = 56;
  float tubeRadius = 0.30f; // in curve units, before scale
  float scale = 0.42f;
  float ribFrequency = 96.f; // ribs per full path
  float ribAmplitude = 0.05f;
  int lobes = 7;
  float twist = 2.0f; // cross-section twist along the curve
  float lobeAmplitude = 0.06f;
};

MeshData makeTorusKnot(const KnotOptions& opt);
MeshData makeSphere(int segU, int segV, float radius);

} // namespace loom
