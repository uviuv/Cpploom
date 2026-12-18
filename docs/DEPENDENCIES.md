# 依赖说明 / Dependencies

中文 | [English](DEPENDENCIES.en.md)

Loom 是纯代码仓库：**不跟踪任何视频、字体或工具链二进制**。
下面所有内容都从系统包安装，或在本地拉取到被忽略的目录中。

## 系统包

```bash
sudo apt update
sudo apt install -y build-essential pkg-config \
  libegl-dev libgles-dev libfreetype-dev \
  ffmpeg fonts-noto-cjk
```

- `libegl-dev` / `libgles-dev`：无头 EGL + OpenGL ES 3.x 头文件
- `libfreetype-dev`：文字光栅化
- `ffmpeg`：视频编码 / 解码
- `fonts-noto-cjk`：中文字形（Noto Sans CJK SC / Noto Serif CJK SC）

## 字体（不入库）

```bash
cd loom
./tools/fetch_assets.sh
```

下载 Inter、Instrument Serif、JetBrains Mono 到 `assets/fonts/`，并按 `assets/fonts/SHA256SUMS` 校验。
来源与许可见 `assets/fonts/MANIFEST.md`。

## 构建

```bash
cd loom
./build.sh
```

`build.sh` 使用 `g++`/`c++`，或本地的 `../.tools/zig`（如果存在）。
需要 EGL/GLES/FreeType 头文件和 C++17 编译器。

## 运行（原生引擎 · Linux）

```bash
./loom intro    --out out/engine_intro.mp4      # 引擎介绍片 · 1080p60
./loom motion   --out out/motion_study.mp4      # 动态视觉版 · 1080p30
./loom poem     --out out/slow_down.mp4         # 排版版 · 1080p30
./loom showcase --script projects/loom_commentary.loom --out out/loom_commentary.mp4
```

## FFmpeg

如果系统没有 `ffmpeg`，可以把静态构建下载到被忽略的 `.tools/`：

```bash
cd loom
./tools/fetch_ffmpeg.sh
```

`src/video.cpp` 会先查找 `../.tools/ffmpeg`，再查找 `PATH` 里的 `ffmpeg`。

## 故意不入库的路径

| 路径 | 原因 |
| --- | --- |
| `loom/out/` | 渲染出的视频、海报、联系表、WAV |
| `loom/assets/fonts/*.ttf` | 由 `tools/fetch_assets.sh` 下载 |
| `.tools/` | 下载的 FFmpeg / 工具链头文件 |
| `.work/` | 草稿帧、草稿 |
| `loom/loom` | 编译产物 |
| `loom/video/` | 本地视频素材 |

## 示例输入

`screen_to_scene` 和 `loom_commentary` 使用名为 `out/engine_intro_720p.mp4` 的录屏素材，该文件由引擎自己生成：

```bash
./loom intro --out out/engine_intro_720p.mp4 --width 1280 --height 720 --fps 60
```

或者把 `.loom` 剧本里的 `video:` 字段替换成你自己的录屏。
