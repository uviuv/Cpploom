#include "renderer.h"
#include <algorithm>
#include <cstdio>

namespace loom {

// ============================================================== camera
Mat4 CameraState::view() const {
  Vec3 f = normalize(target - pos);
  Vec3 upv = up;
  if (std::abs(dot(f, upv)) > 0.999f) upv = Vec3(0, 0, 1);
  Vec3 s = normalize(cross(f, upv));
  Vec3 u = cross(s, f);
  if (std::abs(roll) > 0.0001f) {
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
Mat4 CameraState::proj(float asp, float jitterX, float jitterY) const {
  Mat4 m = Mat4::perspective(fov, asp, nearZ, farZ);
  m.m[8] = jitterX;
  m.m[9] = jitterY;
  return m;
}
Vec2 projectPoint(const CameraState& cam, Vec3 world, float aspect, int width, int height) {
  Mat4 vp = cam.proj(aspect) * cam.view();
  Vec4 p = vp * Vec4(world, 1.f);
  if (std::abs(p.w) < 1e-6f) return {-10000, -10000};
  float x = p.x / p.w, y = p.y / p.w;
  return {(x * .5f + .5f) * width, (1.f - (y * .5f + .5f)) * height};
}
static float halton(int index, int base) {
  float f = 1, r = 0;
  int i = index;
  while (i > 0) {
    f /= base;
    r += f * (i % base);
    i /= base;
  }
  return r;
}

// ============================================================== shaders
static const char* kFullscreenVS = R"(#version 300 es
out vec2 v_uv;
void main(){
  vec2 p[3] = vec2[3](vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0));
  v_uv = p[gl_VertexID] * 0.5 + 0.5;
  gl_Position = vec4(p[gl_VertexID], 0.0, 1.0);
}
)";

static const char* kBackgroundFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform vec2 u_res;
uniform float u_time, u_speed, u_warp, u_seed, u_intensity, u_streaks, u_glow;
uniform vec3 u_deep, u_mid, u_accent;

float hash21(vec2 p){
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}
float noise(vec2 p){
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  float a = hash21(i);
  float b = hash21(i + vec2(1.0, 0.0));
  float c = hash21(i + vec2(0.0, 1.0));
  float d = hash21(i + vec2(1.0, 1.0));
  return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fbm(vec2 p){
  float s = 0.0, a = 0.5;
  mat2 rot = mat2(0.8, 0.6, -0.6, 0.8);
  for (int i = 0; i < 5; ++i) {
    s += a * noise(p);
    p = rot * p * 2.03 + vec2(13.7, 7.1);
    a *= 0.5;
  }
  return s;
}
float field(vec2 p){
  float t = u_time * u_speed * 0.045;
  vec2 q = vec2(fbm(p * 0.72 + vec2(t * 0.55, -t * 0.22) + u_seed),
                fbm(p * 0.72 + vec2(6.2, 2.4) - t * 0.31 + u_seed));
  vec2 r = vec2(fbm(p * 1.05 + q * u_warp * 1.25 + vec2(1.7, 9.2) + t * 0.18),
                fbm(p * 1.05 + q * u_warp * 1.25 + vec2(8.3, 2.8) - t * 0.15));
  return fbm(p * 1.28 + r * 1.15 + vec2(t * 0.1, -t * 0.06));
}
void main(){
  vec2 p = (v_uv - 0.5) * vec2(u_res.x / u_res.y, 1.0);
  float f = field(p);
  float e = 0.007;
  float fx = field(p + vec2(e, 0.0));
  float fy = field(p + vec2(0.0, e));
  vec3 n = normalize(vec3((fx - f) / e * 0.42, (fy - f) / e * 0.42, 1.0));
  vec3 L = normalize(vec3(-0.5, 0.65, 0.45));
  float lit = clamp(dot(n, L), 0.0, 1.0);
  float fold = smoothstep(0.40, 0.86, f);
  vec3 col = mix(u_deep, u_mid, smoothstep(0.14, 0.78, f));
  col = mix(col, u_accent, pow(fold, 1.7) * 0.85);
  float sheen = pow(lit, 2.6);
  col *= 0.10 + 1.9 * sheen;
  float rim = pow(clamp(1.0 - n.z, 0.0, 1.0), 2.0);
  col += u_accent * rim * 0.16;
  vec2 gp = vec2(-0.18 + 0.26 * sin(u_time * u_speed * 0.10),
                 0.06 + 0.18 * cos(u_time * u_speed * 0.07));
  float glow = exp(-dot(p - gp, p - gp) * 5.0);
  col += u_accent * glow * u_glow * 0.22;
  float streak = smoothstep(0.7, 0.99, sin((p.x * 2.4 + p.y * 1.6 + f * 6.0) * 3.14159
                                            + u_time * u_speed * 0.28) * 0.5 + 0.5);
  col += u_accent * streak * u_streaks * 0.045;
  float vig = smoothstep(1.05, 0.18, length(p * vec2(0.78, 1.0)));
  col *= mix(0.28, 1.0, vig);
  col *= u_intensity;
  outColor = vec4(max(col, 0.0), 1.0);
}
)";

static const char* kPanelVS = R"(#version 300 es
layout(location=0) in vec2 a_pos;
layout(location=1) in vec2 a_uv;
uniform mat4 u_model, u_viewProj;
out vec2 v_uv;
out vec3 v_world;
out vec3 v_normal;
void main(){
  vec4 world = u_model * vec4(a_pos, 0.0, 1.0);
  v_world = world.xyz;
  v_normal = normalize(mat3(u_model) * vec3(0.0, 0.0, 1.0));
  v_uv = a_uv;
  gl_Position = u_viewProj * world;
}
)";
static const char* kPanelFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
in vec3 v_world;
in vec3 v_normal;
out vec4 outColor;
uniform sampler2D u_tex;
uniform vec4 u_tint;
uniform vec3 u_cam;
uniform float u_opacity;
uniform float u_corner;
void main(){
  vec4 t = texture(u_tex, v_uv);
  float a = t.a * u_opacity;
  if (u_corner > 0.0001) {
    vec2 q = abs(v_uv - 0.5) - (0.5 - u_corner);
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - u_corner;
    float aa = fwidth(d) * 0.8 + 1e-5;
    a *= 1.0 - smoothstep(-aa, aa, d);
  }
  if (a < 0.004) discard;
  vec3 col = pow(t.rgb, vec3(2.2));
  vec3 N = normalize(v_normal);
  vec3 V = normalize(u_cam - v_world);
  float facing = abs(dot(N, V));
  col *= u_tint.rgb;
  col *= mix(0.90, 1.0, facing);
  col += pow(1.0 - facing, 3.0) * 0.035;
  outColor = vec4(col, a);
}
)";

