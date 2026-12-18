// Loom GFX — PBR renderer: GGX direct lighting + split-sum IBL + ACES filmic output.
#pragma once
#include "environment.h"
#include "geometry.h"
#include "scene.h"
#include "texture.h"
#include <cstdint>
#include <string>
#include <vector>

namespace loom::gfx {

class Renderer {
 public:
  bool init(int width, int height, int samples = 4);
  void shutdown();

  bool setEnvironment(const EnvironmentDesc& desc);

  int addMesh(const Geometry& geo);                        // -> MeshId
  int addTexture(const TextureData& data, const TextureParams& params); // -> TextureId

  void render(const Scene& scene);
  const std::vector<uint8_t>& pixels() const { return pixels_; } // RGBA8, top-down
  bool savePng(const std::string& path) const;
  int width() const { return width_; }
  int height() const { return height_; }

 private:
  struct GpuMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    int count = 0;
  };
  struct GpuFbo {
    GLuint fbo = 0, tex = 0, rboColor = 0, rboDepth = 0;
  };
  void drawNode(const Node& n, const Mat4& parent, const Scene& scene, const Mat4& viewProj);
  void readback();
  bool createTargets(int samples);

  int width_ = 0, height_ = 0, samples_ = 0;
  EnvironmentMap env_;
  GLuint pbrProg_ = 0, postProg_ = 0, screenVao_ = 0;
  GpuFbo msaa_, resolve_, final_;
  std::vector<GpuMesh> meshes_;
  std::vector<GLuint> textures_;
  std::vector<uint8_t> pixels_;
};

} // namespace loom::gfx
