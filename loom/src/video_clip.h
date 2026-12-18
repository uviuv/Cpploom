// Loom Engine — sequential video decoder used as a dynamic texture.
// Frames are decoded by the bundled ffmpeg CLI and cached in RAM, so the
// engine itself stays free of libav* link dependencies.
#pragma once
#include "glutil.h"
#include <deque>
#include <string>
#include <vector>

namespace loom {

class VideoClip {
 public:
  VideoClip() = default;
  ~VideoClip();
  bool open(const std::string& path, int width, int height, double fps,
            double inPointSeconds = 0.0, bool loop = false);
  // t is seconds from the clip's in-point. Uploads only when the frame changes.
  GLuint textureAt(double t);
  GLuint texture() const { return tex_; }
  int width() const { return w_; }
  int height() const { return h_; }
  bool ok() const { return pipe_ != nullptr; }

 private:
  bool startDecoder();
  bool readFrame(std::vector<uint8_t>& out);
  void restart();
  FILE* pipe_ = nullptr;
  std::string path_;
  int w_ = 0, h_ = 0;
  double fps_ = 60.0;
  int64_t skip_ = 0;
  int64_t nextIndex_ = 0;
  int64_t uploaded_ = -1;
  bool loop_ = false;
  bool eof_ = false;
  GLuint tex_ = 0;
  std::vector<uint8_t> current_;
  std::deque<std::pair<int64_t, std::vector<uint8_t>>> cache_;
};

} // namespace loom
