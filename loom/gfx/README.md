<div align="center">

# Loom GFX

**通用 PBR 3D 渲染引擎** · *Cook–Torrance GGX · Procedural IBL · ACES Filmic*

<img src="https://img.shields.io/badge/C%2B%2B-17-00599c?style=flat-square&labelColor=3f3f46&logo=cplusplus&logoColor=white" alt="C++17">
<img src="https://img.shields.io/badge/OpenGL-3.3%20Core-5586a4?style=flat-square&labelColor=3f3f46" alt="OpenGL 3.3 Core">
<img src="https://img.shields.io/badge/Dependencies-Zero-16a34a?style=flat-square&labelColor=3f3f46" alt="Zero dependencies">
<img src="https://img.shields.io/badge/License-CppLoom%20License-f59e0b?style=flat-square&labelColor=3f3f46" alt="License">

</div>

---

`loom/gfx/` 是 Loom 体系里的通用 3D 渲染引擎：**Cook-Torrance GGX 直接光 + 程序化摄影棚 IBL
（辐照度 / GGX 预滤波 / BRDF LUT）+ 法线贴图 + ACES Filmic + MSAA**。
零第三方依赖（无 GLM / GLAD / CMake / 模型文件），几何、纹理、环境全部由代码生成，只输出 RGBA 帧。

## 构建与运行

```bash
cd loom/gfx
./build.sh                                   # Git Bash / MSYS2 / Linux；或 PowerShell 下 ./build.ps1
# 产物（都在 gfx/build/，已 gitignore）：
#   gfx/build/libgfx.a        引擎静态库
#   gfx/build/gfx_example     链接该库的示例

./build/gfx_example                          # → gfx/build/example.png (1920x1080)
./build/gfx_example --width 960 --height 540 --out build/small.png
```

引擎只以静态库 `loom/gfx/build/libgfx.a` + 公共头（`context.h` `color.h` `geometry.h` `texture.h`
`environment.h` `scene.h` `renderer.h`）对外。**每支视频在 `loom/films/<片名>/` 独立目录里自包含
（源码、脚本、`out/` 导出物都在自己目录），只链接引擎库、不改引擎；`loom/films/` 与 `gfx/build/`
均被 `.gitignore` 排除，git 仓库只跟踪引擎。** `example.cpp` 是引擎自检示例，不参与片子。

平台：**Windows 是主路径，已实测**（MinGW g++ + `-lopengl32 -lgdi32 -luser32`，用隐藏 Win32 窗口
创建 OpenGL 3.3 Core 上下文，离屏渲染后 `glReadPixels` 回读，不需要可见窗口）。`context.cpp` 里的
Linux surfaceless EGL 分支用 `#ifndef _WIN32` 隔离，不参与 Windows 编译；本机没有 Linux 构建环境，
该分支未实测。

## 文件

| 文件 | 职责 |
| --- | --- |
| `gl33.h` | 手写 OpenGL 3.3 Core 函数加载器（宏生成函数表，Win32 `wglGetProcAddress` / Linux `glXGetProcAddress`） |
| `context.h/.cpp` | 无头上下文（Win32 隐藏窗口 WGL；Linux surfaceless EGL） |
| `color.h` | 颜色系统：hex / 0-255 / sRGB / HSV / HSL / 色温(Kelvin) → 线性 RGB；`mixColor` / `ramp` / `makePalette` / `spectrumRamp`；sRGB 编码 |
| `geometry.h/.cpp` | 程序化几何：`roundedBox` / `torus` / `cylinder` / `sphere` / `parametric` 曲面 / `lathe`；切线计算、翻转、合并、逐顶点着色 `paint`/`tint` |
| `texture.h/.cpp` | CPU 程序化纹理：`weaveTexture`、`etchedRings`、`normalFromHeight`、`paintTexture` / `gradientTexture` / `hueSpectrumTexture` |
| `environment.h/.cpp` | 摄影棚环境：解析式柔光箱 → 立方体贴图 → 辐照度 / GGX 预滤波 mip 链 / BRDF LUT；默认 `studioEnvironment()` 为中性白，彩色灯用 `rectLight()` 自加 |
| `scene.h` | `Material` / `pbr()` / `pbrHsv()` / `pbrColor()`、`Camera`、`DirectionalLight`、`Node` 层级、`Scene` |
| `renderer.h/.cpp` | PBR 着色器（GGX + Smith + Schlick + split-sum IBL + 顶点色 + 法线贴图）、MSAA HDR 目标、ACES 后处理、PNG 输出 |
| `example.cpp` | 引擎自检示例（链接 libgfx.a）：四种基础几何 + 三种上色方式（HSV 材质 / 渐变贴图 / 顶点色） |
| `build.sh` / `build.ps1` | 构建脚本：编译引擎源文件 → `gfx/build/libgfx.a`，再链接 `example.cpp` → `gfx/build/gfx_example` |

