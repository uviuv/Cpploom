# 两套渲染内核

CppLoom 包含两套 C++17 渲染内核：

## Loom GFX · 通用 3D 引擎

引擎编译为静态库 `loom/gfx/build/libgfx.a`；每支视频在 `loom/films/<片名>/` 独立目录里自包含，只链接引擎库、不改引擎源码。

```bash
cd loom/gfx
./build.sh                   # → gfx/build/libgfx.a + gfx/build/gfx_example(.exe)
./build/gfx_example          # 引擎自检示例 → gfx/build/example.png

cd ../films/_template
./build.sh                   # 片子模板：链接引擎库 → _template/out/_template(.exe)
./out/_template              # 导出帧留在本片目录的 out/
```

PowerShell 下把 `./build.sh` 换成 `./build.ps1` 即可。详见 [`loom/gfx/README.md`](../loom/gfx/README.md)。

## 内核对照

| | **Loom 原生** | **Loom GFX** |
| --- | --- | --- |
| 定位 | 2D / 2.5D 动态图形、排版与合成 | 通用 PBR 3D 渲染引擎 |
| 技术栈 | C++17 · EGL · OpenGL ES 3 · FreeType · FFmpeg | C++17 · OpenGL 3.3 Core · 零第三方依赖 |
| 渲染管线 | Canvas 2D、多帧合成、DOF / Bloom / 颗粒 / 色散 | Cook–Torrance GGX、PMREM 级 IBL（辐照度 / 预滤波 / BRDF LUT）、法线贴图、ACES Filmic、MSAA |
| 内容生成 | 字体排版、程序化网格、音频合成 | 参数曲面 / 旋转体 / 圆角体、程序纹理、顶点色、任意颜色空间与渐变 |
| 平台 | Linux | Windows（已实测）· Linux（EGL 分支预留） |
| 源码 | [`loom/src/`](../loom/src) | [`loom/gfx/`](../loom/gfx) · [文档](../loom/gfx/README.md) |
