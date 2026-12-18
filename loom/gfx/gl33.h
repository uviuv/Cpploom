// Loom GFX — minimal OpenGL 3.3 core loader. No third-party headers, no loader library.
// Windows: opengl32.dll + wglGetProcAddress. Linux: dlopen("libGL.so.1") + glXGetProcAddress.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define LOOM_API __stdcall
#else
#include <dlfcn.h>
#define LOOM_API
#endif

// ---------------------------------------------------------------- GL types
using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLbyte = signed char;
using GLshort = short;
using GLint = int;
using GLsizei = int;
using GLubyte = unsigned char;
using GLushort = unsigned short;
using GLuint = unsigned int;
using GLfloat = float;
using GLclampf = float;
using GLdouble = double;
using GLintptr = ptrdiff_t;
using GLsizeiptr = ptrdiff_t;
using GLchar = char;

// ---------------------------------------------------------------- GL constants
constexpr GLenum GL_FALSE = 0, GL_TRUE = 1, GL_NONE = 0, GL_ZERO = 0, GL_ONE = 1;
constexpr GLbitfield GL_DEPTH_BUFFER_BIT = 0x0100, GL_STENCIL_BUFFER_BIT = 0x0400,
                      GL_COLOR_BUFFER_BIT = 0x4000;
constexpr GLenum GL_POINTS = 0x0000, GL_LINES = 0x0001, GL_TRIANGLES = 0x0004,
    GL_LEQUAL = 0x0203, GL_LESS = 0x0201, GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303,
    GL_FRONT = 0x0404, GL_BACK = 0x0405, GL_CW = 0x0900, GL_CCW = 0x0901, GL_CULL_FACE = 0x0B44,
    GL_DEPTH_TEST = 0x0B71, GL_BLEND = 0x0BE2, GL_UNPACK_ALIGNMENT = 0x0CF5, GL_PACK_ALIGNMENT = 0x0D05,
    GL_TEXTURE_2D = 0x0DE1, GL_DEPTH_COMPONENT = 0x1902, GL_RED = 0x1903, GL_RGB = 0x1907,
    GL_RGBA = 0x1908, GL_FLOAT = 0x1406, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_SHORT = 0x1403,
    GL_UNSIGNED_INT = 0x1405, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_LINEAR_MIPMAP_NEAREST = 0x2701,
    GL_LINEAR_MIPMAP_LINEAR = 0x2703, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801,
    GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_REPEAT = 0x2901,
    GL_RGBA16F = 0x881A, GL_RGBA32F = 0x8814, GL_STATIC_DRAW = 0x88E4, GL_ARRAY_BUFFER = 0x8892,
    GL_ELEMENT_ARRAY_BUFFER = 0x8893, GL_CLAMP_TO_EDGE = 0x812F, GL_MIRRORED_REPEAT = 0x8370,
    GL_TEXTURE_WRAP_R = 0x8072, GL_DEPTH_COMPONENT24 = 0x81A6, GL_RG = 0x8227, GL_RG16F = 0x822F,
    GL_TEXTURE_BASE_LEVEL = 0x813C, GL_TEXTURE_MAX_LEVEL = 0x813D, GL_VERSION = 0x1F02,
    GL_RENDERER = 0x1F01, GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30,
    GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82, GL_INFO_LOG_LENGTH = 0x8B84,
    GL_FRAMEBUFFER_COMPLETE = 0x8CD5, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00,
    GL_FRAMEBUFFER = 0x8D40, GL_RENDERBUFFER = 0x8D41, GL_MAX_SAMPLES = 0x8D57,
    GL_FRAMEBUFFER_SRGB = 0x8DB9, GL_TEXTURE0 = 0x84C0, GL_TEXTURE_CUBE_MAP = 0x8513,
    GL_TEXTURE_CUBE_MAP_POSITIVE_X = 0x8515, GL_TEXTURE_CUBE_MAP_NEGATIVE_X = 0x8516,
    GL_TEXTURE_CUBE_MAP_POSITIVE_Y = 0x8517, GL_TEXTURE_CUBE_MAP_NEGATIVE_Y = 0x8518,
    GL_TEXTURE_CUBE_MAP_POSITIVE_Z = 0x8519, GL_TEXTURE_CUBE_MAP_NEGATIVE_Z = 0x851A,
    GL_TEXTURE_MAX_ANISOTROPY_EXT = 0x84FE, GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT = 0x84FF,
    GL_TEXTURE_CUBE_MAP_SEAMLESS = 0x884F, GL_MULTISAMPLE = 0x809D, GL_RGBA8 = 0x8058,
    GL_READ_FRAMEBUFFER = 0x8CA8, GL_DRAW_FRAMEBUFFER = 0x8CA9, GL_SRGB8_ALPHA8 = 0x8C43;