static const char* kShadowFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform vec2 u_panelSize, u_quadSize;
uniform float u_radius, u_blur, u_opacity;
float sdRoundBox(vec2 p, vec2 b, float r){
  vec2 q = abs(p) - b + vec2(r);
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
void main(){
  vec2 p = (v_uv - 0.5) * u_quadSize;
  float d = sdRoundBox(p, u_panelSize * 0.5, u_radius);
  float a = 1.0 - smoothstep(-u_blur, u_blur * 1.2, d);
  outColor = vec4(0.0, 0.0, 0.0, a * u_opacity);
}
)";

static const char* kMeshVS = R"(#version 300 es
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;
layout(location=2) in vec3 a_tangent;
layout(location=3) in vec2 a_uv;
uniform mat4 u_model, u_viewProj;
out vec3 v_world, v_n, v_t;
out vec2 v_uv;
void main(){
  vec4 world = u_model * vec4(a_pos, 1.0);
  v_world = world.xyz;
  v_n = normalize(mat3(u_model) * a_normal);
  v_t = normalize(mat3(u_model) * a_tangent);
  v_uv = a_uv;
  gl_Position = u_viewProj * world;
}
)";
static const char* kMeshFS = R"(#version 300 es
precision highp float;
const float PI = 3.14159265;
in vec3 v_world, v_n, v_t;
in vec2 v_uv;
out vec4 outColor;
uniform vec3 u_cam, u_base, u_accent, u_keyDir, u_fillDir;
uniform float u_metallic, u_rough, u_irid, u_emissive;
vec3 lin(vec3 c){ return pow(max(c, 0.0), vec3(2.2)); }
void main(){
  vec3 N = normalize(v_n);
  vec3 T = normalize(v_t - N * dot(N, v_t));
  vec3 B = cross(N, T);
  float rib = sin(v_uv.x * 1150.0 + v_uv.y * 24.0);
  N = normalize(N + B * rib * 0.03);
  vec3 V = normalize(u_cam - v_world);
  vec3 base = lin(u_base);
  vec3 accent = lin(u_accent);
  vec3 L = normalize(u_keyDir);
  vec3 L2 = normalize(u_fillDir);
  vec3 H = normalize(L + V);
  float NoL = max(dot(N, L), 0.0);
  float NoV = max(dot(N, V), 1e-4);
  float NoH = max(dot(N, H), 0.0);
  float NoL2 = max(dot(N, L2), 0.0);
  float fres = pow(1.0 - NoV, 4.0);
  vec3 col = base * (0.015 + 1.02 * NoL + 0.06 * NoL2);
  // Metallic reflection: a warm studio gradient plus a hot key streak.
  vec3 R = reflect(-V, N);
  float sky = clamp(R.y * 0.5 + 0.5, 0.0, 1.0);
  vec3 refl = mix(accent * 0.03, accent * 0.45, pow(sky, 2.0));
  col += refl * (0.03 + 0.20 * fres);
  float s1 = pow(NoH, mix(64.0, 22.0, u_rough));
  float s2 = pow(NoH, mix(300.0, 120.0, u_rough));
  vec3 hot = mix(accent, vec3(1.0, 0.95, 0.88), 0.8);
  col += accent * s1 * 0.28;
  col += hot * s2 * 1.3;
  col += accent * fres * 0.12;
  float rimW = pow(1.0 - NoV, 6.0) * (1.0 - NoL * 0.6);
  col += mix(accent, vec3(0.45, 0.62, 1.0), 0.22) * rimW * 0.07;
  // Fine iridescent sheen following the ribs.
  float sheen = pow(NoH, 52.0) * (0.5 + 0.5 * sin(v_uv.x * 210.0 + u_irid * 4.0));
  col += accent * sheen * 0.18;
  col += base * u_emissive;
  outColor = vec4(max(col, 0.0), 1.0);
}
)";

