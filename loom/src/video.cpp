#include "video.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

namespace loom {

static bool execExists(const std::string& p) { return !p.empty() && access(p.c_str(), X_OK) == 0; }

std::string findFfmpeg() {
  const char* env = std::getenv("FFMPEG");
  if (env && execExists(env)) return env;
  const char* candidates[] = {
      ".tools/ffmpeg", "../.tools/ffmpeg", "../../.tools/ffmpeg",
      "/usr/bin/ffmpeg", "/usr/local/bin/ffmpeg", "ffmpeg"};
  for (auto c : candidates) {
    if (execExists(c)) return c;
  }
  return "";
}

static std::string quote(const std::string& s) {
  std::string out = "'";
  for (char c : s) {
    if (c == '\'') out += "'\\''";
    else out += c;
  }
  out += "'";
  return out;
}

bool writePng(const std::string& path, const std::vector<uint8_t>& rgba, int w, int h) {
  return stbi_write_png(path.c_str(), w, h, 4, rgba.data(), w * 4) != 0;
}

bool VideoWriter::open(const std::string& path, int width, int height, double fps,
                       const std::string& audioPath, int crf) {
  std::string ff = findFfmpeg();
  if (ff.empty()) {
    std::fprintf(stderr, "[video] ffmpeg not found; use --png or set FFMPEG\n");
    return false;
  }
  w_ = width; h_ = height;
  expected_ = (size_t)width * height * 4;
  path_ = path;
  char cmd[4096];
  std::snprintf(cmd, sizeof(cmd),
                "%s -y -hide_banner -loglevel error "
                "-f rawvideo -pix_fmt rgba -s %dx%d -r %.6f -i - "
                "%s%s%s"
                "-map 0:v:0 %s-c:v libx264 -preset medium -crf %d -pix_fmt yuv420p "
                "-movflags +faststart %s",
                quote(ff).c_str(), width, height, fps,
                audioPath.empty() ? "" : "-i ", audioPath.empty() ? "" : quote(audioPath).c_str(),
                audioPath.empty() ? "" : " ",
                audioPath.empty() ? "" : "-map 1:a:0 ",
                crf, quote(path).c_str());
  pipe_ = popen(cmd, "w");
  if (!pipe_) {
    std::fprintf(stderr, "[video] failed to start ffmpeg\n");
    return false;
  }
  ok_ = true;
  std::printf("[video] %s  (%dx%d @ %.0f)\n", path.c_str(), width, height, fps);
  return true;
}

void VideoWriter::write(const std::vector<uint8_t>& rgba) {
  if (!pipe_ || !ok_) return;
  if (rgba.size() != expected_) {
    std::fprintf(stderr, "[video] frame size mismatch %zu != %zu\n", rgba.size(), expected_);
    ok_ = false;
    return;
  }
  if (std::fwrite(rgba.data(), 1, rgba.size(), pipe_) != rgba.size()) {
    std::fprintf(stderr, "[video] short write to ffmpeg\n");
    ok_ = false;
  }
}

bool VideoWriter::close() {
  if (!pipe_) return false;
  int rc = pclose(pipe_);
  pipe_ = nullptr;
  if (rc != 0) std::fprintf(stderr, "[video] ffmpeg exited with %d\n", rc);
  return rc == 0 && ok_;
}

VideoWriter::~VideoWriter() {
  if (pipe_) pclose(pipe_);
}

} // namespace loom
