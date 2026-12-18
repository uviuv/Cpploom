// Loom GFX — procedural studio environment + image-based lighting (PMREM equivalent).
// A scene's "RoomEnvironment" is a list of emissive softbox rectangles around the origin.
// The map is rendered to a cubemap, then filtered into:
//   irradiance cube   (cosine-convolved diffuse IBL)
//   prefilter cube    (GGX-prefiltered specular IBL, one mip per roughness level)
//   BRDF LUT          (split-sum DFG term, RG16F)
#pragma once
#include "../src/core.h"
#include "gl33.h"
#include <string>
#include <vector>

namespace loom::gfx {

struct EnvRectLight {
  Vec3 center{0, 0, 0};
  Vec3 axisX{1, 0, 0}; // half-extent vector along the rectangle's local X
  Vec3 axisY{0, 0, 1}; // half-extent vector along the rectangle's local Y
  Vec3 color{1, 1, 1}; // linear HDR radiance
  float soft = 0.35f;  // edge softness in local units [0,1)
};

struct EnvironmentDesc {
  std::vector<EnvRectLight> lights;
  Vec3 ceiling{0.30f, 0.31f, 0.33f};
  Vec3 wall{0.20f, 0.20f, 0.21f};
  Vec3 floor{0.06f, 0.055f, 0.05f};
  float roomRadius = 11.f;
};

// Colour-neutral white studio: balanced key overhead/front-left, cool box right, soft box left,
// top-back rim and low front fill. No baked accent hue — add your own coloured softboxes with
// rectLight() so every scene can pick any palette it wants.
EnvironmentDesc studioEnvironment();

// Helper for building custom environment rigs: a rectangular emitter with half-extent vectors.
EnvRectLight rectLight(Vec3 center, Vec3 axisX, Vec3 axisY, Vec3 color, float soft = 0.35f);

class EnvironmentMap {
 public:
  bool build(const EnvironmentDesc& desc);
  void destroy();
  void bind(GLuint unitPrefilter, GLuint unitIrradiance, GLuint unitBrdf) const;

  GLuint prefilter = 0;   // GL_TEXTURE_CUBE_MAP, mip chain = roughness levels
  GLuint irradiance = 0;  // GL_TEXTURE_CUBE_MAP
  GLuint brdfLut = 0;     // GL_TEXTURE_2D, RG16F
  float maxLod = 0.f;     // roughness=1 lookup level

 private:
  GLuint envCube_ = 0;
  GLuint progEnv_ = 0, progIrr_ = 0, progPre_ = 0, progBrdf_ = 0, vao_ = 0;
  void renderFace(GLuint fbo, GLuint cube, int face, int mip, int size);
};

GLuint compileProgram(const char* name, const char* vertexSrc, const char* fragmentSrc);

} // namespace loom::gfx