static const char* kRectFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform vec2 u_size;
uniform float u_radius;
uniform vec4 u_color;
float sdRoundBox(vec2 p, vec2 b, float r){
  vec2 q = abs(p) - b + vec2(r);
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
void main(){
  vec2 p = (v_uv - 0.5) * u_size;
  float d = sdRoundBox(p, u_size * 0.5, u_radius);
  float aa = fwidth(d) * 0.8 + 1e-5;
  float a = 1.0 - smoothstep(-aa, aa, d);
  outColor = vec4(u_color.rgb, u_color.a * a);
}
)";

static const char* kGlowFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform vec4 u_color;
uniform float u_falloff;
void main(){
  float r = length(v_uv - 0.5) * 2.0;
  float a = exp(-r * r * u_falloff) * (1.0 - smoothstep(0.8, 1.0, r));
  outColor = vec4(u_color.rgb, u_color.a * a);
}
)";

static const char* kDustVS = R"(#version 300 es
layout(location=0) in vec3 a_pos;
layout(location=1) in float a_size;
layout(location=2) in vec4 a_color;
uniform mat4 u_view, u_viewProj;
uniform float u_pxScale;
out vec4 v_color;
void main(){
  vec4 viewPos = u_view * vec4(a_pos, 1.0);
  gl_Position = u_viewProj * vec4(a_pos, 1.0);
  float dist = max(0.2, -viewPos.z);
  gl_PointSize = clamp(a_size * u_pxScale / dist, 1.0, 64.0);
  v_color = a_color;
}
)";
static const char* kDustFS = R"(#version 300 es
precision highp float;
in vec4 v_color;
out vec4 outColor;
void main(){
  vec2 p = gl_PointCoord * 2.0 - 1.0;
  float r = dot(p, p);
  float a = exp(-r * 4.0) * (1.0 - smoothstep(0.7, 1.0, r));
  outColor = vec4(v_color.rgb, v_color.a * a);
}
)";

static const char* kBlitFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_tex;
uniform float u_scale;
void main(){ outColor = texture(u_tex, v_uv) * u_scale; }
)";

static const char* kBrightFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_tex;
uniform float u_threshold;
void main(){
  vec3 c = texture(u_tex, v_uv).rgb;
  float l = max(max(c.r, c.g), c.b);
  float k = smoothstep(u_threshold, u_threshold + 0.6, l);
  outColor = vec4(c * k, 1.0);
}
)";
static const char* kDownFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_tex;
uniform vec2 u_texel;
void main(){
  vec3 c = texture(u_tex, v_uv + u_texel * vec2(-1.0, -1.0)).rgb;
  c += texture(u_tex, v_uv + u_texel * vec2( 1.0, -1.0)).rgb;
  c += texture(u_tex, v_uv + u_texel * vec2(-1.0,  1.0)).rgb;
  c += texture(u_tex, v_uv + u_texel * vec2( 1.0,  1.0)).rgb;
  outColor = vec4(c * 0.25, 1.0);
}
)";
static const char* kBlurFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_tex;
uniform vec2 u_dir;
void main(){
  vec3 c = texture(u_tex, v_uv).rgb * 0.227027;
  c += texture(u_tex, v_uv + u_dir * 1.384615).rgb * 0.316216;
  c += texture(u_tex, v_uv - u_dir * 1.384615).rgb * 0.316216;
  c += texture(u_tex, v_uv + u_dir * 3.230769).rgb * 0.070270;
  c += texture(u_tex, v_uv - u_dir * 3.230769).rgb * 0.070270;
  outColor = vec4(c, 1.0);
}
)";

