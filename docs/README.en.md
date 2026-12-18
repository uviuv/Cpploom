<h1 align="center">CppLoom</h1>

<p align="center"><strong>Code-native motion graphics engine</strong></p>

<p align="center">The timeline is code, the frame is a function.</p>

<p align="center">
<a href="https://github.com/uviuv/Cpploom/stargazers"><img src="https://img.shields.io/github/stars/uviuv/Cpploom?style=flat-square&label=stars&labelColor=3f3f46&color=18181b&logo=github&logoColor=white" alt="GitHub stars"></a>
<a href="https://github.com/user-attachments/assets/e6ae589e-42ba-4121-9e5f-dcd207867b4b"><img src="https://img.shields.io/badge/Demo-Watch-ef4444?style=flat-square&labelColor=3f3f46&logo=youtube&logoColor=white" alt="Demo"></a>
<img src="https://img.shields.io/badge/C%2B%2B-17-00599c?style=flat-square&labelColor=3f3f46&logo=cplusplus&logoColor=white" alt="C++17">
<img src="https://img.shields.io/badge/OpenGL-3.3%20Core-5586a4?style=flat-square&labelColor=3f3f46" alt="OpenGL 3.3 Core">
<img src="https://img.shields.io/badge/Dependencies-Zero-16a34a?style=flat-square&labelColor=3f3f46" alt="Zero dependencies">
<img src="https://img.shields.io/badge/License-CppLoom%20License-f59e0b?style=flat-square&labelColor=3f3f46" alt="License">
</p>

<p align="center"><a href="../README.md">中文</a> | English</p>

## Demo Film

https://github.com/user-attachments/assets/0b683179-4a56-4e61-8dbb-0f1e86ffcd27

## Features

<p align="center">A code-native video engine with no heavy dependencies: the timeline is code, the frame is a function.</p>

- **High-quality visuals**: true motion blur with 5 sub-frame samples, depth of field / Bloom / film grain / chromatic dispersion; the 3D core supports PBR (Cook–Torrance GGX), IBL, normal maps, ACES Filmic and MSAA
- **Small footprint**: a native C++ single binary — no browser, Electron, Node or any heavy runtime; fast startup, low memory
- **Zero third-party dependencies**: the 3D render core is hand-written from math library and OpenGL loader to shaders, with no GLM / GLAD / CMake
- **Built-in audio**: synthesize music and sound effects in code, beat-locked by BPM, with no sample library needed
- **Chinese typography friendly**: Canvas 2D text layout for large Chinese titles and subtitles
- **One-command output**: headless rendering straight to 1080p60 MP4

## Quick Start

```bash
cd loom
./tools/fetch_assets.sh
./build.sh
./loom intro --out out/engine_intro.mp4
```

The native engine (Loom) runs on Linux — see [`DEPENDENCIES.en.md`](DEPENDENCIES.en.md) for dependencies; the 3D engine (Loom GFX) supports Windows / Linux — see [`ENGINES.md`](ENGINES.md) (Chinese) for usage and a comparison of the two cores; see [`STRUCTURE.md`](STRUCTURE.md) (Chinese) for the repository layout.

## Community

<a href="https://linux.do"><img src="https://img.shields.io/badge/LINUX%20DO-%E7%A4%BE%E5%8C%BA-blue?style=flat" alt="LINUX DO Community"></a>

## License

CppLoom is licensed under the CppLoom License. Some uses require written authorization. See [`LICENSE`](../LICENSE) and [`COMMERCIAL.en.md`](COMMERCIAL.en.md) (or [`COMMERCIAL.md`](COMMERCIAL.md) in Chinese).
