// Loom GFX — headless OpenGL 3.3 core context (hidden Win32 window / surfaceless EGL).
#pragma once
#include <string>

namespace loom::gfx {

class Context {
 public:
  bool init();
  void shutdown();
  std::string info() const { return info_; }

 private:
  std::string info_;
#ifdef _WIN32
  void* hwnd_ = nullptr;
  void* hdc_ = nullptr;
  void* hglrc_ = nullptr;
#else
  void* display_ = nullptr;
  void* eglCtx_ = nullptr;
#endif
};

} // namespace loom::gfx