static const char* kDofFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_color, u_depth;
uniform vec2 u_texel;
uniform float u_focus, u_strength, u_maxCoC, u_near, u_far;
float linearDepth(vec2 uv){
  float d = texture(u_depth, uv).r;
  float z = d * 2.0 - 1.0;
  return (2.0 * u_near * u_far) / (u_far + u_near - z * (u_far - u_near));
}
void main(){
  vec3 col = texture(u_color, v_uv).rgb;
  float z = linearDepth(v_uv);
  float coc = clamp(abs(z - u_focus) / max(u_focus, 0.05) * u_strength * u_maxCoC, 0.0, u_maxCoC);
  if (coc < 0.35) { outColor = vec4(col, 1.0); return; }
  vec3 sum = col;
  float wsum = 1.0;
  const vec2 taps[12] = vec2[12](
    vec2(0.0, 1.0), vec2(0.866, 0.5), vec2(0.866, -0.5), vec2(0.0, -1.0),
    vec2(-0.866, -0.5), vec2(-0.866, 0.5), vec2(0.5, 0.866), vec2(-0.5, 0.866),
    vec2(0.5, -0.866), vec2(-0.5, -0.866), vec2(1.0, 0.0), vec2(-1.0, 0.0)
  );
  for (int i = 0; i < 12; ++i) {
    vec2 uv = v_uv + taps[i] * coc * u_texel;
    float zs = linearDepth(uv);
    float w = 1.0 / (1.0 + abs(zs - z) * 3.0);
    sum += texture(u_color, uv).rgb * w;
    wsum += w;
  }
  outColor = vec4(sum / wsum, 1.0);
}
)";

static const char* kCompositeFS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D u_scene, u_b0, u_b1, u_b2, u_overlay;
uniform vec2 u_res;
uniform float u_exposure, u_bloom, u_vignette, u_grain, u_chroma, u_time, u_overlayOpacity;
vec3 aces(vec3 x){ return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }
vec3 toSrgb(vec3 c){
  c = clamp(c, 0.0, 1.0);
  return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c));
}
void main(){
  vec2 uv = v_uv;
  vec2 cc = uv - 0.5;
  vec2 ca = cc * u_chroma;
  vec3 col;
  col.r = texture(u_scene, uv + ca).r;
  col.g = texture(u_scene, uv).g;
  col.b = texture(u_scene, uv - ca).b;
  vec3 bloom = texture(u_b0, uv).rgb * 0.50
             + texture(u_b1, uv).rgb * 0.32
             + texture(u_b2, uv).rgb * 0.22;
  col += bloom * u_bloom;
  col *= u_exposure;
  col = aces(col);
  col = toSrgb(col);
  float vig = 1.0 - smoothstep(0.32, 0.92, length(cc * vec2(1.15, 1.0))) * u_vignette;
  col *= vig;
  vec2 gp = uv * u_res + u_time * vec2(31.7, 17.3);
  float n = fract(sin(dot(gp, vec2(12.9898, 78.233))) * 43758.5453);
  col += (n - 0.5) * u_grain;
  vec4 ov = texture(u_overlay, uv);
  col = mix(col, ov.rgb, clamp(ov.a * u_overlayOpacity, 0.0, 1.0));
  outColor = vec4(max(col, 0.0), 1.0);
}
)";

