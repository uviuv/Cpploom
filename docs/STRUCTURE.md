# 仓库结构

```
.
├── README.md                  中文说明
├── LICENSE                    CppLoom License（英文）
├── docs/                      其余文档：英文 README、依赖、商业授权、引擎说明、中文许可证译文
└── loom/
    ├── src/                   原生引擎核心：渲染、Canvas、字体、音频、编码
    ├── projects/              原生片子工程：.loom 剧本 + C++ 模板
    ├── examples/hello.cpp     最小可运行工程
    ├── gfx/                   通用 PBR 3D 引擎（源码 + example + build 脚本）
    ├── films/                 3D 片子工程（本地目录，不入库）
    ├── assets/fonts/          字体清单、License、SHA256（字体文件不入库）
    ├── tools/                 fetch_assets.sh / fetch_ffmpeg.sh / 视频分析
    └── build.sh
```

## 不参与版本管理的路径

| 路径 | 原因 |
| --- | --- |
| `loom/out/` | 原生成片、海报、联系表、WAV |
| `loom/films/` | 基于 Loom GFX 的 3D 片子工程（本地目录，每片自包含） |
| `loom/gfx/build/` | GFX 引擎构建产物（`libgfx.a`、`.o`、示例程序） |
| `loom/assets/fonts/*.ttf` | 由 `tools/fetch_assets.sh` 下载 |
| `.tools/` | 下载的工具链与头文件 |
| `.work/` | 草稿帧、旧实验 |
| `loom/loom` | 原生引擎编译产物 |
| `loom/video/` | 本地视频素材 |
