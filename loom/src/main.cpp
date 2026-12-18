// Loom Engine — command line renderer.
#include "audio.h"
#include "film.h"
#include "video.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#ifndef LOOM_ASSET_DIR
#define LOOM_ASSET_DIR "assets/fonts"
#endif

using namespace loom;

static bool exists(const std::string& p) { return access(p.c_str(), F_OK) == 0; }
static std::string dirOf(const std::string& p) {
  size_t s = p.find_last_of('/');
  return s == std::string::npos ? "." : p.substr(0, s);
}
static void mkdirs(const std::string& path) {
  std::string cur;
  for (size_t i = 0; i < path.size(); ++i) {
    cur.push_back(path[i]);
    if (path[i] == '/' && cur.size() > 1) ::mkdir(cur.c_str(), 0755);
  }
  ::mkdir(path.c_str(), 0755);
}

static void usage() {
  std::printf(
      "Loom Engine — code-native motion graphics\n"
      "usage: loom [project] [options]\n"
      "  --project NAME     film project (intro, hello) [default: intro]\n"
      "  --out FILE         output mp4 [default: out/<project>.mp4]\n"
      "  --width N          width override\n"
      "  --height N         height override\n"
      "  --fps N            frame rate override\n"
      "  --samples N        temporal subframes per frame (motion blur / AA)\n"
      "  --start SEC        start time [default 0]\n"
      "  --end SEC          end time [default film duration]\n"
      "  --stills LIST      render comma separated times to PNG, e.g. 0,4.5,12\n"
      "  --no-audio         skip music synthesis\n"
      "  --audio-only       render the soundtrack WAV only\n"
      "  --script FILE      storyboard file for the showcase project\n"
      "  --assets DIR       font directory\n"
      "  --ffmpeg PATH      ffmpeg binary\n");
}

