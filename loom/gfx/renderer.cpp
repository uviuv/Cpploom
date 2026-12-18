// Loom GFX — PBR renderer.
#include "renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb_image_write.h"

namespace loom::gfx {

// ================================================================ camera
Mat4 Camera::view() const {
  Vec3 f = normalize(target - pos);
  Vec3 upv = up;
  if (std::abs(dot(f, upv)) > 0.999f) upv = Vec3(0, 0, 1);
  Vec3 s = normalize(cross(f, upv));
  Vec3 u = cross(s, f);
  if (std::abs(roll) > 1e-4f) {
    float c = std::cos(deg2rad(roll)), sn = std::sin(deg2rad(roll));
    Vec3 s2 = s * c + u * sn;
    Vec3 u2 = u * c - s * sn;
    s = s2; u = u2;
  }
  Mat4 m;
  m.m[0] = s.x; m.m[4] = s.y; m.m[8] = s.z; m.m[12] = -dot(s, pos);
  m.m[1] = u.x; m.m[5] = u.y; m.m[9] = u.z; m.m[13] = -dot(u, pos);
  m.m[2] = -f.x; m.m[6] = -f.y; m.m[10] = -f.z; m.m[14] = dot(f, pos);
  m.m[3] = m.m[7] = m.m[11] = 0; m.m[15] = 1;
  return m;
}
Mat4 Camera::proj(float aspect) const { return Mat4::perspective(fov, aspect, nearZ, farZ); }

// ================================================================ scene nodes
Node& Node::add(const std::string& n) {
  children.push_back(std::make_unique<Node>());
  children.back()->name = n;
  return *children.back();
}
Node& Node::add(const std::string& n, int m, int material) {
  Node& c = add(n);
  c.mesh = m; c.material = material;
  return c;
}
Node* Node::find(const std::string& n) {
  if (name == n) return this;
  for (auto& c : children)
    if (Node* r = c->find(n)) return r;
  return nullptr;
}

// ================================================================ shaders
static const char* kFullscreenVS = R"(#version 330 core
out vec2 v_uv;
void main(){
  vec2 p[3] = vec2[3](vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0));
  v_uv = p[gl_VertexID]*0.5+0.5;
  gl_Position = vec4(p[gl_VertexID], 0.0, 1.0);
}
)";

static const char* kPbrVS = R"(#version 330 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec4 a_tangent;
layout(location=3) in vec2 a_uv;
layout(location=4) in vec3 a_color;
uniform mat4 u_model, u_viewProj;
uniform mat3 u_normalMat;
out vec3 v_world, v_normal, v_tangent, v_color;
out float v_tangentW;
out vec2 v_uv;
void main(){
  vec4 w = u_model * vec4(a_pos, 1.0);
  v_world = w.xyz;
  v_normal = normalize(u_normalMat * a_normal);
  v_tangent = normalize(mat3(u_model) * a_tangent.xyz);
  v_tangentW = a_tangent.w;
  v_uv = a_uv;
  v_color = a_color;
  gl_Position = u_viewProj * w;
}
)";

static const char* kPbrFS = R"(#version 330 core
precision highp float;
const float PI = 3.14159265359;
in vec3 v_world, v_normal, v_tangent, v_color;
in float v_tangentW;
in vec2 v_uv;
out vec4 outColor;

uniform vec3 u_camPos;
uniform vec3 u_baseColor, u_emissive;
uniform float u_metalness, u_roughness, u_normalScale, u_opacity;
uniform vec2 u_uvScale, u_uvOffset;
uniform int u_hasAlbedo, u_hasNormal, u_lightCount;
uniform sampler2D u_albedoMap, u_normalMap, u_brdfLut;
uniform samplerCube u_prefilter, u_irradiance;
uniform float u_envIntensity, u_envRotation, u_maxLod;
uniform vec3 u_lightDir[8], u_lightColor[8];

