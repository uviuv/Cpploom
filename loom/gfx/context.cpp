// Loom GFX — headless OpenGL 3.3 core context.
// Windows (WGL, hidden window) is the primary, tested path. The Linux surfaceless-EGL
// branch below is isolated behind #ifndef _WIN32 and is never compiled into the Windows build.
#include "context.h"
#include "gl33.h"
#include <cstdio>

namespace loom::gfx {

#ifdef _WIN32

using WglCreateContextAttribs = void*(LOOM_API*)(void*, void*, const int*);
constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091;
constexpr int WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092;
constexpr int WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126;
constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x0001;

bool Context::init() {
  HINSTANCE inst = GetModuleHandleA(nullptr);
  WNDCLASSA wc{};
  wc.lpfnWndProc = DefWindowProcA;
  wc.hInstance = inst;
  wc.lpszClassName = "LoomGfxHiddenWindow";
  RegisterClassA(&wc);
  HWND hw = CreateWindowA(wc.lpszClassName, "", WS_POPUP, 0, 0, 32, 32, nullptr, nullptr, inst, nullptr);
  if (!hw) { std::fprintf(stderr, "[gfx] CreateWindow failed\n"); return false; }
  HDC dc = GetDC(hw);
  PIXELFORMATDESCRIPTOR pfd{};
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 24;
  pfd.cStencilBits = 8;
  pfd.iLayerType = PFD_MAIN_PLANE;
  int pf = ChoosePixelFormat(dc, &pfd);
  if (!pf || !SetPixelFormat(dc, pf, &pfd)) {
    std::fprintf(stderr, "[gfx] SetPixelFormat failed\n");
    return false;
  }
  HGLRC dummy = wglCreateContext(dc);
  if (!dummy || !wglMakeCurrent(dc, dummy)) {
    std::fprintf(stderr, "[gfx] wglCreateContext failed\n");
    return false;
  }
  auto createAttribs = (WglCreateContextAttribs)wglGetProcAddress("wglCreateContextAttribsARB");
  HGLRC ctx = nullptr;
  if (createAttribs) {
    const int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, 3, WGL_CONTEXT_MINOR_VERSION_ARB, 3,
                           WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
    ctx = (HGLRC)createAttribs(dc, nullptr, attribs);
  }
  wglMakeCurrent(dc, nullptr);
  wglDeleteContext(dummy);
  if (!ctx || !wglMakeCurrent(dc, ctx)) {
    std::fprintf(stderr, "[gfx] OpenGL 3.3 core context unavailable\n");
    return false;
  }
  hwnd_ = hw;
  hdc_ = dc;
  hglrc_ = ctx;
  if (!gl33::load()) return false;
  const char* ver = (const char*)glGetString(GL_VERSION);
  const char* ren = (const char*)glGetString(GL_RENDERER);
  info_ = std::string(ver ? ver : "?") + " | " + (ren ? ren : "?");
  return true;
}

void Context::shutdown() {
  if (hglrc_) { wglMakeCurrent((HDC)hdc_, nullptr); wglDeleteContext((HGLRC)hglrc_); }
  if (hdc_ && hwnd_) ReleaseDC((HWND)hwnd_, (HDC)hdc_);
  if (hwnd_) DestroyWindow((HWND)hwnd_);
  hglrc_ = hdc_ = hwnd_ = nullptr;
}

#else

// Linux: surfaceless EGL with a desktop-GL core context (via dlopen, no link-time headers).
namespace {
using EGLDisplay = void*;
using EGLConfig = void*;
using EGLContext = void*;
using EGLSurface = void*;
struct EglApi {
  EGLDisplay (*getPlatformDisplay)(unsigned int, void*, const int*) = nullptr;
  EGLDisplay (*getDisplay)(void*) = nullptr;
  int (*initialize)(EGLDisplay, int*, int*) = nullptr;
  int (*bindAPI)(unsigned int) = nullptr;
  int (*chooseConfig)(EGLDisplay, const int*, EGLConfig*, int, int*) = nullptr;
  EGLContext (*createContext)(EGLDisplay, EGLConfig, EGLContext, const int*) = nullptr;
  int (*makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
  void* lib = nullptr;
  bool load() {
    lib = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!lib) return false;
#define LOOM_EGL(f) *(void**)(&f) = dlsym(lib, #f); if (!f) return false;
    LOOM_EGL(getPlatformDisplay) LOOM_EGL(getDisplay) LOOM_EGL(initialize) LOOM_EGL(bindAPI)
    LOOM_EGL(chooseConfig) LOOM_EGL(createContext) LOOM_EGL(makeCurrent)
#undef LOOM_EGL
    return true;
  }
};
} // namespace

bool Context::init() {
  EglApi egl;
  if (!egl.load()) { std::fprintf(stderr, "[gfx] libEGL.so.1 not found\n"); return false; }
  EGLDisplay dpy = egl.getPlatformDisplay(0x31DD /*EGL_PLATFORM_SURFACELESS_MESA*/, nullptr, nullptr);
  if (!dpy) dpy = egl.getDisplay(nullptr);
  if (!dpy || !egl.initialize(dpy, nullptr, nullptr)) { std::fprintf(stderr, "[gfx] eglInitialize failed\n"); return false; }
  if (!egl.bindAPI(0x30A0 /*EGL_OPENGL_API*/)) { std::fprintf(stderr, "[gfx] no desktop GL API\n"); return false; }
  const int cfgAttribs[] = {0x3040 /*EGL_SURFACE_TYPE*/, 0x0001 /*PBUFFER_BIT*/, 0x3033 /*EGL_RENDERABLE_TYPE*/,
                            0x0008 /*EGL_OPENGL_BIT*/, 0x3021 /*EGL_ALPHA_SIZE*/, 8, 0};
  EGLConfig cfg = nullptr;
  int n = 0;
  egl.chooseConfig(dpy, cfgAttribs, &cfg, 1, &n);
  if (n < 1) { std::fprintf(stderr, "[gfx] no EGL config\n"); return false; }
  const int ctxAttribs[] = {0x3098, 3, 0x30FB, 3, 0x30FD, 0x0001, 0};
  EGLContext ctx = egl.createContext(dpy, cfg, nullptr, ctxAttribs);
  if (!ctx || !egl.makeCurrent(dpy, nullptr, nullptr, ctx)) { std::fprintf(stderr, "[gfx] eglMakeCurrent failed\n"); return false; }
  display_ = dpy;
  eglCtx_ = ctx;
  if (!gl33::load()) return false;
  const char* ver = (const char*)glGetString(GL_VERSION);
  const char* ren = (const char*)glGetString(GL_RENDERER);
  info_ = std::string(ver ? ver : "?") + " | " + (ren ? ren : "?");
  return true;
}

void Context::shutdown() { display_ = eglCtx_ = nullptr; }

#endif

} // namespace loom::gfx