// ============================================================== init
bool Renderer::init(int width, int height) {
  width_ = width; height_ = height;
  aspect_ = (float)width / (float)height;
  auto P = [&](const char* vs, const char* fs, const char* name) {
    const char* v = vs ? vs : kFullscreenVS;
    return makeProgram(v, fs, name);
  };
  bgProg_ = P(nullptr, kBackgroundFS, "background");
  panelProg_ = P(kPanelVS, kPanelFS, "panel");
  shadowProg_ = P(kPanelVS, kShadowFS, "panel-shadow");
  meshProg_ = P(kMeshVS, kMeshFS, "mesh");
  rectProg_ = P(kPanelVS, kRectFS, "rect");
  glowProg_ = P(kPanelVS, kGlowFS, "glow");
  dustProg_ = P(kDustVS, kDustFS, "dust");
  accumProg_ = P(nullptr, kBlitFS, "accum");
  resolveProg_ = P(nullptr, kBlitFS, "resolve");
  brightProg_ = P(nullptr, kBrightFS, "bright");
  downProg_ = P(nullptr, kDownFS, "down");
  blurProg_ = P(nullptr, kBlurFS, "blur");
  dofProg_ = P(nullptr, kDofFS, "dof");
  compositeProg_ = P(nullptr, kCompositeFS, "composite");
  if (!bgProg_ || !panelProg_ || !shadowProg_ || !meshProg_ || !rectProg_ || !glowProg_ ||
      !dustProg_ || !accumProg_ || !resolveProg_ || !brightProg_ || !downProg_ || !blurProg_ ||
      !dofProg_ || !compositeProg_) {
    std::fprintf(stderr, "[renderer] shader compilation failed\n");
    return false;
  }
  screen_.init();
  quad_.init();
  glGenVertexArrays(1, &dustVao_);
  glGenBuffers(1, &dustVbo_);
  glBindVertexArray(dustVao_);
  glBindBuffer(GL_ARRAY_BUFFER, dustVbo_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(4 * sizeof(float)));
  glBindVertexArray(0);

  if (!scene_.create(width_, height_, true, true)) return false;
  if (!accum_.create(width_, height_, true, false)) return false;
  if (!dof_.create(width_, height_, true, false)) return false;
  if (!final_.create(width_, height_, false, false)) return false;
  int w = width_, h = height_;
  for (int l = 0; l < 3; ++l) {
    int ww = std::max(1, w / 2), hh = std::max(1, h / 2);
    if (!bloom_[l][0].create(ww, hh, true, false)) return false;
    if (!bloom_[l][1].create(ww, hh, true, false)) return false;
    w = ww; h = hh;
  }
  glDisable(GL_DITHER);
  return true;
}

void Renderer::shutdown() {
  scene_.destroy(); accum_.destroy(); dof_.destroy(); final_.destroy();
  for (auto& l : bloom_) { l[0].destroy(); l[1].destroy(); }
  if (dustVbo_) glDeleteBuffers(1, &dustVbo_);
  if (dustVao_) glDeleteVertexArrays(1, &dustVao_);
}

int Renderer::addMesh(MeshData&& mesh) {
  mesh.upload();
  meshes_.push_back(std::move(mesh));
  return (int)meshes_.size() - 1;
}

void Renderer::beginFrame() {
  samples_ = 0;
  accum_.bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
}

// ============================================================== draw
void Renderer::drawBackground(const SceneFrame& s) {
  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glDisable(GL_BLEND);
  glUseProgram(bgProg_);
  Color deep = srgbToLinear(s.bg.deep), mid = srgbToLinear(s.bg.mid), ac = srgbToLinear(s.bg.accent);
  u2f(bgProg_, "u_res", (float)width_, (float)height_);
  u1f(bgProg_, "u_time", (float)frameTime_);
  u1f(bgProg_, "u_speed", s.bg.speed);
  u1f(bgProg_, "u_warp", s.bg.warp);
  u1f(bgProg_, "u_seed", s.bg.seed);
  u1f(bgProg_, "u_intensity", s.bg.intensity);
  u1f(bgProg_, "u_streaks", s.bg.streaks);
  u1f(bgProg_, "u_glow", s.bg.glow);
  u3f(bgProg_, "u_deep", deep);
  u3f(bgProg_, "u_mid", mid);
  u3f(bgProg_, "u_accent", ac);
  screen_.draw();
}

void Renderer::drawMeshes(const SceneFrame& s, const Mat4& viewProj) {
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glUseProgram(meshProg_);
  Vec3 key = normalize(Vec3(-0.75f, 0.85f, 0.40f));
  Vec3 fill = normalize(Vec3(0.8f, 0.10f, 0.55f));
  for (auto& m : s.meshes) {
    if (m.mesh < 0 || m.mesh >= (int)meshes_.size()) continue;
    uMat4(meshProg_, "u_model", m.model);
    uMat4(meshProg_, "u_viewProj", viewProj);
    u3f(meshProg_, "u_cam", s.camera.pos);
    u3f(meshProg_, "u_base", m.base);
    u3f(meshProg_, "u_accent", m.accent);
    u3f(meshProg_, "u_keyDir", key);
    u3f(meshProg_, "u_fillDir", fill);
    u1f(meshProg_, "u_metallic", m.metallic);
    u1f(meshProg_, "u_rough", m.roughness);
    u1f(meshProg_, "u_irid", m.iridescence);
    u1f(meshProg_, "u_emissive", m.emissive);
    meshes_[m.mesh].draw();
  }
  glDepthMask(GL_FALSE);
}

