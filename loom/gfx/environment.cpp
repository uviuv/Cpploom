// Loom GFX — procedural studio environment and IBL prefiltering.
#include "environment.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace loom::gfx {

// ---------------------------------------------------------------- GL helpers
static GLuint compileStage(GLenum type, const char* src, const char* name) {
  GLuint id = glCreateShader(type);
  glShaderSource(id, 1, &src, nullptr);
  glCompileShader(id);
  GLint ok = 0;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    GLsizei n = 0;
    glGetShaderInfoLog(id, sizeof(log), &n, log);
    std::fprintf(stderr, "[gfx] %s %s shader failed:\n%.*s\n", name,
                 type == GL_VERTEX_SHADER ? "vertex" : "fragment", (int)n, log);
    glDeleteShader(id);
    return 0;
  }
  return id;
}

GLuint compileProgram(const char* name, const char* vs, const char* fs) {
  GLuint v = compileStage(GL_VERTEX_SHADER, vs, name), f = compileStage(GL_FRAGMENT_SHADER, fs, name);
  if (!v || !f) return 0;
  GLuint p = glCreateProgram();
  glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
  glDeleteShader(v); glDeleteShader(f);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    GLsizei n = 0;
    glGetProgramInfoLog(p, sizeof(log), &n, log);
    std::fprintf(stderr, "[gfx] %s program link failed:\n%.*s\n", name, (int)n, log);
    glDeleteProgram(p);
    return 0;
  }
  return p;
}

// ---------------------------------------------------------------- shaders
static const char* kScreenVS = R"(#version 330 core
out vec2 v_uv;
void main(){
  vec2 p[3] = vec2[3](vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0));
  v_uv = p[gl_VertexID]*0.5+0.5;
  gl_Position = vec4(p[gl_VertexID], 0.0, 1.0);
}
)";

static const char* kCubeFaceGLSL = R"(
uniform vec3 u_fwd, u_uax, u_vax;
vec3 faceDir(vec2 uv){
  vec2 c = uv*2.0-1.0;
  return normalize(u_fwd + u_uax*c.x + u_vax*c.y);
}
)";

static const char* kEnvFS = R"(#version 330 core
in vec2 v_uv;
out vec4 outColor;
uniform int u_count;
uniform vec3 u_lc[16], u_lax[16], u_lay[16], u_lcol[16];
uniform float u_lsoft[16];
uniform vec3 u_ceil, u_wall, u_floor;
)";
static const char* kEnvFSBody = R"(
void main(){
  vec3 d = faceDir(v_uv);
  vec3 room = mix(u_wall, u_ceil, smoothstep(0.02, 0.9, d.y));
  room = mix(room, u_floor, smoothstep(0.02, -0.8, d.y));
  room *= 0.86 + 0.14*pow(abs(d.y), 0.35);
  vec3 col = room;
  for (int i = 0; i < 16; ++i) {
    if (i >= u_count) break;
    vec3 n = normalize(cross(u_lax[i], u_lay[i]));
    float dn = dot(d, n);
    if (abs(dn) < 1e-4) continue;
    float t = dot(u_lc[i], n) / dn;
    if (t <= 0.0) continue;
    vec3 p = d * t - u_lc[i];
    vec2 q = vec2(dot(p, u_lax[i]) / dot(u_lax[i], u_lax[i]),
                  dot(p, u_lay[i]) / dot(u_lay[i], u_lay[i]));
    float s = max(u_lsoft[i], 0.001);
    float m = (1.0 - smoothstep(1.0 - s, 1.0, abs(q.x))) * (1.0 - smoothstep(1.0 - s, 1.0, abs(q.y)));
    col += u_lcol[i] * m;
  }
  outColor = vec4(col, 1.0);
}
)";

static const char* kSamplingGLSL = R"(
const float PI = 3.14159265;
float radicalInverse_VdC(uint bits){
  bits = (bits << 16u) | (bits >> 16u);
  bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
  bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
  bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
  bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
  return float(bits) * 2.3283064365386963e-10;
}
vec2 hammersley(uint i, uint N){ return vec2(float(i)/float(N), radicalInverse_VdC(i)); }
vec3 importanceSampleGGX(vec2 Xi, vec3 N, float rough){
  float a = rough*rough;
  float phi = 2.0*PI*Xi.x;
  float cosTheta = sqrt((1.0-Xi.y)/(1.0+(a*a-1.0)*Xi.y));
  float sinTheta = sqrt(1.0-cosTheta*cosTheta);
  vec3 H = vec3(cos(phi)*sinTheta, sin(phi)*sinTheta, cosTheta);
  vec3 up = abs(N.z) < 0.999 ? vec3(0.0,0.0,1.0) : vec3(1.0,0.0,0.0);
  vec3 t = normalize(cross(up, N));
  vec3 b = cross(N, t);
  return normalize(t*H.x + b*H.y + N*H.z);
}
)";