float D_GGX(float NoH, float a){
  float a2 = a*a;
  float d = NoH*NoH*(a2-1.0)+1.0;
  return a2/(PI*d*d);
}
float V_SmithGGX(float NoV, float NoL, float a){
  float a2 = a*a;
  float gv = NoL*sqrt(NoV*NoV*(1.0-a2)+a2);
  float gl = NoV*sqrt(NoL*NoL*(1.0-a2)+a2);
  return 0.5/max(gv+gl, 1e-5);
}
vec3 F_Schlick(vec3 f0, float u){ return f0 + (vec3(1.0)-f0)*pow(1.0-u, 5.0); }
vec3 rotY(vec3 v, float a){
  float c = cos(a), s = sin(a);
  return vec3(c*v.x + s*v.z, v.y, -s*v.x + c*v.z);
}
void main(){
  vec2 uv = v_uv * u_uvScale + u_uvOffset;
  vec3 albedo = u_baseColor;
  if (u_hasAlbedo == 1) albedo *= texture(u_albedoMap, uv).rgb;
  albedo *= v_color; // per-vertex colour (white by default)

  vec3 N = normalize(v_normal);
  if (u_hasNormal == 1) {
    vec3 T = normalize(v_tangent - N*dot(N, v_tangent));
    vec3 B = cross(N, T) * v_tangentW;
    vec3 nm = texture(u_normalMap, uv).xyz*2.0-1.0;
    nm.xy *= u_normalScale;
    N = normalize(T*nm.x + B*nm.y + N*nm.z);
  }
  vec3 V = normalize(u_camPos - v_world);
  float rough = clamp(u_roughness, 0.04, 1.0);
  float NoV = max(dot(N, V), 1e-4);
  vec3 f0 = mix(vec3(0.04), albedo, u_metalness);
  vec3 diffuseColor = albedo * (1.0 - u_metalness);

  vec3 Lo = vec3(0.0);
  for (int i = 0; i < 8; ++i) {
    if (i >= u_lightCount) break;
    vec3 L = normalize(u_lightDir[i]);
    vec3 H = normalize(V + L);
    float NoL = max(dot(N, L), 0.0);
    if (NoL <= 0.0) continue;
    float NoH = max(dot(N, H), 0.0);
    float VoH = max(dot(V, H), 0.0);
    float a = rough*rough;
    vec3 F = F_Schlick(f0, VoH);
    vec3 spec = D_GGX(NoH, a) * V_SmithGGX(NoV, NoL, a) * F;
    vec3 diff = diffuseColor / PI;
    Lo += (diff + spec) * u_lightColor[i] * NoL;
  }

  // Image-based lighting: split-sum specular + cosine-convolved irradiance.
  float envRot = u_envRotation;
  vec3 Nl = rotY(N, envRot);
  vec3 R = reflect(-V, N);
  vec3 Rl = rotY(R, envRot);
  vec3 Fibl = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(1.0 - NoV, 5.0);
  float specOcc = 1.0; // no occlusion pass: full IBL
  vec3 irradiance = texture(u_irradiance, Nl).rgb;
  vec2 dfg = texture(u_brdfLut, vec2(NoV, rough)).rg;
  vec3 pre = textureLod(u_prefilter, Rl, rough * u_maxLod).rgb;
  vec3 iblDiffuse = irradiance * diffuseColor * specOcc;
  vec3 iblSpec = pre * (Fibl * dfg.x + dfg.y) * specOcc;
  vec3 ambient = (iblDiffuse + iblSpec) * u_envIntensity;

  vec3 color = Lo + ambient + u_emissive;
  outColor = vec4(max(color, 0.0), u_opacity);
}
)";

static const char* kPostFS = R"(#version 330 core
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_scene;
uniform float u_exposure;
uniform int u_bgMode;
uniform vec3 u_bgTop, u_bgBottom;

const mat3 ACESInputMat = mat3(
  vec3(0.59719, 0.07600, 0.02840),
  vec3(0.35458, 0.90834, 0.13383),
  vec3(0.04823, 0.01566, 0.83777)
);
const mat3 ACESOutputMat = mat3(
  vec3( 1.60475, -0.10208, -0.00327),
  vec3(-0.53108,  1.10813, -0.07276),
  vec3(-0.07367, -0.00605,  1.07602)
);
vec3 RRTAndODTFit(vec3 v){
  vec3 a = v*(v + 0.0245786) - 0.000090537;
  vec3 b = v*(0.983729*v + 0.4329510) + 0.238081;
  return a/b;
}
vec3 ACESFilmic(vec3 color){
  color = ACESInputMat * color;
  color = RRTAndODTFit(color);
  color = ACESOutputMat * color;
  return clamp(color, 0.0, 1.0);
}
vec3 linearToSRGB(vec3 c){
  return mix(1.055*pow(max(c, vec3(0.0)), vec3(1.0/2.4)) - 0.055, 12.92*c, step(c, vec3(0.0031308)));
}
void main(){
  vec4 s = texture(u_scene, v_uv);
  vec3 c = s.rgb;
  float a = clamp(s.a, 0.0, 1.0);
  if (u_bgMode == 1) {
    vec3 bg = mix(u_bgBottom, u_bgTop, v_uv.y);
    c += bg * (1.0 - a);
    a = 1.0;
  }
  c = ACESFilmic(c * (u_exposure / 0.6));
  c = linearToSRGB(c);
  outColor = vec4(c, a);
}
)";

