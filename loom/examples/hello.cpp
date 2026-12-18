// Minimal Loom film: a floating card, a procedural knot, and an orbit camera.
#include "audio.h"
#include "film.h"

namespace loom {

Film makeHello() {
  Film f;
  f.info = {"hello", "Hello Loom", 1280, 720, 30.0, 6.0, 120.0, 3, 0.5f};

  f.setup = [](Studio& s) {
    s.canvas("hello.card", 1000, 620, 1.3f, [&](Canvas& c) {
      c.rect(0, 0, 1000, 620, 32, Color::hex(0xF7F5F0));
      c.text(s.fonts.sans(850), "HELLO", 70, 260, 150, Color::hex(0x111114), ALIGN_LEFT, -6);
      c.text(s.fonts.serifItalic(), "from Loom.", 74, 340, 52, Color::hex(0x222226));
      c.text(s.fonts.sans(400), "一个只属于代码的动态图形引擎", 74, 420, 24, Color::hex(0x55555B));
      c.rect(74, 460, 580, 2, 1, Color::hex(0x111114));
      c.text(s.fonts.sans(600), "LINUX / C++17 / OPENGL ES", 74, 510, 17, Color::hex(0xFF3B30), ALIGN_LEFT, 1.5f);
    });
    KnotOptions ko;
    ko.pathSegments = 1100;
    ko.tubeSegments = 64;
    ko.tubeRadius = 0.32f;
    ko.lobes = 8;
    ko.lobeAmplitude = 0.09f;
    ko.twist = 4.5f;
    ko.ribFrequency = 180.f;
    ko.ribAmplitude = 0.05f;
    s.knot(ko);
  };

  f.build = [](SceneFrame& sc, Studio& s, double t) {
    float ang = 18.f + (float)t * 6.f;
    float rad = 3.0f;
    sc.camera.pos = {std::sin(deg2rad(ang)) * rad, 0.15f, std::cos(deg2rad(ang)) * rad};
    sc.camera.target = {0, 0, 0};
    sc.camera.fov = 34;
    sc.bg.deep = Color::hex(0x030203);
    sc.bg.mid = Color::hex(0x3A0407);
    sc.bg.accent = Color::hex(0xFF3B16);
    sc.bg.intensity = 0.85f;
    sc.bg.speed = 1.0f;

    float in = ease::outCubic(span(t, 0.2, 1.4));
    PanelDraw p;
    p.texture = s.canvas("hello.card");
    p.size = {1.28f, 0.794f};
    p.pos = {-0.48f + 0.2f * (1 - in), 0.02f, 0.05f};
    p.rot = {2, -18 + 6 * (1 - in), 0};
    p.shadow = 0.5f;
    sc.panels.push_back(p);

    MeshDraw m;
    m.mesh = 0;
    m.model = Mat4::trs({0.55f, 0.0f, 0.35f}, {0, 0, 22 + (float)t * 8}, {0.62f, 0.62f, 0.62f});
    m.base = Color::hex(0xFF3804);
    m.accent = Color::hex(0xFFA060);
    m.metallic = 0.85f;
    m.roughness = 0.3f;
    sc.meshes.push_back(m);

    sc.focus = 3.0f;
    sc.dof = true;
    sc.dofStrength = 0.35f;
    sc.maxCoC = 5.f;
    sc.exposure = 1.15f;
    sc.bloom = 0.4f;
    sc.vignette = 0.3f;
    sc.grain = 0.008f;
  };

  f.overlay = [](Canvas& c, Studio& s, double t) {
    float a = fadeWindow(t, 0.4, 5.6, 0.5, 0.6);
    c.setAlpha(a);
    c.text(s.fonts.sans(500), "LOOM ENGINE  /  HELLO WORLD", 64, 64, 20, Color::hex(0xFFFFFF, 0.6f),
           ALIGN_LEFT, 2.5f);
    c.setAlpha(1.f);
  };

  f.score = [](Music& m) {
    m.chord(0, 4, {57, 60, 64, 67}, Inst::Pad, 0.9f, 0.5f);
    m.chord(4, 2, {53, 57, 60, 64}, Inst::Pad, 0.8f, 0.5f);
    m.bassBar(1, 2, 33, 0, 0.8f);
    m.bassBar(3, 2, 29, 0, 0.8f);
    m.bassBar(5, 1, 36, 0, 0.7f);
    for (int i = 0; i < 4; ++i) m.drum(Drum::Kick, 1.0 + i * 0.5, 0.7f);
    m.arpBar(1, 2, {69, 72, 76, 79}, 16, Inst::Arp, 0.7f);
    m.arpBar(3, 2, {65, 69, 72, 76}, 16, Inst::Arp, 0.7f);
    m.note(Inst::Lead, 76, 3.0, 0.8, 0.6f);
    m.note(Inst::Lead, 79, 3.8, 0.6, 0.55f);
    m.whoosh(4.0, 0.6f);
    m.shimmer(5.0, 0.5f);
  };
  return f;
}

} // namespace loom
