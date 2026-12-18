<h1 align="center">CppLoom</h1>

<p align="center"><strong>代码驱动的动态图形引擎</strong> · <em>Code-native motion graphics</em></p>

<p align="center">时间线即代码，画面即函数。</p>

<p align="center">
<a href="https://github.com/uviuv/Cpploom/stargazers"><img src="https://img.shields.io/github/stars/uviuv/Cpploom?style=flat-square&label=stars&labelColor=3f3f46&color=18181b&logo=github&logoColor=white" alt="GitHub stars"></a>
<a href="https://github.com/user-attachments/assets/e6ae589e-42ba-4121-9e5f-dcd207867b4b"><img src="https://img.shields.io/badge/Demo-Watch-ef4444?style=flat-square&labelColor=3f3f46&logo=youtube&logoColor=white" alt="Demo"></a>
<img src="https://img.shields.io/badge/C%2B%2B-17-00599c?style=flat-square&labelColor=3f3f46&logo=cplusplus&logoColor=white" alt="C++17">
<img src="https://img.shields.io/badge/OpenGL-3.3%20Core-5586a4?style=flat-square&labelColor=3f3f46" alt="OpenGL 3.3 Core">
<img src="https://img.shields.io/badge/Dependencies-Zero-16a34a?style=flat-square&labelColor=3f3f46" alt="Zero dependencies">
<img src="https://img.shields.io/badge/License-CppLoom%20License-f59e0b?style=flat-square&labelColor=3f3f46" alt="License">
</p>

<p align="center">中文 | <a href="docs/README.en.md">English</a></p>

## 宣传片

https://github.com/user-attachments/assets/0b683179-4a56-4e61-8dbb-0f1e86ffcd27

## 特点
<p align="center">不依赖任何重型软件的代码视频引擎：时间线即代码，画面即函数。</p>

- **高质量画面**：5 次子帧采样真运动模糊、景深 / Bloom / 胶片颗粒 / 色散；3D 内核支持 PBR（Cook–Torrance GGX）、IBL、法线贴图、ACES Filmic 与 MSAA
- **资源占用小**：纯原生 C++ 编译的单二进制，不需要浏览器、Electron、Node 或任何重型运行时，启动快、内存省
- **零第三方依赖**：3D 渲染内核从数学库、OpenGL 加载器到着色器全部自研，不依赖 GLM / GLAD / CMake 等
- **音频自定义**：内置合成器生成配乐与音效，按 BPM 对齐画面，无需素材库
- **中文排版友好**：Canvas 2D 字体排版，中文大字、字幕信手拈来
- **一条命令出片**：headless 渲染，直接输出 1080p60 MP4

## 快速开始

```bash
cd loom
./tools/fetch_assets.sh
./build.sh
./loom intro --out out/engine_intro.mp4
```

原生引擎（Loom）运行在 Linux，依赖安装见 [`docs/DEPENDENCIES.md`](docs/DEPENDENCIES.md)；3D 引擎（Loom GFX）支持 Windows / Linux，用法与内核对照见 [`docs/ENGINES.md`](docs/ENGINES.md)；目录结构见 [`docs/STRUCTURE.md`](docs/STRUCTURE.md)。

## 社区

<a href="https://linux.do"><img src="https://img.shields.io/badge/LINUX%20DO-%E7%A4%BE%E5%8C%BA-blue?style=flat" alt="LINUX DO 社区"></a>

## 许可

CppLoom 采用（CppLoom License）许可。一些形式需要获得书面授权。详见 [`LICENSE`](LICENSE) 与 [`COMMERCIAL.md`](docs/COMMERCIAL.md)。