// ================================================================ helpers
static void normalMatrix(const Mat4& m, float out[9]) { // inverse-transpose, column-major
  float a[9];
  for (int c = 0; c < 3; ++c)
    for (int r = 0; r < 3; ++r) a[c * 3 + r] = m.m[c * 4 + r];
  float c00 = a[4] * a[8] - a[5] * a[7], c01 = a[5] * a[6] - a[3] * a[8], c02 = a[3] * a[7] - a[4] * a[6];
  float c10 = a[7] * a[2] - a[8] * a[1], c11 = a[8] * a[0] - a[6] * a[2], c12 = a[6] * a[1] - a[7] * a[0];
  float c20 = a[1] * a[5] - a[2] * a[4], c21 = a[2] * a[3] - a[0] * a[5], c22 = a[0] * a[4] - a[1] * a[3];
  float det = a[0] * c00 + a[1] * c01 + a[2] * c02;
  if (std::abs(det) < 1e-12f) {
    for (int i = 0; i < 9; ++i) out[i] = (i % 4 == 0) ? 1.f : 0.f;
    return;
  }
  float id = 1.f / det;
  // adjugate is computed in cofactor layout; inverse-transpose == cofactor / det.
  float cof[9] = {c00, c10, c20, c01, c11, c21, c02, c12, c22};
  // GLSL expects column-major: out[col*3+row] = (cofactor^T? ) -> transpose of inverse: inv[r][c] = cof[c][r]/det
  for (int c = 0; c < 3; ++c)
    for (int r = 0; r < 3; ++r) out[c * 3 + r] = cof[r * 3 + c] * id;
}

static GLint U(GLuint p, const char* n) { return glGetUniformLocation(p, n); }

// ================================================================ Renderer
bool Renderer::init(int width, int height, int samples) {
  width_ = width; height_ = height;
  glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
  pbrProg_ = compileProgram("pbr", kPbrVS, kPbrFS);
  postProg_ = compileProgram("post", kFullscreenVS, kPostFS);
  if (!pbrProg_ || !postProg_) return false;
  glGenVertexArrays(1, &screenVao_);
  if (!createTargets(samples)) return false;
  pixels_.assign((size_t)width_ * height_ * 4, 0);
  return true;
}

bool Renderer::createTargets(int samples) {
  GLint maxSamples = 1;
  glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
  samples_ = std::max(1, std::min(samples, (int)maxSamples));
  auto makeTex = [&](GpuFbo& f, GLint internal, GLenum fmt, GLenum type) {
    glGenFramebuffers(1, &f.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, f.fbo);
    glGenTextures(1, &f.tex);
    glBindTexture(GL_TEXTURE_2D, f.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, width_, height_, 0, fmt, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f.tex, 0);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return ok;
  };
  bool ok = makeTex(resolve_, GL_RGBA16F, GL_RGBA, GL_FLOAT) && makeTex(final_, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
  // MSAA target: renderbuffers for colour + depth.
  glGenFramebuffers(1, &msaa_.fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, msaa_.fbo);
  glGenRenderbuffers(1, &msaa_.rboColor);
  glBindRenderbuffer(GL_RENDERBUFFER, msaa_.rboColor);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples_, GL_RGBA16F, width_, height_);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaa_.rboColor);
  glGenRenderbuffers(1, &msaa_.rboDepth);
  glBindRenderbuffer(GL_RENDERBUFFER, msaa_.rboDepth);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples_, GL_DEPTH_COMPONENT24, width_, height_);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msaa_.rboDepth);
  ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  if (!ok) std::fprintf(stderr, "[gfx] framebuffer incomplete (%dx%d, %d samples)\n", width_, height_, samples_);
  return ok;
}

void Renderer::shutdown() {
  env_.destroy();
  for (auto& m : meshes_) {
    if (m.vao) glDeleteVertexArrays(1, &m.vao);
    if (m.vbo) glDeleteBuffers(1, &m.vbo);
    if (m.ebo) glDeleteBuffers(1, &m.ebo);
  }
  meshes_.clear();
  if (!textures_.empty()) glDeleteTextures((GLsizei)textures_.size(), textures_.data());
  textures_.clear();
  auto drop = [](GpuFbo& f) {
    if (f.tex) glDeleteTextures(1, &f.tex);
    if (f.fbo) glDeleteFramebuffers(1, &f.fbo);
    if (f.rboColor) glDeleteRenderbuffers(1, &f.rboColor);
    if (f.rboDepth) glDeleteRenderbuffers(1, &f.rboDepth);
    f = GpuFbo{};
  };
  drop(msaa_); drop(resolve_); drop(final_);
  if (pbrProg_) { glDeleteProgram(pbrProg_); pbrProg_ = 0; }
  if (postProg_) { glDeleteProgram(postProg_); postProg_ = 0; }
  if (screenVao_) { glDeleteVertexArrays(1, &screenVao_); screenVao_ = 0; }
}

