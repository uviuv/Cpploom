// Loom Engine — headless EGL context and small OpenGL ES 3 helpers.
#pragma once
#include "core.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace loom {

inline void glLogError(const char* where) {
  GLenum e = glGetError();
  if (e != GL_NO_ERROR) std::fprintf(stderr, "[gl] error 0x%x at %s\n", e, where);
}

struct GLContext {
  EGLDisplay dpy = EGL_NO_DISPLAY;
  EGLContext ctx = EGL_NO_CONTEXT;
  EGLSurface surf = EGL_NO_SURFACE;
  int width = 0, height = 0;

  bool init() {
    auto queryDevices = (PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
    auto queryDeviceString = (PFNEGLQUERYDEVICESTRINGEXTPROC)eglGetProcAddress("eglQueryDeviceStringEXT");
    auto getPlatformDisplay = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    auto readVendor = [](const char* drm) -> int {
      if (!drm) return -1;
      const char* base = std::strrchr(drm, '/');
      base = base ? base + 1 : drm;
      char path[256];
      std::snprintf(path, sizeof(path), "/sys/class/drm/%s/device/vendor", base);
      FILE* f = std::fopen(path, "r");
      if (!f) return -1;
      int v = -1;
      if (std::fscanf(f, "%x", &v) != 1) v = -1;
      std::fclose(f);
      return v;
    };
    bool software = false;
    int chosen = -1;
    const char* pref = std::getenv("LOOM_GPU");
    EGLDeviceEXT devs[8];
    EGLint nd = 0;
    if (queryDevices && queryDeviceString && getPlatformDisplay && queryDevices(8, devs, &nd)) {
      struct Info { int vendor; bool sw; const char* drm; };
      Info info[8];
      for (int i = 0; i < nd; ++i) {
        const char* ext = queryDeviceString(devs[i], EGL_EXTENSIONS);
        const char* drm = queryDeviceString(devs[i], EGL_DRM_DEVICE_FILE_EXT);
        info[i].sw = ext && std::strstr(ext, "software");
        info[i].drm = drm;
        info[i].vendor = info[i].sw ? -2 : readVendor(drm);
        std::printf("[loom] EGL device %d: %s vendor=0x%x%s\n", i, drm ? drm : "?",
                    info[i].vendor, info[i].sw ? " (software)" : "");
      }
      if (pref && *pref) {
        if (std::strcmp(pref, "software") == 0 || std::strcmp(pref, "llvmpipe") == 0)
          software = true;
        else if (std::strcmp(pref, "intel") == 0) chosen = 0x8086;
        else if (std::strcmp(pref, "amd") == 0 || std::strcmp(pref, "radeon") == 0) chosen = 0x1002;
        else if (std::strcmp(pref, "nvidia") == 0) chosen = 0x10de;
        else {
          int idx = std::atoi(pref);
          if (idx >= 0 && idx < nd) { chosen = info[idx].vendor; if (info[idx].sw) software = true; }
        }
      }
      int fallback = -1;
      for (int i = 0; i < nd; ++i) {
        if (info[i].sw) { if (fallback < 0) fallback = i; continue; }
        if (software) continue;
        if (chosen >= 0 && info[i].vendor != chosen) continue;
        if (chosen < 0 && info[i].vendor != 0x8086) continue; // prefer Intel on hybrid systems
        dpy = getPlatformDisplay(EGL_PLATFORM_DEVICE_EXT, devs[i], nullptr);
        if (dpy != EGL_NO_DISPLAY) { chosen = info[i].vendor; break; }
      }
      if (dpy == EGL_NO_DISPLAY && fallback >= 0) {
        dpy = getPlatformDisplay(EGL_PLATFORM_DEVICE_EXT, devs[fallback], nullptr);
        software = true;
      }
    }
    if (dpy == EGL_NO_DISPLAY) {
      if (getPlatformDisplay)
        dpy = getPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
      if (dpy == EGL_NO_DISPLAY) dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }
    if (dpy == EGL_NO_DISPLAY) { std::fprintf(stderr, "[egl] no display\n"); return false; }
    EGLint maj, min;
    if (!eglInitialize(dpy, &maj, &min)) {
      std::fprintf(stderr, "[egl] initialize failed 0x%x\n", eglGetError());
      return false;
    }
    EGLint cfgAttrs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_NONE};
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(dpy, cfgAttrs, &cfg, 1, &n) || n < 1) {
      std::fprintf(stderr, "[egl] no config 0x%x\n", eglGetError());
      return false;
    }
    EGLint pb[] = {EGL_WIDTH, 8, EGL_HEIGHT, 8, EGL_NONE};
    surf = eglCreatePbufferSurface(dpy, cfg, pb);
    eglBindAPI(EGL_OPENGL_ES_API);
    EGLint ctxAttrs[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE};
    ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctxAttrs);
    if (ctx == EGL_NO_CONTEXT) { std::fprintf(stderr, "[egl] no context 0x%x\n", eglGetError()); return false; }
    if (!eglMakeCurrent(dpy, surf, surf, ctx)) { std::fprintf(stderr, "[egl] make current failed\n"); return false; }
    std::printf("[loom] GPU: %s | %s%s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION),
                software ? " [software]" : "");
    std::printf("[loom] EGL: %s\n", eglQueryString(dpy, EGL_VENDOR));
    return true;
  }

  void shutdown() {
    eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (ctx != EGL_NO_CONTEXT) eglDestroyContext(dpy, ctx);
    if (surf != EGL_NO_SURFACE) eglDestroySurface(dpy, surf);
    if (dpy != EGL_NO_DISPLAY) eglTerminate(dpy);
  }
};

