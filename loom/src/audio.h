// Loom Engine — built-in music/SFX synthesis (no external audio libraries).
#pragma once
#include <string>
#include <vector>

namespace loom {

enum class Inst { Pad, Bass, Arp, Lead, Pluck, Sub };
enum class Drum { Kick, Snare, Hat, OpenHat, Clap, Tom, Tick, Impact, SubDrop };
enum class SweepKind { Whoosh, Riser };

class Music {
 public:
  Music(double duration, double bpm, int sampleRate = 48000);

  // Score building -------------------------------------------------------
  void note(Inst inst, int midi, double t, double dur, float vel = 1.f, float pan = 0.f);
  void drum(Drum d, double t, float vel = 1.f, float pan = 0.f);
  void chord(double t0, double dur, std::initializer_list<int> notes, Inst inst = Inst::Pad,
             float vel = 1.f, float spread = 0.35f);
  void arpBar(double t0, double dur, std::initializer_list<int> notes, int steps = 16,
              Inst inst = Inst::Arp, float vel = 0.8f);
  void bassBar(double t0, double dur, int root, int pattern = 0, float vel = 1.f);
  void drums(double t0, double t1, bool fourOnFloor = true, bool backbeat = true,
             bool hats = true, float vel = 1.f);
  void whoosh(double t, float vel = 0.7f, float dur = 0.75);
  void impact(double t, float vel = 1.f);
  void subDrop(double t, float vel = 1.f);
  void riser(double t0, double t1, float vel = 0.5f);
  void click(double t, float vel = 0.5f);
  void shimmer(double t, float vel = 0.6f);
  void uiTick(double t, float vel = 0.3f);

  // Render ---------------------------------------------------------------
  bool writeWav(const std::string& path);
  double duration() const { return dur_; }
  double bpm() const { return bpm_; }

 private:
  struct Note { Inst inst; int midi; double t, dur; float vel, pan; };
  struct Hit { Drum drum; double t; float vel, pan; };
  struct Sweep { double t0, t1; float vel; SweepKind kind; };
  void render();
  void renderNote(const Note& n);
  void renderDrum(const Hit& h);
  void renderSweep(const Sweep& s);
  void applyEffects();
  float sidechain(double t) const;
  void add(float& l, float& r, float x, float pan, float sendRev, float sendDel);

  int sr_;
  double dur_, bpm_;
  std::vector<Note> notes_;
  std::vector<Hit> hits_;
  std::vector<Sweep> sweeps_;
  std::vector<float> dryL_, dryR_, revL_, revR_, delL_, delR_;
  std::vector<float> side_;
  std::vector<double> kickTimes_;
  bool rendered_ = false;
};

} // namespace loom
