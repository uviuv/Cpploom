// Loom Engine — FFmpeg pipe and PNG output.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace loom {

std::string findFfmpeg();
bool writePng(const std::string& path, const std::vector<uint8_t>& rgba, int w, int h);

class VideoWriter {
 public:
  ~VideoWriter();
  // Opens ffmpeg (optionally with an audio file as a second input).
  bool open(const std::string& path, int width, int height, double fps,
            const std::string& audioPath = "", int crf = 16);
  void write(const std::vector<uint8_t>& rgba);
  bool close();
  bool isOpen() const { return pipe_ != nullptr; }

 private:
  FILE* pipe_ = nullptr;
  int w_ = 0, h_ = 0;
  size_t expected_ = 0;
  bool ok_ = true;
  std::string path_;
};

} // namespace loom
