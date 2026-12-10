# valleyPlayer

一个基于 **Qt 6 / Qt Quick / C++** 的本地音乐播放器，无边框窗口 + 自绘标题栏。播放逻辑在 C++，QML 只负责界面。

这个项目最早是 2017 年用 Qt 5 + QML 写的练手项目；Qt 6 移除了 QML `MediaPlayer` / `Playlist` 和 `QMediaPlaylist`，2026 年迁移到 Qt 6，播放后端改为 `QMediaPlayer` + `QAudioOutput` + 自写 `QAbstractListModel`。

## 界面预览

主界面（封面，播放列表收起）

![主界面](docs/screenshot-cover.png "封面，播放列表收起")

播放列表展开（封面虚化 + 当前行高亮）

![播放列表展开](docs/screenshot-playlist.png "背景虚化")

## 功能

- **无边框窗口**：自绘标题栏，支持拖拽移动、最小化/最大化、关闭；默认 450×500，可拖拽边缘缩放或双击标题栏最大化（最小 450×500）。
- **播放列表**：右下角按钮打开/关闭，淡入淡出；封面用 `MultiEffect` 真正虚化；当前歌曲自动滚动到可见位置。
- **播放控制**：播放/暂停、上一首/下一首、进度条拖拽跳转、两端时间（超过 1 小时显示 `h:mm:ss`）。
- **播放模式**：单曲循环 / 顺序播放 / 列表循环 / 随机播放；图标和实际行为一致。
- **音量**：悬停图标弹出滑块，点击图标切换静音；取消静音会恢复上次非零音量。
- **列表管理**：悬停显示 `×` 移除；标题栏垃圾桶清空前弹确认框；空列表显示提示。
- **不可用文件不丢数据**：文件缺失/无法播放时保留在列表并标记；播放时自动跳到下一首可播放项，不会像旧版那样静默删除。
- **持久化**：播放列表、当前歌曲、喜欢、音量/静音、播放模式；切歌只写索引并 debounce，增删才写列表。
- **喜欢**：按歌曲文件路径记忆，移除再添加、清空列表都不丢失。
- **封面**：通过 `QQuickImageProvider`（`image://cover/...`）提供，不再把封面编码成 PNG Base64 data-URI。
- **托盘**：有托盘时关闭窗口 = 隐藏到托盘；托盘菜单支持显示/隐藏、播放暂停、上一首、下一首、退出；没有托盘时关闭即退出。
- **单实例**：第二个实例提示后退出，避免两个进程互相覆盖 QSettings。

## 不可用状态

列表条目的状态只存在于当前会话，不写回配置：

| 状态 | 含义 | 行为 |
|---|---|---|
| `Available` | 文件存在且可播放 | 正常播放 |
| `Missing` | 本地文件当前不存在 | 保留条目，播放时跳过 |
| `Unplayable` | `QMediaPlayer` 报错 | 保留条目，播放时跳过并提示 |

启动恢复时不再用 `QFileInfo::exists()` 静默删除歌单；U 盘/网络盘临时不可用不会造成数据丢失。

## 目录结构

```
valleyPlayer/
├── CMakeLists.txt
├── CMakePresets.json
├── main.cpp
├── Main.qml
├── PlayListView.qml
├── PlaylistRow.qml
├── Theme.qml                 # QML 单例：颜色/尺寸/字体
├── ConfirmDialog.qml
├── Toast.qml
├── common/
│   ├── ControlBar.qml
│   ├── IconButton.qml        # 统一的 hover/tooltip/可访问按钮
│   ├── TimeBar.qml
│   ├── TitleBar.qml
│   ├── TopBar.qml
│   ├── TransportBar.qml
│   └── VolumeControl.qml
├── src/
│   ├── playercontroller.*    # 播放/模式/错误跳过/收藏
│   ├── playlistmodel.*       # 条目、显示名、可用性状态
│   ├── settingsstore.*       # QSettings 唯一入口
│   ├── looppolicy.*          # 纯函数播放顺序
│   ├── nameparser.*          # 文件名 -> 显示名
│   └── coverprovider.*       # image provider
├── tests/
├── tools/screenshot_tool.cpp
├── scripts/
└── docs/
```

更完整的数据流和错误处理说明见 [docs/architecture.md](docs/architecture.md)。

## 构建与运行

### 依赖