bool Renderer::setEnvironment(const EnvironmentDesc& desc) { return env_.build(desc); }

int Renderer::addMesh(const Geometry& geo) {
  GpuMesh m;
  std::vector<float> v;
  v.reserve(geo.vertices.size() * 15);
  for (const auto& x : geo.vertices) {
    v.push_back(x.pos.x); v.push_back(x.pos.y); v.push_back(x.pos.z);
    v.push_back(x.normal.x); v.push_back(x.normal.y); v.push_back(x.normal.z);
    v.push_back(x.tangent.x); v.push_back(x.tangent.y); v.push_back(x.tangent.z); v.push_back(x.tangent.w);
    v.push_back(x.uv.x); v.push_back(x.uv.y);
    v.push_back(x.color.x); v.push_back(x.color.y); v.push_back(x.color.z);
  }
  glGenVertexArrays(1, &m.vao);
  glBindVertexArray(m.vao);
  glGenBuffers(1, &m.vbo);
  glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * sizeof(float)), v.data(), GL_STATIC_DRAW);
  glGenBuffers(1, &m.ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(geo.indices.size() * sizeof(uint32_t)), geo.indices.data(), GL_STATIC_DRAW);
  const int stride = 15 * sizeof(float);
  glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
  glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
  glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(10 * sizeof(float)));
  glEnableVertexAttribArray(4); glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, (void*)(12 * sizeof(float)));
  glBindVertexArray(0);
  m.count = (int)geo.indices.size();
  meshes_.push_back(m);
  return (int)meshes_.size() - 1;
}

int Renderer::addTexture(const TextureData& data, const TextureParams& params) {
  GLuint t = 0;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, params.sRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8, data.width, data.height, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, data.pixels.data());
  GLint wrap = params.repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, params.mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
  if (params.mip) glGenerateMipmap(GL_TEXTURE_2D);
  if (params.anisotropy > 1) {
    GLint maxAniso = 1;
    glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, (GLfloat)std::min(params.anisotropy, (int)maxAniso));
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  textures_.push_back(t);
  return (int)textures_.size() - 1;
}

void Renderer::drawNode(const Node& n, const Mat4& parent, const Scene& scene, const Mat4& viewProj) {
  Mat4 world = parent * n.local();
  bool drawable = n.mesh >= 0 && n.mesh < (int)meshes_.size() && n.material >= 0 &&
                  n.material < (int)scene.materials.size();
  if (drawable) {
    const Material& m = scene.materials[n.material];
    const GpuMesh& gm = meshes_[n.mesh];
    glUniformMatrix4fv(U(pbrProg_, "u_model"), 1, GL_FALSE, world.m);
    float nm[9];
    normalMatrix(world, nm);
    glUniformMatrix3fv(U(pbrProg_, "u_normalMat"), 1, GL_FALSE, nm);
    Vec3 em = m.emissive * m.emissiveIntensity;
    glUniform3f(U(pbrProg_, "u_baseColor"), m.baseColor.x, m.baseColor.y, m.baseColor.z);
    glUniform3f(U(pbrProg_, "u_emissive"), em.x, em.y, em.z);
    glUniform1f(U(pbrProg_, "u_metalness"), m.metalness);
    glUniform1f(U(pbrProg_, "u_roughness"), m.roughness);
    glUniform1f(U(pbrProg_, "u_normalScale"), m.normalScale);
    glUniform1f(U(pbrProg_, "u_opacity"), m.opacity);
    glUniform2f(U(pbrProg_, "u_uvScale"), m.uvScale.x, m.uvScale.y);
    glUniform2f(U(pbrProg_, "u_uvOffset"), m.uvOffset.x, m.uvOffset.y);
    int hasA = m.albedoMap >= 0 && m.albedoMap < (int)textures_.size() ? 1 : 0;
    int hasN = m.normalMap >= 0 && m.normalMap < (int)textures_.size() ? 1 : 0;
    glUniform1i(U(pbrProg_, "u_hasAlbedo"), hasA);
    glUniform1i(U(pbrProg_, "u_hasNormal"), hasN);
    if (hasA) {
      glActiveTexture(GL_TEXTURE0 + 3);
      glBindTexture(GL_TEXTURE_2D, textures_[m.albedoMap]);
    }
    if (hasN) {
      glActiveTexture(GL_TEXTURE0 + 4);
      glBindTexture(GL_TEXTURE_2D, textures_[m.normalMap]);
    }
    glBindVertexArray(gm.vao);
    glDrawElements(GL_TRIANGLES, gm.count, GL_UNSIGNED_INT, nullptr);
  }
  for (auto& c : n.children) drawNode(*c, world, scene, viewProj);
}