static const char* kIrrFS = R"(#version 330 core
in vec2 v_uv;
out vec4 outColor;
uniform samplerCube u_env;
)";
static const char* kIrrBody = R"(
void main(){
  vec3 N = faceDir(v_uv);
  vec3 up = abs(N.y) < 0.999 ? vec3(0.0,1.0,0.0) : vec3(1.0,0.0,0.0);
  vec3 t = normalize(cross(up, N));
  vec3 b = cross(N, t);
  const uint S = 256u;
  vec3 sum = vec3(0.0);
  for (uint i = 0u; i < S; ++i) {
    vec2 Xi = hammersley(i, S);
    float phi = 2.0*PI*Xi.x;
    float cosT = sqrt(1.0-Xi.y), sinT = sqrt(Xi.y);
    vec3 L = t*(cos(phi)*sinT) + b*(sin(phi)*sinT) + N*cosT;
    sum += texture(u_env, L).rgb;
  }
  outColor = vec4(sum/float(S), 1.0);
}
)";

static const char* kPreFS = R"(#version 330 core
in vec2 v_uv;
out vec4 outColor;
uniform samplerCube u_env;
uniform float u_rough;
)";
static const char* kPreBody = R"(
void main(){
  vec3 N = faceDir(v_uv);
  vec3 R = N, V = N;
  float rough = max(u_rough, 0.001);
  const uint S = 192u;
  vec3 sum = vec3(0.0);
  float wsum = 0.0;
  for (uint i = 0u; i < S; ++i) {
    vec3 H = importanceSampleGGX(hammersley(i, S), N, rough);
    vec3 L = normalize(2.0*dot(V, H)*H - V);
    float NoL = dot(N, L);
    if (NoL > 0.0) { sum += textureLod(u_env, L, 0.0).rgb * NoL; wsum += NoL; }
  }
  outColor = vec4(sum/max(wsum, 1e-4), 1.0);
}
)";

static const char* kBrdfFS = R"(#version 330 core
in vec2 v_uv;
out vec4 outColor;
)";
static const char* kBrdfBody = R"(
float G1(float NoX, float k){ return NoX/(NoX*(1.0-k)+k); }
void main(){
  float rough = v_uv.y;
  float NoV = max(v_uv.x, 0.001);
  vec3 V = vec3(sqrt(1.0-NoV*NoV), 0.0, NoV);
  vec3 N = vec3(0.0,0.0,1.0);
  float A = 0.0, B = 0.0;
  const uint S = 512u;
  float k = rough*rough*0.5;
  for (uint i = 0u; i < S; ++i) {
    vec3 H = importanceSampleGGX(hammersley(i, S), N, rough);
    vec3 L = normalize(2.0*dot(V, H)*H - V);
    float NoL = max(L.z, 0.0), NoH = max(H.z, 0.0), VoH = max(dot(V, H), 0.0);
    if (NoL > 0.0) {
      float G = G1(NoV, k) * G1(NoL, k);
      float Gv = (G*VoH)/(NoH*NoV);
      float Fc = pow(1.0-VoH, 5.0);
      A += (1.0-Fc)*Gv;
      B += Fc*Gv;
    }
  }
  outColor = vec4(A/float(S), B/float(S), 0.0, 1.0);
}
)";

static std::string join(const char* head, const char* a, const char* b = "", const char* c = "") {
  return std::string(head) + a + b + c;
}

// ---------------------------------------------------------------- studio default (colour-neutral)
EnvRectLight rectLight(Vec3 center, Vec3 ax, Vec3 ay, Vec3 color, float soft) {
  EnvRectLight l;
  l.center = center; l.axisX = ax; l.axisY = ay; l.color = color; l.soft = soft;
  return l;
}