- **Qt 6.8+**（开发环境 Qt 6.12.1），组件：
  `Core` `Gui` `Qml` `Quick` `QuickControls2` `Multimedia` `Widgets` `Test` `QuickTest`
- CMake ≥ 3.21、Ninja
- Qt Multimedia 的 ffmpeg 后端（系统需有 ffmpeg）
- 运行时需要 Qt 的 `qsvg` 图片插件（图标是 SVG）

不再依赖 `Qt5Compat.GraphicalEffects`；虚化使用 Qt 6 的 `QtQuick.Effects`。

### 构建

```bash
cmake --preset dev
cmake --build --preset dev
./build/dev/valleyPlayer
```

### Windows（MSVC）

Windows 默认不构建测试（`scripts/headless.sh` 是 POSIX shell），构建并部署：

```powershell
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release -DVALLEYPLAYER_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix install
```

GitHub Actions 的 Windows 构建流程见 [.github/workflows/build-windows.yml](.github/workflows/build-windows.yml)。

### 部署

`cmake --install` 会执行 `qt_generate_deploy_qml_app_script()` 生成的部署脚本：Qt 运行时、Qt 插件和 QML 模块（含 `ValleyPlayer` 的 `qmldir` 与插件）都由它补齐，Windows 上脚本内部会调用 `windeployqt`，不需要再手动执行。布局跟随 CMake 默认安装目录：

```
<prefix>/bin/valleyPlayer、qt.conf
<prefix>/<libdir>/...   Qt 库
<prefix>/<Qt 插件目录>/...   Qt 插件（官方 Qt 是 plugins/，发行版 Qt 常见 lib64/qt6/plugins）
<prefix>/<Qt QML 目录>/...   QML 模块（官方 Qt 是 qml/，发行版 Qt 常见 lib64/qt6/qml）
```

注意事项：

- 可执行文件必须装到 `bin/`（`${CMAKE_INSTALL_BINDIR}`），否则读不到同目录的 `qt.conf`。
- 发行版自带的 Qt 插件没有 RPATH/RUNPATH，install 会在调整插件 RPATH 时报错；可以装上 `patchelf` 后加 `-DQT_DEPLOY_USE_PATCHELF=ON`，或确认不需要改 RPATH 时加 `-DQT_DEPLOY_FORCE_ADJUST_RPATHS=OFF`。
- Linux 上位于系统库目录的依赖默认不会被部署，所以发行版 Qt 不会被打进包内；要自包含的包请用官方 Qt 二进制，或装在非系统前缀下的 Qt。

### 测试与静态检查

```bash
# 一键：配置 + 构建 + ctest + qmllint
./scripts/dev-check.sh

# 或分开
ctest --preset dev --output-on-failure
./scripts/lint-qml.sh build/dev
```

所有自动化测试都通过 `scripts/headless.sh` 启动，显式设置 `QT_QPA_PLATFORM=offscreen` 并 unset `WAYLAND_DISPLAY` / `DISPLAY`，因此不会误连宿主 Wayland。`tst_integration` 需要可用的多媒体后端；没有音频设备时会明确 `QSKIP`。

### 自动化测试截图

```bash
./scripts/screenshots.sh --user-config
```

脚本使用 Xvfb + xcb，让 `MultiEffect` shader 真正渲染；截图由程序内部 `QQuickWindow::grabWindow()` 完成，不依赖外部屏幕抓取。`--user-config` 会把现有配置复制到临时目录后使用，不会修改真实配置。

## 持久化

QSettings（Linux 上为 `~/.config/ValleyPlayer/valleyPlayer.conf`）键位：

- `playlist/urls`、`playlist/currentIndex`
- `favorites/urls`
- `playback/loopMode`、`playback/volume`、`playback/muted`

旧版配置可以直接读取；缺失文件不会再被自动清理。

## 已知限制

- 窗口最小尺寸为 450×500；更窄的紧凑布局尚未实现。
- 未实现搜索、拖放导入、媒体键/MPRIS、歌词、安装包。
- 某些 `.ape` 文件在本机 ffmpeg 上仍可能时断时续。
- 托盘依赖桌面环境提供系统托盘；没有托盘时关闭窗口会直接退出。
- 当前没有翻译文件，`qsTr()` 的英文/中文混用尚未整理。

## 许可

见 [LICENSE](LICENSE)。