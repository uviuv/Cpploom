#include "audio.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace loom {

static const double PI_D = 3.14159265358979323846;

static double midiHz(int m) { return 440.0 * std::pow(2.0, (m - 69) / 12.0); }

static float polyBlep(double t, double dt) {
  if (dt <= 0) return 0;
  if (t < dt) {
    t /= dt;
    return (float)(t + t - t * t - 1.0);
  }
  if (t > 1.0 - dt) {
    t = (t - 1.0) / dt;
    return (float)(t * t + t + t + 1.0);
  }
  return 0;
}
static float sawOsc(double phase, double dt) {
  return (float)(2.0 * phase - 1.0) - polyBlep(phase, dt);
}

struct SVF {
  float ic1 = 0, ic2 = 0;
  float lp(float in, float cutoff, float q, float sr) {
    cutoff = std::max(20.f, std::min(cutoff, sr * 0.45f));
    float g = std::tan((float)PI_D * cutoff / sr);
    float k = 1.f / std::max(0.2f, q);
    float a1 = 1.f / (1.f + g * (g + k));
    float a2 = g * a1, a3 = g * a2;
    float v3 = in - ic2;
    float v1 = a1 * ic1 + a2 * v3;
    float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1;
    ic2 = 2.f * v2 - ic2;
    return v2;
  }
  float hp(float in, float cutoff, float q, float sr) {
    cutoff = std::max(20.f, std::min(cutoff, sr * 0.45f));
    float g = std::tan((float)PI_D * cutoff / sr);
    float k = 1.f / std::max(0.2f, q);
    float a1 = 1.f / (1.f + g * (g + k));
    float a2 = g * a1, a3 = g * a2;
    float v3 = in - ic2;
    float v1 = a1 * ic1 + a2 * v3;
    float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1;
    ic2 = 2.f * v2 - ic2;
    return in - k * v1 - v2;
  }
};

static float adsr(double t, double dur, float a, float d, float s, float r) {
  if (t < 0) return 0;
  if (t < a) return (float)(t / std::max(1e-4, (double)a));
  if (t < dur) {
    double x = t - a;
    if (x < d) return 1.f + (s - 1.f) * (float)(x / std::max(1e-4, (double)d));
    return s;
  }
  double x = t - dur;
  if (x < r) return s * (float)(1.0 - x / std::max(1e-4, (double)r));
  return 0;
}

Music::Music(double duration, double bpm, int sampleRate)
    : sr_(sampleRate), dur_(duration), bpm_(bpm) {
  size_t n = (size_t)(sr_ * (dur_ + 2.0));
  dryL_.assign(n, 0); dryR_.assign(n, 0);
  revL_.assign(n, 0); revR_.assign(n, 0);
  delL_.assign(n, 0); delR_.assign(n, 0);
  side_.assign(n, 1.f);
}

void Music::note(Inst inst, int midi, double t, double dur, float vel, float pan) {
  notes_.push_back({inst, midi, t, dur, vel, std::max(-1.f, std::min(1.f, pan))});
}
void Music::drum(Drum d, double t, float vel, float pan) {
  hits_.push_back({d, t, vel, std::max(-1.f, std::min(1.f, pan))});
  if (d == Drum::Kick) kickTimes_.push_back(t);
}

void Music::chord(double t0, double dur, std::initializer_list<int> ns, Inst inst, float vel,
                  float spread) {
  int i = 0, n = (int)ns.size();
  for (int m : ns) {
    float pan = n <= 1 ? 0.f : (i / (float)(n - 1) - 0.5f) * 2.f * spread;
    note(inst, m, t0, dur, vel, pan);
    ++i;
  }
}

void Music::arpBar(double t0, double dur, std::initializer_list<int> ns, int steps, Inst inst,
                   float vel) {
  std::vector<int> v(ns);
  if (v.empty()) return;
  double step = dur / steps;
  for (int i = 0; i < steps; ++i) {
    int m = v[i % v.size()] + (i % 8 >= 6 ? 12 : 0);
    float accent = (i % 4 == 0) ? 1.f : (i % 2 == 0 ? 0.78f : 0.6f);
    note(inst, m, t0 + i * step, step * 1.8, vel * accent, (i % 2 ? 0.32f : -0.32f));
  }
}