## 最小用法

```cpp
#include "context.h"
#include "renderer.h"
#include "scene.h"
using namespace loom; using namespace loom::gfx;

Context ctx;  ctx.init();
Renderer r;   r.init(1920, 1080, 4);              // 宽、高、MSAA 采样数
r.setEnvironment(studioEnvironment());             // 中性白摄影棚 IBL

Scene sc;
sc.camera.pos = {0, 0, 8}; sc.camera.fov = 30.f;
sc.exposure = 1.05f; sc.envIntensity = .85f;
sc.lights.push_back({{-4, 5, 3}, kelvin(5500), 2.2f});    // 任意彩色方向光（最多 8 盏）

Material m = pbrHsv(205.f, .80f, .95f, 1.0f, 0.20f);      // HSV；也可 pbr(hex,…) / pbrColor(线性色,…)
int mat  = (sc.materials.push_back(m), (int)sc.materials.size() - 1);
int mesh = r.addMesh(sphere(1.f, 64, 48));                // 程序化几何
sc.root.add("ball", mesh, mat);

r.render(sc);
r.savePng("out/ball.png");
```

`Node` 支持嵌套与逐帧改 `position` / `rotation`（度）/ `scale`，循环 `r.render(sc)` 即可做动画；
`r.pixels()` 返回 RGBA8 帧（顶行优先），可直接管道给 ffmpeg 编码。

## 颜色：无限组合

最终反照率 = `baseColor × albedoMap × vertexColor`，三者都接受任意颜色：

| 入口 | 用法 |
| --- | --- |
| `pbr(0xRRGGBB, metalness, roughness)` | 任意 sRGB hex |
| `pbrHsv(h, s, v, metalness, roughness)` / `pbrColor(linear, …)` | 任意 HSV / 线性 RGB |
| `hexColor` / `rgb255` / `srgb01ToLinear` / `hsv` / `hsl` / `kelvin` | 任意输入 → 线性色，可用于材质、自发光、灯光、环境灯 |
| `paintTexture(w, h, [](u,v){ return 线性色; })` | 每像素任意色贴图 |
| `gradientTexture(w, h, stops, 水平/垂直, wrap)` | 任意多段渐变（`ramp` / `makePalette` / `spectrumRamp`） |
| `hueSpectrumTexture(...)` | 一整圈色相贴图 |
| `Geometry::paint([](pos, normal, uv){ return 线性色; })` | 单 mesh 逐顶点任意上色（`tint` 做乘法） |
| `DirectionalLight{toLight, 颜色, 强度}` / `rectLight(center, ax, ay, 颜色, soft)` | 任意彩色方向光 / 柔光箱（彩色反射 IBL） |

## 能力与边界

已提供：PBR 直接光 + IBL、程序化环境/几何/纹理、法线贴图、顶点色、节点层级与逐帧动画、4x MSAA、
ACES Filmic + 曝光、透明底（`Scene::gradientBackground = false` 时输出预乘 alpha，可叠加到 2D 画布）、PNG 回读。

未包含：阴影贴图 / SSAO、点光源 / 聚光灯、透明物体排序、内置视频编码器（引擎只出帧，编码交给 ffmpeg 或外部管线）。