inline GLuint compileShader(GLenum type, const char* src, const char* name = "shader") {
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &src, nullptr);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
    std::string log(len + 1, '\0');
    glGetShaderInfoLog(s, len, nullptr, log.data());
    std::fprintf(stderr, "[gl] compile %s failed:\n%s\n", name, log.c_str());
    glDeleteShader(s);
    return 0;
  }
  return s;
}

inline GLuint makeProgram(const char* vs, const char* fs, const char* name = "program") {
  GLuint v = compileShader(GL_VERTEX_SHADER, vs, name);
  GLuint f = compileShader(GL_FRAGMENT_SHADER, fs, name);
  if (!v || !f) return 0;
  GLuint p = glCreateProgram();
  glAttachShader(p, v);
  glAttachShader(p, f);
  glLinkProgram(p);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
    std::string log(len + 1, '\0');
    glGetProgramInfoLog(p, len, nullptr, log.data());
    std::fprintf(stderr, "[gl] link %s failed:\n%s\n", name, log.c_str());
    glDeleteProgram(p);
    p = 0;
  }
  glDeleteShader(v);
  glDeleteShader(f);
  return p;
}

// Uniform helpers ---------------------------------------------------------
inline void u1i(GLuint p, const char* n, int v) { glUniform1i(glGetUniformLocation(p, n), v); }
inline void u1f(GLuint p, const char* n, float v) { glUniform1f(glGetUniformLocation(p, n), v); }
inline void u2f(GLuint p, const char* n, float a, float b) { glUniform2f(glGetUniformLocation(p, n), a, b); }
inline void u3f(GLuint p, const char* n, Vec3 v) { glUniform3f(glGetUniformLocation(p, n), v.x, v.y, v.z); }
inline void u3f(GLuint p, const char* n, Color c) { glUniform3f(glGetUniformLocation(p, n), c.r, c.g, c.b); }
inline void u4f(GLuint p, const char* n, Color c) { glUniform4f(glGetUniformLocation(p, n), c.r, c.g, c.b, c.a); }
inline void uMat4(GLuint p, const char* n, const Mat4& m) { glUniformMatrix4fv(glGetUniformLocation(p, n), 1, GL_FALSE, m.m); }

// Texture / framebuffer helpers ------------------------------------------
inline GLuint createTexture2D(int w, int h, GLenum internal, GLenum format, GLenum type,
                              const void* data = nullptr, bool linear = true, bool mip = false) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, format, type, data);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : (linear ? GL_LINEAR : GL_NEAREST));
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  if (mip) glGenerateMipmap(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, 0);
  return t;
}

struct Framebuffer {
  GLuint fbo = 0;
  GLuint color = 0;
  GLuint depth = 0;
  int w = 0, h = 0;
  bool floatColor = false;

  bool create(int width, int height, bool useFloat = false, bool withDepth = true, bool mip = false) {
    w = width; h = height; floatColor = useFloat;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    color = createTexture2D(w, h, useFloat ? GL_RGBA16F : GL_RGBA8, GL_RGBA,
                            useFloat ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr, true, mip);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    if (withDepth) {
      glGenTextures(1, &depth);
      glBindTexture(GL_TEXTURE_2D, depth);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
      std::fprintf(stderr, "[gl] framebuffer incomplete (%dx%d float=%d)\n", w, h, (int)useFloat);
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
  }
  void destroy() {
    if (color) glDeleteTextures(1, &color);
    if (depth) glDeleteTextures(1, &depth);
    if (fbo) glDeleteFramebuffers(1, &fbo);
    color = depth = fbo = 0;
  }
  void bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
  }
};

// Fullscreen triangle (no VBO needed).
struct ScreenPass {
  GLuint vao = 0;
  void init() { glGenVertexArrays(1, &vao); }
  void draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }
};

// A reusable quad for 2D/3D textured or solid rectangles.
struct QuadMesh {
  GLuint vao = 0, vbo = 0;
  void init() {
    float verts[] = {
        // pos x,y   uv u,v
        -0.5f, -0.5f, 0, 0,
         0.5f, -0.5f, 1, 0,
         0.5f,  0.5f, 1, 1,
        -0.5f, -0.5f, 0, 0,
         0.5f,  0.5f, 1, 1,
        -0.5f,  0.5f, 0, 1,
    };
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);
  }
  void draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
};

struct MeshData {
  std::vector<float> vertices; // pos3, normal3, tangent3, uv2
  std::vector<uint32_t> indices;
  GLuint vao = 0, vbo = 0, ebo = 0;
  int count = 0;

  void upload() {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);
    const int stride = 11 * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(9 * sizeof(float)));
    glBindVertexArray(0);
    count = (int)indices.size();
  }
  void draw() const {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, nullptr);
  }
};

} // namespace loom