void Renderer::drawDust(const SceneFrame& s, const Mat4& view, const Mat4& viewProj) {
  if (s.dust.empty()) return;
  std::vector<float> data;
  data.reserve(s.dust.size() * 8);
  for (auto& d : s.dust) {
    data.push_back(d.pos.x); data.push_back(d.pos.y); data.push_back(d.pos.z);
    data.push_back(d.size);
    data.push_back(d.color.r); data.push_back(d.color.g); data.push_back(d.color.b);
    data.push_back(d.color.a);
  }
  glBindBuffer(GL_ARRAY_BUFFER, dustVbo_);
  glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STREAM_DRAW);
  glUseProgram(dustProg_);
  uMat4(dustProg_, "u_view", view);
  uMat4(dustProg_, "u_viewProj", viewProj);
  u1f(dustProg_, "u_pxScale", (float)height_ * 0.5f);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE);
  glDisable(GL_DEPTH_TEST);
  glBindVertexArray(dustVao_);
  glDrawArrays(GL_POINTS, 0, (GLsizei)s.dust.size());
  glBindVertexArray(0);
  glDisable(GL_BLEND);
}

void Renderer::drawPanelShadow(const PanelDraw& p, const Mat4& viewProj) {
  Mat4 model = Mat4::trs(p.pos, p.rot, Vec3(p.size.x, p.size.y, 1));
  Mat4 off = Mat4::translate({0, -0.045f, -0.02f}) * Mat4::scale({1.55f, 1.55f, 1.f});
  model = model * off;
  glUseProgram(shadowProg_);
  uMat4(shadowProg_, "u_model", model);
  uMat4(shadowProg_, "u_viewProj", viewProj);
  u2f(shadowProg_, "u_panelSize", p.size.x, p.size.y);
  u2f(shadowProg_, "u_quadSize", p.size.x * 1.55f, p.size.y * 1.55f);
  u1f(shadowProg_, "u_radius", p.radius);
  u1f(shadowProg_, "u_blur", 0.035f + p.size.x * 0.02f);
  u1f(shadowProg_, "u_opacity", p.shadow);
  quad_.draw();
}

void Renderer::drawPanel(const PanelDraw& p, const Mat4& viewProj) {
  Mat4 model = Mat4::trs(p.pos, p.rot, Vec3(p.size.x, p.size.y, 1));
  glUseProgram(panelProg_);
  uMat4(panelProg_, "u_model", model);
  uMat4(panelProg_, "u_viewProj", viewProj);
  u3f(panelProg_, "u_cam", last_.camera.pos);
  u4f(panelProg_, "u_tint", srgbToLinear(p.tint));
  u1f(panelProg_, "u_opacity", p.opacity);
  u1f(panelProg_, "u_corner", p.corner);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, p.texture);
  u1i(panelProg_, "u_tex", 0);
  quad_.draw();
}

void Renderer::drawRect(const RectDraw& r, const Mat4& viewProj, const Mat4& view) {
  Mat4 model;
  if (r.billboard) {
    Vec3 right(view.m[0], view.m[4], view.m[8]);
    Vec3 up(view.m[1], view.m[5], view.m[9]);
    Vec3 back(view.m[2], view.m[6], view.m[10]);
    model.m[0] = right.x; model.m[1] = right.y; model.m[2] = right.z;
    model.m[4] = up.x; model.m[5] = up.y; model.m[6] = up.z;
    model.m[8] = back.x; model.m[9] = back.y; model.m[10] = back.z;
    model.m[12] = r.pos.x; model.m[13] = r.pos.y; model.m[14] = r.pos.z;
    model = model * Mat4::scale(Vec3(r.size.x, r.size.y, 1));
  } else {
    model = Mat4::trs(r.pos, r.rot, Vec3(r.size.x, r.size.y, 1));
  }
  glUseProgram(rectProg_);
  uMat4(rectProg_, "u_model", model);
  uMat4(rectProg_, "u_viewProj", viewProj);
  u2f(rectProg_, "u_size", r.size.x, r.size.y);
  u1f(rectProg_, "u_radius", r.radius);
  u4f(rectProg_, "u_color", srgbToLinear(r.color));
  if (r.additive) glBlendFunc(GL_SRC_ALPHA, GL_ONE);
  else glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  quad_.draw();
}

