# Valley Player

一个用 Qt 6 / QML 重写的无边框迷你音乐播放器：默认 440×480 迷你窗，可展开为 440×760 的歌单视图；保留旧版“圆形播放键 + 圆角卡片 + 暖珊瑚 accent”的形态基因，同时重做了封面、模糊环境光、托盘、搜索、拖拽和会话恢复。

> 旧版 Qt5 截图见 [`img/screenshots.png`](img/screenshots.png)，作为 redesign 前后对照基线。

## 截图

| mini | expanded |
| --- | --- |
| ![mini](docs/screenshots/mini.png) | ![expanded](docs/screenshots/expanded.png) |

| empty | error |
| --- | --- |
| ![empty](docs/screenshots/empty.png) | ![error](docs/screenshots/error.png) |

## 特性

- **双态窗口**：迷你窗 ↔ 展开歌单，220ms OutCubic 高度动画；展开态/窗口位置用 `QtCore.Settings` 持久化。
- **封面区**：真实内嵌封面（`CoverProvider` → `image://cover/...`）、MultiEffect 模糊环境光、scrim、真正被圆角 mask 裁切的封面卡；无封面时回退 app SVG；Software 后端自动降级为纯色 panel。
- **播放闭环**：mp3 / flac / wav / ogg / ape / wma / m4a（实际测试矩阵见下）；播放/暂停、上/下一首、四态循环、seek、音量/静音、坏文件自动跳歌和中文 Toast。
- **完整歌单**：搜索标题/歌手、当前曲高亮、双击播放、hover 删除、右键菜单（播放/删除/收藏）、清空二次确认、整窗拖拽加歌。
- **收藏**：`QSettings` 的 `favorites/urls` 持久化，迷你窗心形按钮与列表右键均可收藏/取消；不做独立收藏库视图。
- **托盘与降级**：`SystemTrayIcon.available` 为 false（如未装 AppIndicator 的 GNOME）时，关闭=退出、Ctrl+W=最小化，不把窗口藏丢。
- **会话恢复**：歌单顺序、时长、当前曲、展开态、窗口位置保存在本地；无参数启动只装载暂停，不自动出声。
- **加载态**：APE 首开需要 FFmpeg 建索引（本机约 12s），UI 从 `playIndex` 起显示“加载中…”，不会假装卡死。
- **Windows 回退**：个别驱动/远程桌面下透明无边框有伪影时，可设 `VALLEYPLAYER_NATIVE_FRAME=1` 退回系统边框（详见下文）。

## 构建

### Linux（openSUSE Tumbleweed 示例）

依赖 Qt 6.5+（开发使用 6.12.1）、CMake ≥ 3.21、Ninja、GCC/MSVC 等 C++17 编译器：