EnvironmentDesc studioEnvironment() {
  EnvironmentDesc e;
  e.ceiling = Vec3(0.27f, 0.27f, 0.27f);
  e.wall = Vec3(0.17f, 0.17f, 0.17f);
  e.floor = Vec3(0.045f, 0.045f, 0.045f);
  e.roomRadius = 11.f;
  // Large white key softbox overhead/front-left.
  e.lights.push_back(rectLight({-2.2f, 4.8f, 2.6f}, {3.4f, 0, 0}, {0, 0, 2.4f}, Vec3(1.00f, 0.99f, 0.97f) * 9.5f, 0.35f));
  // Tall strip on the right (faintly cool).
  e.lights.push_back(rectLight({5.4f, 1.1f, 0.6f}, {0, 2.4f, 0}, {0, 0, 2.4f}, Vec3(0.95f, 0.98f, 1.00f) * 7.0f, 0.30f));
  // Tall strip on the left (faintly warm).
  e.lights.push_back(rectLight({-5.6f, 0.7f, 1.0f}, {0, 2.1f, 0}, {0, 0, 2.2f}, Vec3(1.00f, 0.98f, 0.95f) * 4.8f, 0.30f));
  // Back-top rim light.
  e.lights.push_back(rectLight({0.4f, 3.6f, -4.8f}, {2.8f, 0, 0}, {0, 1.5f, 0}, Vec3(0.97f, 0.98f, 1.00f) * 6.0f, 0.35f));
  // Low front fill, slightly right.
  e.lights.push_back(rectLight({2.4f, 0.2f, 5.2f}, {0, 1.7f, 0}, {1.5f, 0, 0}, Vec3(1.00f, 1.00f, 1.00f) * 2.6f, 0.45f));
  return e;
}

// ---------------------------------------------------------------- EnvironmentMap
static const Vec3 kFaceFwd[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
static const Vec3 kFaceU[6] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}, {1, 0, 0}, {-1, 0, 0}};
static const Vec3 kFaceV[6] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};

static void setFace(GLuint prog, int face) {
  Vec3 f = kFaceFwd[face], u = kFaceU[face], v = kFaceV[face];
  glUniform3f(glGetUniformLocation(prog, "u_fwd"), f.x, f.y, f.z);
  glUniform3f(glGetUniformLocation(prog, "u_uax"), u.x, u.y, u.z);
  glUniform3f(glGetUniformLocation(prog, "u_vax"), v.x, v.y, v.z);
}

static GLuint makeCube(int size, int levels, bool mipLinear) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_CUBE_MAP, t);
  for (int l = 0; l < levels; ++l) {
    int s = std::max(1, size >> l);
    for (int face = 0; face < 6; ++face)
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, l, GL_RGBA16F, s, s, 0, GL_RGBA, GL_FLOAT, nullptr);
  }
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, mipLinear ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
  return t;
}