void Renderer::drawGlow(const GlowDraw& g, const Mat4& viewProj, const Mat4& view) {
  Vec3 right(view.m[0], view.m[4], view.m[8]);
  Vec3 up(view.m[1], view.m[5], view.m[9]);
  Vec3 back(view.m[2], view.m[6], view.m[10]);
  Mat4 model;
  model.m[0] = right.x; model.m[1] = right.y; model.m[2] = right.z;
  model.m[4] = up.x; model.m[5] = up.y; model.m[6] = up.z;
  model.m[8] = back.x; model.m[9] = back.y; model.m[10] = back.z;
  model.m[12] = g.pos.x; model.m[13] = g.pos.y; model.m[14] = g.pos.z;
  model = model * Mat4::scale(Vec3(g.size.x, g.size.y, 1));
  glUseProgram(glowProg_);
  uMat4(glowProg_, "u_model", model);
  uMat4(glowProg_, "u_viewProj", viewProj);
  u4f(glowProg_, "u_color", srgbToLinear(g.color));
  u1f(glowProg_, "u_falloff", g.falloff);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE);
  quad_.draw();
}

void Renderer::drawTransparent(const SceneFrame& s, const Mat4& view, const Mat4& viewProj) {
  std::vector<TransparentItem> items;
  auto dist = [&](Vec3 p) { return length(p - s.camera.pos); };
  for (int i = 0; i < (int)s.panels.size(); ++i) items.push_back({dist(s.panels[i].pos), 0, i});
  for (int i = 0; i < (int)s.rects.size(); ++i) items.push_back({dist(s.rects[i].pos), 1, i});
  for (int i = 0; i < (int)s.glows.size(); ++i) items.push_back({dist(s.glows[i].pos), 2, i});
  std::sort(items.begin(), items.end(),
            [](const TransparentItem& a, const TransparentItem& b) { return a.distance > b.distance; });
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  for (auto& it : items) {
    if (it.kind == 0) {
      const auto& p = s.panels[it.index];
      if (p.shadow > 0.001f) drawPanelShadow(p, viewProj);
      // Opaque-ish UI panels write depth so depth of field can focus on them.
      // Glassy panels (low opacity) stay depth-transparent.
      glDepthMask(p.opacity > 0.55f ? GL_TRUE : GL_FALSE);
      drawPanel(p, viewProj);
      glDepthMask(GL_FALSE);
    } else if (it.kind == 1) {
      drawRect(s.rects[it.index], viewProj, view);
    } else {
      drawGlow(s.glows[it.index], viewProj, view);
    }
  }
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_BLEND);
}

void Renderer::subframe(const SceneFrame& s, double time) {
  last_ = s;
  lastCamera_ = s.camera;
  frameTime_ = time;
  scene_.bind();
  glDisable(GL_SCISSOR_TEST);
  glDepthMask(GL_TRUE);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  int si = samples_ + 1;
  float jx = (halton(si, 2) - 0.5f) * 2.0f / (float)width_;
  float jy = (halton(si, 3) - 0.5f) * 2.0f / (float)height_;
  Mat4 view = s.camera.view();
  Mat4 proj = s.camera.proj(aspect_, jx, jy);
  Mat4 viewProj = proj * view;

  drawBackground(s);
  drawDust(s, view, viewProj);
  drawMeshes(s, viewProj);
  drawTransparent(s, view, viewProj);

  // Accumulate.
  accum_.bind();
  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glDisable(GL_BLEND);
  glEnable(GL_BLEND);
  glBlendFunc(GL_ONE, GL_ONE);
  glUseProgram(accumProg_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, scene_.color);
  u1i(accumProg_, "u_tex", 0);
  u1f(accumProg_, "u_scale", 1.f);
  screen_.draw();
  glDisable(GL_BLEND);
  samples_++;
}

void Renderer::blitTexture(GLuint tex, const Framebuffer& target, GLuint prog, float scale) {
  target.bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glUseProgram(prog);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, tex);
  u1i(prog, "u_tex", 0);
  u1f(prog, "u_scale", scale);
  screen_.draw();
}