int main(int argc, char** argv) {
  std::string project = "intro";
  std::string out, assets;
  std::string ffmpegPath;
  std::string stills;
  int ow = 0, oh = 0, osamples = 0;
  double ofps = 0, start = 0, end = -1;
  bool audio = true, audioOnly = false;

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) { std::fprintf(stderr, "missing value for %s\n", a.c_str()); std::exit(2); }
      return argv[++i];
    };
    if (a == "--help" || a == "-h") { usage(); return 0; }
    else if (a == "--project") project = next();
    else if (a == "--out") out = next();
    else if (a == "--width") ow = std::atoi(next().c_str());
    else if (a == "--height") oh = std::atoi(next().c_str());
    else if (a == "--fps") ofps = std::atof(next().c_str());
    else if (a == "--samples") osamples = std::atoi(next().c_str());
    else if (a == "--start") start = std::atof(next().c_str());
    else if (a == "--end") end = std::atof(next().c_str());
    else if (a == "--stills") stills = next();
    else if (a == "--no-audio") audio = false;
    else if (a == "--audio-only") audioOnly = true;
    else if (a == "--assets") assets = next();
    else if (a == "--script") { std::string p = next(); setenv("LOOM_SCRIPT", p.c_str(), 1); }
    else if (a == "--ffmpeg") { ffmpegPath = next(); setenv("FFMPEG", ffmpegPath.c_str(), 1); }
    else if (a.size() && a[0] != '-') project = a;
    else { std::fprintf(stderr, "unknown option %s\n", a.c_str()); return 2; }
  }

  Film film;
  if (project == "intro" || project == "engine_intro") film = makeEngineIntro();
  else if (project == "hello") film = makeHello();
  else if (project == "showcase" || project == "script" || project == "screen") film = makeScriptDemo();
  else if (project == "poem" || project == "slow" || project == "slow_down") film = makePoem();
  else if (project == "motion" || project == "motion_study") film = makeMotion();
  else {
    std::fprintf(stderr, "unknown project '%s' (try intro or hello)\n", project.c_str());
    return 2;
  }
  if (ow > 0) film.info.width = ow;
  if (oh > 0) film.info.height = oh;
  if (ofps > 0) film.info.fps = ofps;
  if (osamples > 0) film.info.samples = osamples;
  if (end < 0 || end > film.info.duration) end = film.info.duration;

  if (assets.empty()) {
    if (exists("assets/fonts/Inter-Variable.ttf")) assets = "assets/fonts";
    else if (exists(LOOM_ASSET_DIR "/Inter-Variable.ttf")) assets = LOOM_ASSET_DIR;
    else {
      char exe[4096];
      ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
      if (n > 0) {
        exe[n] = 0;
        std::string base = dirOf(exe) + "/../assets/fonts";
        if (exists(base + "/Inter-Variable.ttf")) assets = base;
      }
    }
  }
  if (assets.empty()) {
    std::fprintf(stderr, "font assets not found; run from the repo or pass --assets\n");
    return 3;
  }

  int W = film.info.width, H = film.info.height;
  double fps = film.info.fps;
  int samples = std::max(1, film.info.samples);

  std::printf("[loom] project=%s  %dx%d @ %.0f  %.2fs  samples=%d\n", project.c_str(), W, H, fps,
              film.info.duration, samples);

  GLContext ctx;
  if (!ctx.init()) return 4;
  FontManager fonts;
  if (!fonts.init(assets)) return 5;
  Renderer renderer;
  if (!renderer.init(W, H)) return 6;
  Studio studio(renderer, fonts, W, H);
  if (film.setup) film.setup(studio);

  // Soundtrack before video so it can be muxed in a single ffmpeg pass.
  std::string wav;
  if (audio && film.score) {
    Music music(film.info.duration, film.info.bpm);
    film.score(music);
    wav = "out/" + project + "_audio.wav";
    mkdirs("out");
    music.writeWav(wav);
    if (audioOnly) {
      renderer.shutdown();
      ctx.shutdown();
      return 0;
    }
  }

  Canvas overlay;
  overlay.begin(W, H, 1.5f);

  auto renderFrame = [&](double t, std::vector<uint8_t>& px) {
    renderer.beginFrame();
    for (int i = 0; i < samples; ++i) {
      double off = film.info.shutter * (((i + 0.5) / samples) - 0.5) / fps;
      SceneFrame scene;
      film.build(scene, studio, t + off);
      renderer.subframe(scene, t + off);
    }
    overlay.begin(W, H, 1.5f);
    if (film.overlay) film.overlay(overlay, studio, t);
    GLuint ov = overlay.finish();
    renderer.finishFrame(ov, 1.0f, px);
  };

  if (!stills.empty()) {
    std::string dir = out.empty() ? "out" : dirOf(out);
    mkdirs(dir);
    size_t pos = 0;
    int idx = 0;
    while (pos <= stills.size()) {
      size_t comma = stills.find(',', pos);
      std::string item = stills.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
      if (!item.empty()) {
        double t = std::atof(item.c_str());
        std::vector<uint8_t> px;
        renderFrame(t, px);
        char path[1024];
        std::snprintf(path, sizeof(path), "%s/%s_%03d_%.2fs.png", dir.c_str(), project.c_str(), idx++, t);
        writePng(path, px, W, H);
        std::printf("[loom] still %s\n", path);
      }
      if (comma == std::string::npos) break;
      pos = comma + 1;
    }
    renderer.shutdown();
    ctx.shutdown();
    return 0;
  }

  if (out.empty()) out = "out/" + project + ".mp4";
  mkdirs(dirOf(out));
  VideoWriter video;
  if (!video.open(out, W, H, fps, wav, 16)) return 7;

  int total = std::max(1, (int)std::round((end - start) * fps));
  std::vector<uint8_t> px;
  auto t0 = std::chrono::steady_clock::now();
  for (int f = 0; f < total; ++f) {
    double t = start + (double)f / fps;
    renderFrame(t, px);
    video.write(px);
    if (f % 30 == 0 || f == total - 1) {
      auto now = std::chrono::steady_clock::now();
      double el = std::chrono::duration<double>(now - t0).count();
      double rate = (f + 1) / std::max(0.001, el);
      double eta = (total - f - 1) / std::max(0.001, rate);
      std::printf("\r[loom] frame %d/%d  %.1f fps  eta %.0fs   ", f + 1, total, rate, eta);
      std::fflush(stdout);
    }
  }
  std::printf("\n");
  bool ok = video.close();
  auto t1 = std::chrono::steady_clock::now();
  std::printf("[loom] %s in %.1fs -> %s\n", ok ? "rendered" : "FAILED",
              std::chrono::duration<double>(t1 - t0).count(), out.c_str());
  renderer.shutdown();
  ctx.shutdown();
  return ok ? 0 : 8;
}