void Music::bassBar(double t0, double dur, int root, int pattern, float vel) {
  double step = dur / 8.0;
  for (int i = 0; i < 8; ++i) {
    int m = root;
    if (pattern == 1 && (i == 3 || i == 7)) m += 12;
    if (i == 6) m += 7;
    float v = (i % 2 == 0) ? vel : vel * 0.75f;
    note(Inst::Bass, m, t0 + i * step, step * 0.9, v, 0.f);
  }
}

void Music::drums(double t0, double t1, bool four, bool backbeat, bool hats, float vel) {
  double beat = 60.0 / bpm_;
  double bar = beat * 4.0;
  for (double t = t0; t < t1 - 1e-6; t += bar) {
    if (four) {
      for (int b = 0; b < 4; ++b) drum(Drum::Kick, t + b * beat, vel, 0.f);
    }
    if (backbeat) {
      drum(Drum::Snare, t + beat, vel * 0.72f, 0.f);
      drum(Drum::Snare, t + 3 * beat, vel * 0.72f, 0.f);
    }
    if (hats) {
      for (int i = 0; i < 8; ++i) {
        float v = (i % 2) ? vel * 0.30f : vel * 0.16f;
        drum(Drum::Hat, t + i * beat * 0.5, v, (i % 2 ? 0.25f : -0.2f));
      }
    }
  }
}

void Music::whoosh(double t, float vel, float dur) {
  sweeps_.push_back({t, t + std::max(0.2, (double)dur), vel, SweepKind::Whoosh});
}
void Music::impact(double t, float vel) { drum(Drum::Impact, t, vel, 0.f); }
void Music::subDrop(double t, float vel) { drum(Drum::SubDrop, t, vel, 0.f); }
void Music::riser(double t0, double t1, float vel) {
  sweeps_.push_back({t0, std::max(t0 + 0.2, t1), vel, SweepKind::Riser});
}
void Music::click(double t, float vel) { drum(Drum::Tick, t, vel, 0.f); }
void Music::shimmer(double t, float vel) {
  note(Inst::Pluck, 81, t, 3.5, vel, -0.3f);
  note(Inst::Pluck, 84, t + 0.07, 3.5, vel * 0.8f, 0.3f);
  note(Inst::Pluck, 88, t + 0.14, 4.0, vel * 0.7f, 0.f);
}
void Music::uiTick(double t, float vel) { drum(Drum::Tick, t, vel, 0.f); }

void Music::add(float& l, float& r, float x, float pan, float sendRev, float sendDel) {
  float a = (pan + 1.f) * 0.25f * (float)PI_D;
  float gl = std::cos(a), gr = std::sin(a);
  l += x * gl;
  r += x * gr;
  revL_[(size_t)0] = revL_[0]; // no-op; sends handled by caller
  (void)sendRev; (void)sendDel;
}

float Music::sidechain(double t) const {
  int idx = (int)(t * sr_);
  if (idx < 0 || idx >= (int)side_.size()) return 1.f;
  return side_[idx];
}