bool EnvironmentMap::build(const EnvironmentDesc& desc) {
  destroy();
  std::string envSrc = join(kEnvFS, kCubeFaceGLSL, kEnvFSBody);
  std::string irrSrc = std::string(kIrrFS) + kCubeFaceGLSL + kSamplingGLSL + kIrrBody;
  std::string preSrc = std::string(kPreFS) + kCubeFaceGLSL + kSamplingGLSL + kPreBody;
  std::string brdfSrc = std::string(kBrdfFS) + kSamplingGLSL + kBrdfBody;
  progEnv_ = compileProgram("env", kScreenVS, envSrc.c_str());
  progIrr_ = compileProgram("irradiance", kScreenVS, irrSrc.c_str());
  progPre_ = compileProgram("prefilter", kScreenVS, preSrc.c_str());
  progBrdf_ = compileProgram("brdf", kScreenVS, brdfSrc.c_str());
  if (!progEnv_ || !progIrr_ || !progPre_ || !progBrdf_) return false;

  glGenVertexArrays(1, &vao_);
  GLuint fbo = 0;
  glGenFramebuffers(1, &fbo);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  // 1) analytic studio -> env cube
  const int envSize = 256;
  envCube_ = makeCube(envSize, 1, false);
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
  glUseProgram(progEnv_);
  int count = std::min((int)desc.lights.size(), 16);
  glUniform1i(glGetUniformLocation(progEnv_, "u_count"), count);
  float lc[16 * 3] = {0}, lax[16 * 3] = {0}, lay[16 * 3] = {0}, lcol[16 * 3] = {0}, lsoft[16] = {0};
  for (int i = 0; i < count; ++i) {
    const auto& l = desc.lights[i];
    lc[i * 3] = l.center.x; lc[i * 3 + 1] = l.center.y; lc[i * 3 + 2] = l.center.z;
    lax[i * 3] = l.axisX.x; lax[i * 3 + 1] = l.axisX.y; lax[i * 3 + 2] = l.axisX.z;
    lay[i * 3] = l.axisY.x; lay[i * 3 + 1] = l.axisY.y; lay[i * 3 + 2] = l.axisY.z;
    lcol[i * 3] = l.color.x; lcol[i * 3 + 1] = l.color.y; lcol[i * 3 + 2] = l.color.z;
    lsoft[i] = l.soft;
  }
  glUniform3fv(glGetUniformLocation(progEnv_, "u_lc[0]"), count, lc);
  glUniform3fv(glGetUniformLocation(progEnv_, "u_lax[0]"), count, lax);
  glUniform3fv(glGetUniformLocation(progEnv_, "u_lay[0]"), count, lay);
  glUniform3fv(glGetUniformLocation(progEnv_, "u_lcol[0]"), count, lcol);
  glUniform1fv(glGetUniformLocation(progEnv_, "u_lsoft[0]"), count, lsoft);
  auto u3 = [&](const char* n, Vec3 v) { glUniform3f(glGetUniformLocation(progEnv_, n), v.x, v.y, v.z); };
  u3("u_ceil", desc.ceiling); u3("u_wall", desc.wall); u3("u_floor", desc.floor);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glBindVertexArray(vao_);
  for (int face = 0; face < 6; ++face) {
    setFace(progEnv_, face);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, envCube_, 0);
    glViewport(0, 0, envSize, envSize);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  // 2) irradiance cube
  const int irrSize = 32;
  irradiance = makeCube(irrSize, 1, false);
  glUseProgram(progIrr_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_CUBE_MAP, envCube_);
  glUniform1i(glGetUniformLocation(progIrr_, "u_env"), 0);
  for (int face = 0; face < 6; ++face) {
    setFace(progIrr_, face);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, irradiance, 0);
    glViewport(0, 0, irrSize, irrSize);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  // 3) GGX prefiltered specular cube, one mip per roughness level
  const int preSize = 256, levels = 6;
  prefilter = makeCube(preSize, levels, true);
  glUseProgram(progPre_);
  glBindTexture(GL_TEXTURE_CUBE_MAP, envCube_);
  glUniform1i(glGetUniformLocation(progPre_, "u_env"), 0);
  for (int l = 0; l < levels; ++l) {
    int s = std::max(1, preSize >> l);
    glUniform1f(glGetUniformLocation(progPre_, "u_rough"), (float)l / (float)(levels - 1));
    for (int face = 0; face < 6; ++face) {
      setFace(progPre_, face);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, prefilter, l);
      glViewport(0, 0, s, s);
      glDrawArrays(GL_TRIANGLES, 0, 3);
    }
  }
  maxLod = (float)(levels - 1);

  // 4) BRDF integration LUT
  const int lutSize = 256;
  glGenTextures(1, &brdfLut);
  glBindTexture(GL_TEXTURE_2D, brdfLut);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, lutSize, lutSize, 0, GL_RG, GL_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glUseProgram(progBrdf_);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, brdfLut, 0);
  glViewport(0, 0, lutSize, lutSize);
  glDrawArrays(GL_TRIANGLES, 0, 3);

  glBindVertexArray(0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  return true;
}

void EnvironmentMap::bind(GLuint unitPrefilter, GLuint unitIrradiance, GLuint unitBrdf) const {
  glActiveTexture(GL_TEXTURE0 + unitPrefilter);
  glBindTexture(GL_TEXTURE_CUBE_MAP, prefilter);
  glActiveTexture(GL_TEXTURE0 + unitIrradiance);
  glBindTexture(GL_TEXTURE_CUBE_MAP, irradiance);
  glActiveTexture(GL_TEXTURE0 + unitBrdf);
  glBindTexture(GL_TEXTURE_2D, brdfLut);
  glActiveTexture(GL_TEXTURE0);
}

void EnvironmentMap::destroy() {
  if (envCube_) { glDeleteTextures(1, &envCube_); envCube_ = 0; }
  if (prefilter) { glDeleteTextures(1, &prefilter); prefilter = 0; }
  if (irradiance) { glDeleteTextures(1, &irradiance); irradiance = 0; }
  if (brdfLut) { glDeleteTextures(1, &brdfLut); brdfLut = 0; }
  if (progEnv_) { glDeleteProgram(progEnv_); progEnv_ = 0; }
  if (progIrr_) { glDeleteProgram(progIrr_); progIrr_ = 0; }
  if (progPre_) { glDeleteProgram(progPre_); progPre_ = 0; }
  if (progBrdf_) { glDeleteProgram(progBrdf_); progBrdf_ = 0; }
  if (vao_) { glDeleteVertexArrays(1, &vao_); vao_ = 0; }
}

} // namespace loom::gfx