void Renderer::runBloom(GLuint sourceTex) {
  // level 0 bright pass
  bloom_[0][0].bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glUseProgram(brightProg_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, sourceTex);
  u1i(brightProg_, "u_tex", 0);
  u1f(brightProg_, "u_threshold", last_.bloomThreshold);
  screen_.draw();
  GLuint src = bloom_[0][0].color;
  for (int l = 0; l < 3; ++l) {
    if (l > 0) {
      // downsample previous blurred level
      bloom_[l][0].bind();
      glUseProgram(downProg_);
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, bloom_[l - 1][0].color);
      u1i(downProg_, "u_tex", 0);
      u2f(downProg_, "u_texel", 1.f / (float)bloom_[l - 1][0].w, 1.f / (float)bloom_[l - 1][0].h);
      screen_.draw();
      src = bloom_[l][0].color;
    }
    // horizontal
    bloom_[l][1].bind();
    glUseProgram(blurProg_);
    glBindTexture(GL_TEXTURE_2D, src);
    u1i(blurProg_, "u_tex", 0);
    u2f(blurProg_, "u_dir", 1.f / (float)bloom_[l][1].w, 0);
    screen_.draw();
    // vertical back to A
    bloom_[l][0].bind();
    glBindTexture(GL_TEXTURE_2D, bloom_[l][1].color);
    u2f(blurProg_, "u_dir", 0, 1.f / (float)bloom_[l][0].h);
    screen_.draw();
  }
}

void Renderer::composite(GLuint sceneTex, GLuint overlayTex, float overlayOpacity, float time) {
  final_.bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glUseProgram(compositeProg_);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, sceneTex); u1i(compositeProg_, "u_scene", 0);
  glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bloom_[0][0].color); u1i(compositeProg_, "u_b0", 1);
  glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, bloom_[1][0].color); u1i(compositeProg_, "u_b1", 2);
  glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, bloom_[2][0].color); u1i(compositeProg_, "u_b2", 3);
  glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, overlayTex); u1i(compositeProg_, "u_overlay", 4);
  glActiveTexture(GL_TEXTURE0);
  u2f(compositeProg_, "u_res", (float)width_, (float)height_);
  u1f(compositeProg_, "u_exposure", last_.exposure);
  u1f(compositeProg_, "u_bloom", last_.bloom);
  u1f(compositeProg_, "u_vignette", last_.vignette);
  u1f(compositeProg_, "u_grain", last_.grain);
  u1f(compositeProg_, "u_chroma", last_.chroma);
  u1f(compositeProg_, "u_time", time);
  u1f(compositeProg_, "u_overlayOpacity", overlayOpacity);
  screen_.draw();
}

void Renderer::finishFrame(GLuint overlayTex, float overlayOpacity, std::vector<uint8_t>& outRGBA) {
  // Resolve accumulation into scene colour, keep last depth.
  scene_.bind();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glClearColor(0, 0, 0, 0);
  glClear(GL_COLOR_BUFFER_BIT);
  glUseProgram(resolveProg_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, accum_.color);
  u1i(resolveProg_, "u_tex", 0);
  u1f(resolveProg_, "u_scale", samples_ > 0 ? 1.f / (float)samples_ : 1.f);
  screen_.draw();

  GLuint colorForBloom = scene_.color;
  if (last_.dof) {
    dof_.bind();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(dofProg_);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, scene_.color); u1i(dofProg_, "u_color", 0);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, scene_.depth); u1i(dofProg_, "u_depth", 1);
    glActiveTexture(GL_TEXTURE0);
    u2f(dofProg_, "u_texel", 1.f / (float)width_, 1.f / (float)height_);
    u1f(dofProg_, "u_focus", last_.focus);
    u1f(dofProg_, "u_strength", last_.dofStrength);
    u1f(dofProg_, "u_maxCoC", last_.maxCoC);
    u1f(dofProg_, "u_near", last_.camera.nearZ);
    u1f(dofProg_, "u_far", last_.camera.farZ);
    screen_.draw();
    colorForBloom = dof_.color;
  }
  runBloom(colorForBloom);
  composite(colorForBloom, overlayTex, overlayOpacity, (float)frameTime_);

  final_.bind();
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  outRGBA.resize((size_t)width_ * height_ * 4);
  glReadPixels(0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, outRGBA.data());
  // Flip to top-down for video encoding.
  size_t row = (size_t)width_ * 4;
  std::vector<uint8_t> tmp(row);
  for (int y = 0; y < height_ / 2; ++y) {
    std::memcpy(tmp.data(), outRGBA.data() + (size_t)y * row, row);
    std::memcpy(outRGBA.data() + (size_t)y * row, outRGBA.data() + (size_t)(height_ - 1 - y) * row, row);
    std::memcpy(outRGBA.data() + (size_t)(height_ - 1 - y) * row, tmp.data(), row);
  }
}

} // namespace loom
