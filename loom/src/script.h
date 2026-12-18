// Loom Engine — tiny copy-driven storyboard format.
//
//   film: screen-to-scene
//   duration: 18
//   fps: 60
//   video: out/engine_intro_720p.mp4
//
//   scene title 0 3.4
//   text: 把你的录屏
//   text2: 变成产品片。
//   sub: Turn any screen recording into a film.
//
//   scene screen 3.4 11.2
//   video_in: 4.0
//   caption: 自动运镜 · 3D 窗口
//
//   scene features 11.2 15.2
//   - 2D Canvas | 矢量 UI 与中文排版
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace loom {

struct ScriptScene {
  std::string type;
  double start = 0, end = 0;
  std::string kicker, text, text2, sub, caption, captionEn, title, tagline;
  std::string video;
  double videoIn = 0, videoFps = 60;
  double zoom0 = 1.0, zoom1 = 1.16;
  std::vector<std::pair<std::string, std::string>> items;
};

struct Script {
  std::string id = "showcase";
  std::string title = "Untitled";
  double duration = 18.0;
  double fps = 60.0;
  double bpm = 120.0;
  std::string video;
  double videoFps = 60.0;
  std::vector<ScriptScene> scenes;

  bool load(const std::string& path);
  const ScriptScene* at(double t) const;
  std::string videoPathFor(const ScriptScene& s) const {
    return s.video.empty() ? video : s.video;
  }
};

} // namespace loom