// ---------------------------------------------------------------- function table
#define LOOM_GL_FUNCS(X)                                                                        \
  X(void, Enable, (GLenum))                                                                     \
  X(void, Disable, (GLenum))                                                                    \
  X(void, DepthFunc, (GLenum))                                                                  \
  X(void, DepthMask, (GLboolean))                                                               \
  X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                     \
  X(void, Clear, (GLbitfield))                                                                  \
  X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))                                           \
  X(void, CullFace, (GLenum))                                                                   \
  X(void, FrontFace, (GLenum))                                                                  \
  X(void, BlendFunc, (GLenum, GLenum))                                                          \
  X(void, ColorMask, (GLboolean, GLboolean, GLboolean, GLboolean))                              \
  X(const GLubyte*, GetString, (GLenum))                                                        \
  X(GLenum, GetError, (void))                                                                   \
  X(void, GetIntegerv, (GLenum, GLint*))                                                        \
  X(void, PixelStorei, (GLenum, GLint))                                                         \
  X(void, Finish, (void))                                                                       \
  X(void, GenVertexArrays, (GLsizei, GLuint*))                                                  \
  X(void, BindVertexArray, (GLuint))                                                            \
  X(void, DeleteVertexArrays, (GLsizei, const GLuint*))                                         \
  X(void, GenBuffers, (GLsizei, GLuint*))                                                       \
  X(void, BindBuffer, (GLenum, GLuint))                                                         \
  X(void, BufferData, (GLenum, GLsizeiptr, const void*, GLenum))                                \
  X(void, DeleteBuffers, (GLsizei, const GLuint*))                                              \
  X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*))        \
  X(void, EnableVertexAttribArray, (GLuint))                                                    \
  X(void, DrawElements, (GLenum, GLsizei, GLenum, const void*))                                 \
  X(void, DrawArrays, (GLenum, GLint, GLsizei))                                                 \
  X(GLuint, CreateShader, (GLenum))                                                             \
  X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*))                  \
  X(void, CompileShader, (GLuint))                                                              \
  X(void, GetShaderiv, (GLuint, GLenum, GLint*))                                                \
  X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                               \
  X(void, DeleteShader, (GLuint))                                                               \
  X(GLuint, CreateProgram, (void))                                                              \
  X(void, AttachShader, (GLuint, GLuint))                                                       \
  X(void, LinkProgram, (GLuint))                                                                \
  X(void, GetProgramiv, (GLuint, GLenum, GLint*))                                               \
  X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                              \
  X(void, UseProgram, (GLuint))                                                                 \
  X(void, DeleteProgram, (GLuint))                                                              \
  X(GLint, GetUniformLocation, (GLuint, const GLchar*))                                         \
  X(void, Uniform1i, (GLint, GLint))                                                            \
  X(void, Uniform1f, (GLint, GLfloat))                                                          \
  X(void, Uniform2f, (GLint, GLfloat, GLfloat))                                                 \
  X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat))                                        \
  X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat))                               \
  X(void, Uniform3fv, (GLint, GLsizei, const GLfloat*))                                         \
  X(void, Uniform1fv, (GLint, GLsizei, const GLfloat*))                                         \
  X(void, UniformMatrix3fv, (GLint, GLsizei, GLboolean, const GLfloat*))                        \
  X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*))                        \
  X(void, GenTextures, (GLsizei, GLuint*))                                                      \
  X(void, BindTexture, (GLenum, GLuint))                                                        \
  X(void, ActiveTexture, (GLenum))                                                              \
  X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
  X(void, TexParameteri, (GLenum, GLenum, GLint))                                               \
  X(void, TexParameterf, (GLenum, GLenum, GLfloat))                                             \
  X(void, GenerateMipmap, (GLenum))                                                             \
  X(void, DeleteTextures, (GLsizei, const GLuint*))                                             \
  X(void, GenFramebuffers, (GLsizei, GLuint*))                                                  \
  X(void, BindFramebuffer, (GLenum, GLuint))                                                    \
  X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                        \
  X(GLenum, CheckFramebufferStatus, (GLenum))                                                   \
  X(void, DeleteFramebuffers, (GLsizei, const GLuint*))                                         \
  X(void, DrawBuffers, (GLsizei, const GLenum*))                                                \
  X(void, ReadBuffer, (GLenum))                                                                 \
  X(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*))                  \
  X(void, BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)) \
  X(void, GenRenderbuffers, (GLsizei, GLuint*))                                                 \
  X(void, BindRenderbuffer, (GLenum, GLuint))                                                   \
  X(void, RenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei))                              \
  X(void, RenderbufferStorageMultisample, (GLenum, GLsizei, GLenum, GLsizei, GLsizei))          \
  X(void, FramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint))                            \
  X(void, DeleteRenderbuffers, (GLsizei, const GLuint*))

#define LOOM_GL_DECL(ret, name, params) inline ret(LOOM_API *gl##name) params = nullptr;
LOOM_GL_FUNCS(LOOM_GL_DECL)
#undef LOOM_GL_DECL

namespace gl33 {

#ifdef _WIN32
inline void* loadSymbol(const char* name) {
  static HMODULE mod = LoadLibraryA("opengl32.dll");
  PROC p = wglGetProcAddress(name);
  // wglGetProcAddress returns small sentinel values for functions it does not own.
  if (!p || p == (PROC)1 || p == (PROC)2 || p == (PROC)3 || p == (PROC)-1)
    p = mod ? GetProcAddress(mod, name) : nullptr;
  return (void*)p;
}
#else
inline void* loadSymbol(const char* name) {
  static void* lib = dlopen("libGL.so.1", RTLD_LAZY | RTLD_GLOBAL);
  static void* getProc = lib ? dlsym(lib, "glXGetProcAddressARB") : nullptr;
  if (!getProc) getProc = lib ? dlsym(lib, "glXGetProcAddress") : nullptr;
  void* p = getProc ? ((void* (*)(const char*))getProc)(name) : nullptr;
  if (!p && lib) p = dlsym(lib, name);
  return p;
}
#endif

inline bool load() {
#define LOOM_GL_LOAD(ret, name, params)                                     \
  gl##name = (ret(LOOM_API*) params) loadSymbol("gl" #name);              \
  if (!gl##name) {                                                          \
    std::fprintf(stderr, "[gfx] missing GL entry point: gl%s\n", #name);    \
    return false;                                                           \
  }
  LOOM_GL_FUNCS(LOOM_GL_LOAD)
#undef LOOM_GL_LOAD
  return true;
}

} // namespace gl33
