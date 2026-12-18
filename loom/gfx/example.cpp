// Loom GFX — minimal engine example: procedural geometry, PBR materials, colour system,
// studio IBL, ACES output. No external assets.
//
// Build:  cd loom/gfx && ./build.sh        (or ./build.ps1 on PowerShell)
// Run:    cd loom/gfx && ./build/gfx_example [--width W] [--height H] [--out build/example.png]
#include "context.h"
#include "renderer.h"
#include "scene.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace loom;
using namespace loom::gfx;

namespace {
const char* arg(int argc, char** argv, const char* key, const char* def) {
  for (int i = 1; i + 1 < argc; ++i)
    if (std::strcmp(argv[i], key) == 0) return argv[i + 1];
  return def;
}
} // namespace

int main(int argc, char** argv) {
  int W = std::atoi(arg(argc, argv, "--width", "1920"));
  int H = std::atoi(arg(argc, argv, "--height", "1080"));
  std::string out = arg(argc, argv, "--out", "build/example.png");

  Context ctx;
  if (!ctx.init()) return 1;
  std::printf("[gfx] %s\n", ctx.info().c_str());

  Renderer r;
  if (!r.init(W, H, 4)) return 1;
  if (!r.setEnvironment(studioEnvironment())) return 1; // colour-neutral studio IBL

  Scene sc;
  sc.camera.pos = {0, 0.6f, 12.2f};
  sc.camera.target = {0, 0.2f, 0};
  sc.camera.fov = 30.f;
  sc.envIntensity = .85f;
  sc.exposure = 1.05f;
  sc.gradientBackground = true;
  sc.backgroundTop = linearFromHex(0x24262b);
  sc.backgroundBottom = linearFromHex(0x0b0c0e);

  // White three-point rig expressed in Kelvin / RGB.
  sc.lights.push_back({{-4, 5, 3}, kelvin(5500), 2.2f});
  sc.lights.push_back({{4, 1.5f, 4}, kelvin(8500), 1.2f});
  sc.lights.push_back({{0, 3, -5}, hexColor(0xffffff), 1.8f});

  auto addMat = [&](Material m) { sc.materials.push_back(m); return (int)sc.materials.size() - 1; };
  auto addObj = [&](Geometry g, int mat, Vec3 pos, Vec3 rot = {0, 0, 0}) {
    g.computeTangents();
    Node& n = sc.root.add("", r.addMesh(g), mat);
    n.position = pos; n.rotation = rot;
  };

  // 1) tinted metal sphere — colour from HSV.
  addObj(sphere(1.05f, 72, 48), addMat(pbrHsv(205.f, .80f, .95f, 1.0f, 0.20f)), {-3.5f, 0.35f, 0});

  // 2) rounded box — continuous multi-stop gradient texture.
  TextureData grad = gradientTexture(512, 512, spectrumRamp(.85f, .97f, 24), true, true);
  Material gm = pbrColor(Vec3(1, 1, 1), 0.10f, 0.30f);
  gm.albedoMap = r.addTexture(grad, {true, true, true, 8});
  addObj(roundedBox(1.55f, 1.55f, 1.55f, 0.22f, 4), addMat(gm), {-1.15f, 0.35f, 0.25f}, {12.f, 28.f, 6.f});

  // 3) torus — per-vertex colour, hue swept around the tube.
  Geometry tg = torus(0.95f, 0.34f, 144, 32);
  tg.paint([](const Vec3& p, const Vec3&, const Vec2&) {
    return hsv(std::atan2(p.y, p.x) * 180.f / PI + 180.f, 0.85f, 0.96f);
  });
  addObj(tg, addMat(pbrColor(Vec3(1, 1, 1), 0.15f, 0.28f)), {1.45f, 0.42f, 0});

  // 4) matte cylinder — colour from HSL.
  Geometry cg = cylinder(0.62f, 0.62f, 1.85f, 96);
  cg.paint([](const Vec3& p, const Vec3&, const Vec2&) {
    return mixColor(hsl(18.f, .85f, .55f), hsl(300.f, .70f, .50f), p.y * 0.5f + 0.5f);
  });
  addObj(cg, addMat(pbrColor(Vec3(1, 1, 1), 0.0f, 0.78f)), {3.75f, 0.35f, 0});

  r.render(sc);
  if (!r.savePng(out)) {
    std::fprintf(stderr, "[gfx] failed to write %s\n", out.c_str());
    return 1;
  }
  std::printf("[gfx] wrote %s (%dx%d)\n", out.c_str(), W, H);
  r.shutdown();
  ctx.shutdown();
  return 0;
}