// ---------------------------------------------------------------- render notes
void Music::renderNote(const Note& n) {
  int start = std::max(0, (int)(n.t * sr_));
  int end = std::min((int)dryL_.size(), (int)((n.t + n.dur + 2.0) * sr_));
  if (end <= start) return;
  double f = midiHz(n.midi);
  float panL = std::cos((n.pan + 1.f) * 0.25f * (float)PI_D);
  float panR = std::sin((n.pan + 1.f) * 0.25f * (float)PI_D);
  float sendRev = 0.25f, sendDel = 0.f, gain = 0.f;
  float a = 0.01f, d = 0.2f, s = 0.7f, r = 0.2f;

  switch (n.inst) {
    case Inst::Pad: a = 0.65f; d = 1.2f; s = 0.78f; r = 1.4f; gain = 0.060f; sendRev = 0.55f; break;
    case Inst::Bass: a = 0.006f; d = 0.12f; s = 0.62f; r = 0.10f; gain = 0.16f; sendRev = 0.04f; break;
    case Inst::Arp: a = 0.004f; d = 0.20f; s = 0.0f; r = 0.08f; gain = 0.085f; sendRev = 0.35f; sendDel = 0.28f; break;
    case Inst::Lead: a = 0.045f; d = 0.4f; s = 0.55f; r = 0.5f; gain = 0.09f; sendRev = 0.5f; sendDel = 0.24f; break;
    case Inst::Pluck: a = 0.005f; d = 1.2f; s = 0.0f; r = 0.5f; gain = 0.06f; sendRev = 0.6f; sendDel = 0.2f; break;
    case Inst::Sub: a = 0.01f; d = 0.5f; s = 0.8f; r = 0.4f; gain = 0.18f; sendRev = 0.02f; break;
  }
  double phase1 = 0, phase2 = 0, phase3 = 0;
  double fmPhase = 0, fmMod = 0;
  double dt = f / sr_;
  double detune = 0.0045;
  SVF filter, filter2;
  for (int i = start; i < end; ++i) {
    double t = (double)i / sr_ - n.t;
    float env = adsr(t, n.dur, a, d, s, r);
    if (env <= 0.00001f) {
      if (t > n.dur + r + 0.05) break;
      continue;
    }
    double sc = (n.inst == Inst::Pad || n.inst == Inst::Bass || n.inst == Inst::Sub)
                    ? sidechain((double)i / sr_)
                    : 1.0;
    float out = 0.f;
    if (n.inst == Inst::Pad) {
      float x1 = sawOsc(phase1, dt * (1.0 + detune));
      float x2 = sawOsc(phase2, dt * (1.0 - detune));
      float x3 = sawOsc(phase3, dt * 0.5);
      phase1 += dt * (1.0 + detune); phase1 -= std::floor(phase1);
      phase2 += dt * (1.0 - detune); phase2 -= std::floor(phase2);
      phase3 += dt * 0.5; phase3 -= std::floor(phase3);
      float cutoff = 900.f + 480.f * env + 180.f * std::sin((float)t * 1.3f + n.midi);
      out = filter.lp((x1 + x2 + x3 * 0.6f) * 0.45f, cutoff, 0.8f, (float)sr_);
    } else if (n.inst == Inst::Bass) {
      phase1 += dt; if (phase1 >= 1) phase1 -= 1;
      phase2 += dt * 1.003; if (phase2 >= 1) phase2 -= 1;
      float sine = std::sin((float)phase1 * (float)PI_D * 2.f);
      float saw = sawOsc(phase2, dt);
      float x = sine * 0.55f + saw * 0.45f;
      float cutoff = 190.f + 260.f * env + 200.f * (float)std::exp(-t * 14.0);
      out = filter.lp(x, cutoff, 1.0f, (float)sr_) * (0.6f + 0.4f * env);
    } else if (n.inst == Inst::Arp) {
      phase1 += dt; if (phase1 >= 1) phase1 -= 1;
      float e = (float)std::exp(-t * 11.0) * env;
      float car = std::sin((float)phase1 * (float)PI_D * 2.f);
      float mod = std::sin((float)phase1 * (float)PI_D * 2.f * 2.f) * 2.2f * (float)std::exp(-t * 18.0);
      out = std::sin((float)phase1 * (float)PI_D * 2.f + mod) * e;
      out = out * 0.75f + car * e * 0.25f;
    } else if (n.inst == Inst::Lead) {
      double vib = 1.0 + 0.004 * std::sin((float)t * 2.f * (float)PI_D * 5.2f) * std::min(1.f, (float)t * 2.f);
      phase1 += dt * vib; if (phase1 >= 1) phase1 -= 1;
      float mod = std::sin((float)phase1 * (float)PI_D * 2.f * 2.f) * 0.7f;
      out = std::sin((float)phase1 * (float)PI_D * 2.f + mod) * env;
      out += std::sin((float)phase1 * (float)PI_D * 4.f) * env * 0.12f;
    } else if (n.inst == Inst::Pluck) {
      phase1 += dt; if (phase1 >= 1) phase1 -= 1;
      float e = env * (float)std::exp(-t * 0.9);
      out = std::sin((float)phase1 * (float)PI_D * 2.f) * e;
      out += std::sin((float)phase1 * (float)PI_D * 2.f * 2.01f) * e * 0.25f * (float)std::exp(-t * 3.0);
    } else if (n.inst == Inst::Sub) {
      phase1 += dt * 0.5; if (phase1 >= 1) phase1 -= 1;
      out = std::sin((float)phase1 * (float)PI_D * 2.f) * env;
    }
    out *= n.vel * gain * (float)sc;
    float l = out * panL, r = out * panR;
    dryL_[i] += l; dryR_[i] += r;
    if (sendRev > 0) { revL_[i] += l * sendRev; revR_[i] += r * sendRev; }
    if (sendDel > 0) { delL_[i] += l * sendDel; delR_[i] += r * sendDel; }
  }
}

