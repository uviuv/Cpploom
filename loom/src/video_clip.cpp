#include "video_clip.h"
#include "video.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace loom {

static std::string q(const std::string& s) {
  std::string out = "'";
  for (char c : s) {
    if (c == '\'') out += "'\\''";
    else out += c;
  }
  out += "'";
  return out;
}

VideoClip::~VideoClip() {
  if (pipe_) {
    ::pclose(pipe_);
    pipe_ = nullptr;
  }
  // The GL texture is intentionally left to the process teardown: the film
  // outlives the EGL context in main(), so deleting it here could touch a
  // destroyed context.
}

bool VideoClip::startDecoder() {
  std::string ff = findFfmpeg();
  if (ff.empty()) {
    std::fprintf(stderr, "[video-clip] ffmpeg not found\n");
    return false;
  }
  char vf[256];
  std::snprintf(vf, sizeof(vf), "scale=%d:%d,fps=%.6f,vflip", w_, h_, fps_);
  std::string cmd = q(ff) + " -v quiet -an -i " + q(path_) + " -vf " + q(vf) +
                    " -pix_fmt rgba -f rawvideo - 2>/dev/null";
  pipe_ = ::popen(cmd.c_str(), "r");
  if (!pipe_) {
    std::fprintf(stderr, "[video-clip] cannot start decoder for %s\n", path_.c_str());
    return false;
  }
  nextIndex_ = 0;
  eof_ = false;
  cache_.clear();
  uploaded_ = -1;
  return true;
}

bool VideoClip::readFrame(std::vector<uint8_t>& out) {
  if (!pipe_) return false;
  out.resize((size_t)w_ * h_ * 4);
  size_t n = std::fread(out.data(), 1, out.size(), pipe_);
  if (n != out.size()) return false;
  return true;
}

void VideoClip::restart() {
  if (pipe_) {
    ::pclose(pipe_);
    pipe_ = nullptr;
  }
  cache_.clear();
  current_.clear();
  if (!startDecoder()) return;
  std::vector<uint8_t> tmp((size_t)w_ * h_ * 4);
  for (int64_t i = 0; i < skip_; ++i) {
    if (!readFrame(tmp)) break;
  }
}

bool VideoClip::open(const std::string& path, int w, int h, double fps, double inPoint,
                     bool loop) {
  path_ = path;
  w_ = w;
  h_ = h;
  fps_ = std::max(1.0, fps);
  loop_ = loop;
  skip_ = (int64_t)std::llround(std::max(0.0, inPoint) * fps_);
  if (!startDecoder()) return false;
  current_.resize((size_t)w_ * h_ * 4);
  for (int64_t i = 0; i < skip_; ++i) {
    if (!readFrame(current_)) {
      std::fprintf(stderr, "[video-clip] source shorter than in-point (%.2fs)\n", inPoint);
      break;
    }
  }
  if (!tex_) {
    glGenTextures(1, &tex_);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w_, h_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
  }
  std::printf("[video-clip] %s  %dx%d @ %.0f  in=%.2fs\n", path.c_str(), w_, h_, fps_, inPoint);
  return true;
}

GLuint VideoClip::textureAt(double t) {
  if (!pipe_ || !tex_) return tex_;
  int64_t target = (int64_t)std::floor(std::max(0.0, t) * fps_ + 1e-6);
  if (target < 0) target = 0;
  while (nextIndex_ <= target && !eof_) {
    std::vector<uint8_t> f;
    if (!readFrame(f)) {
      eof_ = true;
      break;
    }
    cache_.emplace_back(nextIndex_, std::move(f));
    if (cache_.size() > 12) cache_.pop_front();
    ++nextIndex_;
  }
  if (cache_.empty()) return tex_;
  auto best = cache_.begin();
  for (auto it = cache_.begin(); it != cache_.end(); ++it) {
    if (it->first <= target) best = it;
  }
  if (uploaded_ != best->first) {
    glBindTexture(GL_TEXTURE_2D, tex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w_, h_, GL_RGBA, GL_UNSIGNED_BYTE,
                    best->second.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    uploaded_ = best->first;
  }
  return tex_;
}

} // namespace loom
