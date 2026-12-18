#include "script.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace loom {

static std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) ++a;
  while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
  return s.substr(a, b - a);
}

bool Script::load(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    std::fprintf(stderr, "[script] cannot open %s\n", path.c_str());
    return false;
  }
  ScriptScene* cur = nullptr;
  std::string line;
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#') continue;
    if (line.rfind("scene ", 0) == 0 || line.rfind("scene\t", 0) == 0) {
      std::istringstream ss(line);
      std::string kw, type;
      double a = 0, b = 0;
      ss >> kw >> type >> a >> b;
      if (type.empty()) continue;
      scenes.push_back({});
      cur = &scenes.back();
      cur->type = type;
      cur->start = a;
      cur->end = (b > a ? b : a + 3.0);
      cur->videoFps = videoFps;
      continue;
    }
    if (line[0] == '-') {
      if (!cur) continue;
      std::string item = trim(line.substr(1));
      size_t bar = item.find('|');
      if (bar == std::string::npos) cur->items.push_back({item, ""});
      else cur->items.push_back({trim(item.substr(0, bar)), trim(item.substr(bar + 1))});
      continue;
    }
    size_t colon = line.find(':');
    if (colon == std::string::npos) continue;
    std::string key = trim(line.substr(0, colon));
    std::string val = trim(line.substr(colon + 1));
    if (!cur) {
      if (key == "film" || key == "id") id = val;
      else if (key == "title") title = val;
      else if (key == "duration") duration = std::atof(val.c_str());
      else if (key == "fps") fps = std::atof(val.c_str());
      else if (key == "bpm") bpm = std::atof(val.c_str());
      else if (key == "video") video = val;
      else if (key == "video_fps") videoFps = std::atof(val.c_str());
      continue;
    }
    if (key == "kicker") cur->kicker = val;
    else if (key == "text") cur->text = val;
    else if (key == "text2") cur->text2 = val;
    else if (key == "sub") cur->sub = val;
    else if (key == "caption") cur->caption = val;
    else if (key == "caption_en") cur->captionEn = val;
    else if (key == "title") cur->title = val;
    else if (key == "tagline") cur->tagline = val;
    else if (key == "video") cur->video = val;
    else if (key == "video_in") cur->videoIn = std::atof(val.c_str());
    else if (key == "video_fps") cur->videoFps = std::atof(val.c_str());
    else if (key == "zoom0") cur->zoom0 = std::atof(val.c_str());
    else if (key == "zoom1") cur->zoom1 = std::atof(val.c_str());
  }
  if (scenes.empty()) {
    std::fprintf(stderr, "[script] %s contains no scenes\n", path.c_str());
    return false;
  }
  std::sort(scenes.begin(), scenes.end(),
            [](const ScriptScene& a, const ScriptScene& b) { return a.start < b.start; });
  double lastEnd = scenes.back().end;
  if (duration < lastEnd) duration = lastEnd;
  if (duration <= 0) duration = lastEnd;
  if (fps <= 0) fps = 60;
  if (bpm <= 0) bpm = 120;
  if (videoFps <= 0) videoFps = 60;
  std::printf("[script] %s: %zu scenes, %.2fs, %.0f fps, %.0f BPM\n", path.c_str(),
              scenes.size(), duration, fps, bpm);
  for (auto& s : scenes)
    std::printf("  scene %-8s %.2f–%.2f  %s\n", s.type.c_str(), s.start, s.end,
                (s.title.empty() ? s.text : s.title).c_str());
  return true;
}

const ScriptScene* Script::at(double t) const {
  if (scenes.empty()) return nullptr;
  for (auto& s : scenes) {
    if (t >= s.start && t < s.end) return &s;
  }
  if (t < scenes.front().start) return &scenes.front();
  return &scenes.back();
}

} // namespace loom