void Renderer::render(const Scene& scene) {
  const int W = width_, H = height_;
  const float aspect = (float)W / (float)H;
  Mat4 view = scene.camera.view();
  Mat4 viewProj = scene.camera.proj(aspect) * view;

  // ---- geometry pass into the MSAA HDR target
  glBindFramebuffer(GL_FRAMEBUFFER, msaa_.fbo);
  glViewport(0, 0, W, H);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glDepthMask(GL_TRUE);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glEnable(GL_MULTISAMPLE);
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  GLuint P = pbrProg_;
  glUseProgram(P);
  glUniformMatrix4fv(U(P, "u_viewProj"), 1, GL_FALSE, viewProj.m);
  Vec3 cp = scene.camera.pos;
  glUniform3f(U(P, "u_camPos"), cp.x, cp.y, cp.z);
  glUniform1f(U(P, "u_envIntensity"), scene.envIntensity);
  glUniform1f(U(P, "u_envRotation"), deg2rad(scene.envRotation));
  glUniform1f(U(P, "u_maxLod"), env_.maxLod);
  env_.bind(0, 1, 2);
  glUniform1i(U(P, "u_prefilter"), 0);
  glUniform1i(U(P, "u_irradiance"), 1);
  glUniform1i(U(P, "u_brdfLut"), 2);
  glUniform1i(U(P, "u_albedoMap"), 3);
  glUniform1i(U(P, "u_normalMap"), 4);

  int lc = std::min((int)scene.lights.size(), 8);
  glUniform1i(U(P, "u_lightCount"), lc);
  float dirs[8 * 3] = {0}, cols[8 * 3] = {0};
  for (int i = 0; i < lc; ++i) {
    Vec3 d = normalize(scene.lights[i].toLight);
    dirs[i * 3] = d.x; dirs[i * 3 + 1] = d.y; dirs[i * 3 + 2] = d.z;
    Vec3 c = scene.lights[i].color * scene.lights[i].intensity;
    cols[i * 3] = c.x; cols[i * 3 + 1] = c.y; cols[i * 3 + 2] = c.z;
  }
  glUniform3fv(U(P, "u_lightDir[0]"), lc, dirs);
  glUniform3fv(U(P, "u_lightColor[0]"), lc, cols);

  drawNode(scene.root, Mat4(), scene, viewProj);

  // ---- resolve MSAA -> single-sample HDR texture
  glBindFramebuffer(GL_READ_FRAMEBUFFER, msaa_.fbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve_.fbo);
  glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);

  // ---- post: composite background (linear), ACES filmic, sRGB encode
  glDisable(GL_DEPTH_TEST);
  glBindFramebuffer(GL_FRAMEBUFFER, final_.fbo);
  glViewport(0, 0, W, H);
  glUseProgram(postProg_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, resolve_.tex);
  glUniform1i(U(postProg_, "u_scene"), 0);
  glUniform1f(U(postProg_, "u_exposure"), scene.exposure);
  glUniform1i(U(postProg_, "u_bgMode"), scene.gradientBackground ? 1 : 0);
  glUniform3f(U(postProg_, "u_bgTop"), scene.backgroundTop.x, scene.backgroundTop.y, scene.backgroundTop.z);
  glUniform3f(U(postProg_, "u_bgBottom"), scene.backgroundBottom.x, scene.backgroundBottom.y, scene.backgroundBottom.z);
  glBindVertexArray(screenVao_);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glBindVertexArray(0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  readback();
}

void Renderer::readback() {
  std::vector<uint8_t> tmp((size_t)width_ * height_ * 4);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, final_.fbo);
  glReadBuffer(GL_COLOR_ATTACHMENT0);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, tmp.data());
  glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
  const size_t row = (size_t)width_ * 4;
  for (int y = 0; y < height_; ++y)
    std::memcpy(pixels_.data() + (size_t)y * row, tmp.data() + (size_t)(height_ - 1 - y) * row, row);
}

bool Renderer::savePng(const std::string& path) const {
  if (pixels_.empty()) return false;
  return stbi_write_png(path.c_str(), width_, height_, 4, pixels_.data(), width_ * 4) != 0;
}

} // namespace loom::gfx