// ---------------------------------------------------------------- drums / fx
void Music::renderDrum(const Hit& h) {
  if (h.drum == Drum::Tick) {
    if (h.vel <= 0) return;
    int start = (int)(h.t * sr_);
    for (int i = 0; i < (int)(0.035f * sr_) && start + i < (int)dryL_.size(); ++i) {
      double t = (double)i / sr_;
      float e = (float)std::exp(-t * 160.0);
      float s = std::sin((float)(t * 2 * PI_D * 2400.0)) * e * h.vel * 0.09f;
      dryL_[start + i] += s * 0.8f;
      dryR_[start + i] += s * 0.8f;
    }
    return;
  }
  double len = 0.4;
  switch (h.drum) {
    case Drum::Kick: len = 0.55; break;
    case Drum::Snare: len = 0.3; break;
    case Drum::Hat: len = 0.07; break;
    case Drum::OpenHat: len = 0.3; break;
    case Drum::Clap: len = 0.35; break;
    case Drum::Tom: len = 0.9; break;
    case Drum::Impact: len = 2.2; break;
    case Drum::SubDrop: len = 1.6; break;
    default: break;
  }
  int start = (int)(h.t * sr_);
  int n = (int)(len * sr_);
  if (start < 0) { n += start; start = 0; }
  n = std::min(n, (int)dryL_.size() - start);
  if (n <= 0) return;
  unsigned int rng = 0x1234567u ^ (unsigned)(h.t * 1000);
  SVF f;
  double phase = 0;
  float panL = std::cos((h.pan + 1.f) * 0.25f * (float)PI_D);
  float panR = std::sin((h.pan + 1.f) * 0.25f * (float)PI_D);
  for (int i = 0; i < n; ++i) {
    double t = (double)i / sr_;
    float out = 0;
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    float noise = ((float)(rng & 0xffffff) / (float)0xffffff) * 2.f - 1.f;
    switch (h.drum) {
      case Drum::Kick: {
        double fr = 44.0 + 105.0 * std::exp(-t / 0.045);
        phase += fr / sr_;
        float body = (float)std::sin(phase * 2 * PI_D) * (float)std::exp(-t / 0.27);
        float click = noise * (float)std::exp(-t / 0.0035) * 0.22f;
        out = body * 0.9f + click;
        break;
      }
      case Drum::Snare: {
        float tone = (float)std::sin(2 * PI_D * (178.0 + 40.0 * std::exp(-t / 0.03)) * t) *
                     (float)std::exp(-t / 0.075) * 0.45f;
        float nz = noise * (float)std::exp(-t / 0.105) * 0.7f;
        out = f.hp(nz, 1200.f, 0.7f, (float)sr_) + tone;
        break;
      }
      case Drum::Hat: {
        float nz = noise * (float)std::exp(-t / 0.022) * 0.5f;
        out = f.hp(nz, 7000.f, 0.8f, (float)sr_);
        break;
      }
      case Drum::OpenHat: {
        float nz = noise * (float)std::exp(-t / 0.18) * 0.4f;
        out = f.hp(nz, 6000.f, 0.7f, (float)sr_);
        break;
      }
      case Drum::Clap: {
        double tt = std::fmod(t, 0.028);
        float env = (float)std::exp(-tt / 0.008) * (float)std::exp(-t / 0.22);
        float nz = noise * env * 0.6f;
        out = f.hp(nz, 900.f, 0.8f, (float)sr_);
        break;
      }
      case Drum::Tom: {
        double fr = 62.0 + 28.0 * std::exp(-t / 0.18);
        phase += fr / sr_;
        float body = (float)std::sin(phase * 2 * PI_D) * (float)std::exp(-t / 0.5);
        float nz = noise * (float)std::exp(-t / 0.06) * 0.18f;
        out = body + nz;
        break;
      }
      case Drum::Impact: {
        double fr = 34.0 + 90.0 * std::exp(-t / 0.09);
        phase += fr / sr_;
        float body = (float)std::sin(phase * 2 * PI_D) * (float)std::exp(-t / 0.65);
        float sub = (float)std::sin(phase * PI_D) * (float)std::exp(-t / 1.1) * 0.35f;
        float crack = noise * (float)std::exp(-t / 0.02) * 0.3f;
        float air = f.hp(noise, 800.f, 0.6f, (float)sr_) * (float)std::exp(-t / 0.18) * 0.12f;
        out = body * 0.9f + sub + crack + air;
        break;
      }
      case Drum::SubDrop: {
        double fr = 27.0 + 58.0 * std::exp(-t / 0.35);
        phase += fr / sr_;
        out = (float)std::sin(phase * 2 * PI_D) * (float)std::exp(-t / 0.9);
        break;
      }
      default: break;
    }
    out *= h.vel;
    float l = out * panL, r = out * panR;
    dryL_[start + i] += l;
    dryR_[start + i] += r;
    if (h.drum == Drum::Snare || h.drum == Drum::Tom || h.drum == Drum::Clap ||
        h.drum == Drum::Impact) {
      revL_[start + i] += l * 0.35f;
      revR_[start + i] += r * 0.35f;
    }
  }
}