```bash
sudo zypper install cmake ninja gcc-c++ \
  qt6-base-devel qt6-declarative-devel qt6-multimedia-devel \
  qt6-quickcontrols2-devel qt6-svg-devel qt6-quicktest-devel qt6-tools-devel

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

其他发行版请安装同名组件的开发包（Qt6 Core/Gui/Qml/Quick/QuickControls2/Multimedia/Svg/Widgets/Test/QuickTest）。`Qt6::QuickEffects` 是可选 CMake 目标；MultiEffect 的 QML 插件由 Qt 发行版提供即可，不强制 C++ 链接。

### Windows 10/11

- 安装 **Qt 6.8 LTS**（在线安装器，MSVC 2022 64-bit 组件）和 **Visual Studio 2022 Build Tools**（含 C++ 桌面开发）。
- 安装 CMake ≥ 3.21 与 Ninja，然后在 “x64 Native Tools Command Prompt” 中：

```bat
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/msvc2022_64
cmake --build build
```

若 CMake 找不到 Qt，确认 `CMAKE_PREFIX_PATH` 指向对应 Qt 安装目录。Windows 实机验收步骤见 [REWRITE_PLAN.md §10.9](REWRITE_PLAN.md#109-windows-手动验收-checklist用户实机执行)。

## 运行

```bash
./build/valleyPlayer
./build/valleyPlayer "/path/to/audio1.mp3" "/path/to/audio2.flac"
```

- 带位置参数：把文件加入歌单并播放第一首新增曲。
- 不带参数：恢复上次歌单/顺序/当前曲/展开态/窗口位置；只装载暂停，不自动播放。
- 支持格式：mp3、flac、wav、ogg、ape、wma、m4a；实际回归矩阵覆盖 mp3/flac/wav/ape，ogg/wma 无样本不承诺。
- 歌单、收藏、音量/静音/循环模式、窗口状态都写入 `QStandardPaths` 下的用户配置目录。

### Windows 系统边框回退

Windows 个别显卡驱动或远程桌面会破坏透明无边框窗口（黑底/阴影伪影）。遇到时设置环境变量后启动：

```bat
set VALLEYPLAYER_NATIVE_FRAME=1
build\valleyPlayer.exe
```

此时窗口改用系统边框，`Main` 隐藏自绘最小化/关闭键（列表键和拖拽保留），背景不透明、圆角为 0。Linux/macOS 不受影响。

## 快捷键

| 按键 | 动作 | 按键 | 动作 |
| --- | --- | --- | --- |
| `Space` | 播放/暂停 | `Ctrl+O` | 添加文件 |
| `←` / `→` | 后退/前进 5 秒 | `↑` / `↓` | 音量 ±5% |
| `N` / `P` | 下一首/上一首 | `M` | 静音 |
| `Ctrl+L` | 展开/收起列表 | `Esc` | 收起列表 |
| `Ctrl+Q` | 退出 | `Ctrl+W` | 收托盘/最小化 |

所有图标按钮都有 tooltip；循环模式 tooltip 会显示当前模式（顺序/列表循环/单曲循环/随机）。

## 测试

```bash
bash scripts/run-tests.sh          # configure + build + ctest + qmllint
ctest --test-dir build --output-on-failure
bash scripts/grab-screenshots.sh   # build/screenshots/{mini,expanded,empty,error}.png
```

> **openSUSE 主机注意**：`/usr/bin/qmllint` 和 `/usr/bin/qmltestrunner` 是 Qt5 符号链接。手动命令必须用 `qmllint6` / `qmltestrunner6`，或直接用 `/usr/lib64/qt6/bin/qmllint`、`/usr/lib64/qt6/bin/qmltestrunner`；CMake 内使用 `$<TARGET_FILE:Qt6::qmltestrunner>`。

测试分层：

- **L1 `tst_core`**：PlaylistModel、NameParser、LoopPolicy、搜索代理、1000 首性能/信号粒度、收藏与 JSON/currentIndex 持久化。
- **L2 `tst_qml`**：窗口/TitleBar、IconButton、ProgressBar、VolumeControl、CoverZone、TrackRow、ConfirmDialog、Main 双态与快捷键。
- **L3 `tst_integration`**：真实 mp3/flac/wav/ape 播放、seek、错误跳歌、恢复、QSettings round-trip；无声（muted）运行。
- **L4 `grab_screenshots`**：offscreen 渲染 4 张验收图；审图 checklist 见 `REWRITE_PLAN.md §10.5`。

## 架构概览

- `valleyPlayer_core` 是 **STATIC** backing library，同时作为 `qt_add_qml_module` 的 backing target；构建期生成共享 QML plugin 和 qmldir，使 app、qmltestrunner、截图工具都能 `import ValleyPlayer`。
- C++ 状态由 `PlayerController` 单例持有；QML 单例通过 `create()` + `QJSEngine::CppOwnership` 返回 C++ 生命周期对象。因为静态库会同时被 app 和共享 plugin 链接，单例指针挂在 `QCoreApplication` 动态属性上，避免两个 DSO 各有一份状态。
- QML 组件走**属性注入**：如 `ProgressBar { position/duration/seekable }`、`CoverZone { coverSource/empty/loading }`、`TrackRow { required title/artist/url/duration }`，组件只发意图信号，不直接依赖播放器，L2 才能独立驱动。
- 搜索使用 `PlaylistFilterModel`（`QSortFilterProxyModel`）；播放/删除通过 `sourceRow()` 映射回真实歌单行，避免筛选后操作错曲。
- 设计 token 集中在 `Theme.qml`；所有图标为项目原创 SVG（24×24、单色线性），随项目按 BSD 许可使用。
- 完整取舍、风险、里程碑与验收标准见 [`REWRITE_PLAN.md`](REWRITE_PLAN.md)。

## 许可

BSD 3-Clause License，见 [`LICENSE`](LICENSE)。