void Music::render() {
  if (rendered_) return;
  rendered_ = true;
  std::sort(hits_.begin(), hits_.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
  // Sidechain envelope from kicks.
  for (double kt : kickTimes_) {
    int s0 = std::max(0, (int)(kt * sr_));
    int n = std::min((int)(0.55 * sr_), (int)side_.size() - s0);
    for (int i = 0; i < n; ++i) {
      float x = (float)std::exp(-(double)i / (0.16 * sr_)) * 0.5f;
      side_[s0 + i] = std::min(side_[s0 + i], 1.f - x);
    }
  }
  for (auto& n : notes_) renderNote(n);
  for (auto& h : hits_) renderDrum(h);
  for (auto& sw : sweeps_) renderSweep(sw);
  applyEffects();
}

void Music::renderSweep(const Sweep& sw) {
  double dur = sw.t1 - sw.t0;
  int start = (int)(sw.t0 * sr_);
  int n = (int)(dur * sr_);
  if (start < 0) { n += start; start = 0; }
  n = std::min(n, (int)dryL_.size() - start);
  if (n <= 0) return;
  unsigned int rng = 0x51ED270Bu ^ (unsigned)(sw.t0 * 977);
  SVF lp, hp;
  double phase = 0;
  for (int i = 0; i < n; ++i) {
    double t = (double)i / sr_;
    float x = (float)i / (float)n;
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    float noise = ((float)(rng & 0xffffff) / (float)0xffffff) * 2.f - 1.f;
    float env = std::sin((float)PI_D * x);
    env *= env;
    float out = 0;
    float pan = 0;
    if (sw.kind == SweepKind::Whoosh) {
      float cutoff = 380.f + 6800.f * std::pow(env, 1.4f);
      out = lp.lp(noise, cutoff, 0.9f, (float)sr_);
      out = hp.hp(out, 220.f, 0.7f, (float)sr_);
      out *= env * 0.42f;
      pan = -0.85f + 1.7f * x;
    } else {
      double fr = 110.0 + 560.0 * x * x;
      phase += fr / sr_; if (phase > 1) phase -= 1;
      float tone = sawOsc(phase, fr / sr_) * 0.35f;
      float nz = lp.lp(noise, 400.f + 7000.f * x, 0.8f, (float)sr_) * 0.5f;
      out = (tone + nz) * (0.12f + 0.88f * x * x) * 0.42f;
      pan = 0.35f * std::sin((float)x * 9.f);
    }
    out *= sw.vel;
    float pl = std::cos((pan + 1.f) * 0.25f * (float)PI_D);
    float pr = std::sin((pan + 1.f) * 0.25f * (float)PI_D);
    dryL_[start + i] += out * pl;
    dryR_[start + i] += out * pr;
    revL_[start + i] += out * pl * 0.4f;
    revR_[start + i] += out * pr * 0.4f;
  }
}

void Music::applyEffects() {
  size_t n = (size_t)(dur_ * sr_);
  // Freeverb-ish reverb on the send bus.
  const int combDelays[4] = {1116, 1188, 1277, 1356};
  const int apDelays[2] = {556, 441};
  std::vector<float> cbuf[2][4], abuf[2][2];
  int spread[2] = {0, 23};
  for (int ch = 0; ch < 2; ++ch) {
    for (int i = 0; i < 4; ++i) cbuf[ch][i].assign(combDelays[i] + spread[ch], 0.f);
    for (int i = 0; i < 2; ++i) abuf[ch][i].assign(apDelays[i] + spread[ch], 0.f);
  }
  int ci[2][4] = {{0}}, ai[2][2] = {{0}};
  float cf[2][4] = {{0}};
  float feedback = 0.82f, damp = 0.25f;
  std::vector<float> wetL(n, 0.f), wetR(n, 0.f);
  for (size_t i = 0; i < n; ++i) {
    for (int ch = 0; ch < 2; ++ch) {
      float in = (ch ? revR_[i] : revL_[i]) * 0.22f;
      float sum = 0;
      for (int c = 0; c < 4; ++c) {
        float& buf = cbuf[ch][c][ci[ch][c]];
        float out = buf;
        cf[ch][c] = out * (1.f - damp) + cf[ch][c] * damp;
        buf = in + cf[ch][c] * feedback;
        ci[ch][c] = (ci[ch][c] + 1) % (int)cbuf[ch][c].size();
        sum += out;
      }
      for (int a = 0; a < 2; ++a) {
        float& buf = abuf[ch][a][ai[ch][a]];
        float out = buf;
        buf = sum + out * 0.5f;
        ai[ch][a] = (ai[ch][a] + 1) % (int)abuf[ch][a].size();
        sum = out - sum * 0.5f;
      }
      (ch ? wetR[i] : wetL[i]) = sum;
    }
  }
  // Ping-pong delay.
  int dly = (int)(0.30 * sr_);
  float dfeedback = 0.32f;
  std::vector<float> dl(n, 0.f), dr(n, 0.f);
  for (size_t i = dly; i < n; ++i) {
    dl[i] = delL_[i] + dr[i - dly] * dfeedback;
    dr[i] = delR_[i] + dl[i - dly] * dfeedback;
  }
  // Mix and master.
  for (size_t i = 0; i < n; ++i) {
    float l = dryL_[i] + wetL[i] * 0.42f + dl[i] * 0.22f;
    float r = dryR_[i] + wetR[i] * 0.42f + dr[i] * 0.22f;
    // Gentle bus compression / soft clip.
    l = std::tanh(l * 1.5f) / std::tanh(1.5f);
    r = std::tanh(r * 1.5f) / std::tanh(1.5f);
    dryL_[i] = l;
    dryR_[i] = r;
  }
  float peak = 0;
  for (size_t i = 0; i < n; ++i) peak = std::max(peak, std::max(std::fabs(dryL_[i]), std::fabs(dryR_[i])));
  float norm = peak > 0.0001f ? 0.68f / peak : 1.f;
  for (size_t i = 0; i < n; ++i) {
    float fade = 1.f;
    double t = (double)i / sr_;
    if (t < 0.08) fade = (float)(t / 0.08);
    if (t > dur_ - 1.2) fade *= (float)std::max(0.0, (dur_ - t) / 1.2);
    dryL_[i] *= norm * fade;
    dryR_[i] *= norm * fade;
  }
}

bool Music::writeWav(const std::string& path) {
  render();
  size_t n = (size_t)(dur_ * sr_);
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
  uint32_t dataBytes = (uint32_t)(n * 4);
  std::fwrite("RIFF", 1, 4, f);
  u32(36 + dataBytes);
  std::fwrite("WAVEfmt ", 1, 8, f);
  u32(16); u16(1); u16(2); u32((uint32_t)sr_); u32((uint32_t)sr_ * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f);
  u32(dataBytes);
  std::vector<int16_t> pcm(n * 2);
  for (size_t i = 0; i < n; ++i) {
    pcm[i * 2] = (int16_t)std::max(-32767.f, std::min(32767.f, dryL_[i] * 32767.f));
    pcm[i * 2 + 1] = (int16_t)std::max(-32767.f, std::min(32767.f, dryR_[i] * 32767.f));
  }
  std::fwrite(pcm.data(), sizeof(int16_t), pcm.size(), f);
  std::fclose(f);
  std::printf("[audio] wrote %s (%.1fs, %d Hz)\n", path.c_str(), dur_, sr_);
  return true;
}

} // namespace loom
