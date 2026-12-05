# valleyPlayer Qt6 重写方案

> 目标平台：Linux 桌面（openSUSE Tumbleweed，Qt 6.12.1）+ Windows 10/11
> 产品形态：紧凑迷你窗 + 可展开完整播放列表（单窗口双态）
> 技术栈：Qt 6 Quick / C++，CMake 构建
> 本文档是动手前的完整施工图：架构、目录、模块划分、UI 规格、Qt5→Qt6 API 对照、里程碑与风险清单。
> 旧代码（Qt5，2017）仅作对照参考，不直接移植。

---

## 0. 结论与原则

1. **框架不换**：Qt6 Quick + C++ 对本项目（学习 Qt + 桌面本地播放器）是最优解。Widgets 做圆角/模糊/动效费力；Web/Electron/Flutter 等引入新栈且背离练 C++ 的目标。
2. **是重写不是移植**：旧代码依赖的 `QtGraphicalEffects`、QML `Playlist`、Controls 1 Styles、旧 FileDialog API 在 Qt6 均已删除或改形（见 §6）。
3. **逻辑进 C++，QML 只做展示**：旧代码最大的结构问题是逻辑散落在 QML（魔法数 `playbackState === 1`、`playbackMode 1..4`、跨文件直引 `playList/player/controlBar`）。重写后 QML 不持有播放状态。
4. **简洁优雅 = 少可见按钮 + 清晰层级 + 单一 accent 色**：次要功能收进菜单/hover/展开态，所有图标按钮带 tooltip。
5. **仓库策略**：在本 repo 开分支 `qt6-rewrite` 原地重写，保留 git 历史与 BSD LICENSE；旧文件随替换逐步删除。开发期用系统 Qt 6.12.1；Windows 侧用 Qt 在线安装器装 6.8 LTS（或同版本 6.12）保证双端一致。

---

## 1. 总体架构

```
┌──────────────────────────── QML (展示/交互) ────────────────────────────┐
│ main.qml (ApplicationWindow: mini/expanded 双态、快捷键、DropArea、托盘) │
│   TitleBar  CoverZone  NowPlaying  ProgressBar  TransportBar           │
│   PlaylistPanel(展开态)  TrackRow  VolumeControl  EmptyState  Toast     │
│   IconButton / Theme(singleton) / ConfirmDialog                        │
└───────────────▲────────────────────────────────────────────────────────┘
                │ 属性绑定 / 信号 / invokable（无 context property）
┌───────────────┴──────────────── C++ (状态/逻辑) ────────────────────────┐
│ PlayerController   播放状态、进度、音量、循环模式、切歌、错误、封面       │
│   └─ QMediaPlayer + QAudioOutput（Qt6 Multimedia）                     │
│ PlaylistModel      QAbstractListModel：歌单增删移、当前索引、JSON 持久化 │
│ CoverProvider      QQuickImageProvider：当前曲目内嵌封面                │
│ main.cpp           QApplication + 注册单例 + 引擎加载                   │
└────────────────────────────────────────────────────────────────────────┘
持久化：QSettings（音量/静音/循环模式）＋ playlist.json（歌单）＋ QML Settings（窗口几何/展开态）
```

通信规则：
- C++ 对象以 **QML 单例**（`QML_SINGLETON` + `QML_ELEMENT`，或 `qmlRegisterSingletonInstance`）暴露，QML 用 `PlayerController.xxx` 访问，**不再用 `setContextProperty`**。
- QML → C++ 只调 invokable/slot；C++ → QML 只靠 property notify 信号。禁止 QML 里写播放逻辑分支。
- 列表 delegate 使用 `required property` 接收 model role，避免旧代码 `source` 隐式上下文。

---

## 2. 目录结构

```
valleyPlayer/
├── CMakeLists.txt
├── README.md                  # 重写后更新：截图、构建说明、快捷键表
├── REWRITE_PLAN.md            # 本文档
├── LICENSE                    # 保留 BSD
├── src/
│   ├── main.cpp
│   ├── playercontroller.h/.cpp
│   ├── playlistmodel.h/.cpp
│   ├── coverprovider.h/.cpp
│   └── (可选, M4) tagservice.h/.cpp      # TagLib 批量读 tag
├── qml/
│   ├── Main.qml               # 窗口根（qt_add_qml_module 的 URI 入口）
│   ├── Theme.qml              # pragma Singleton 设计 token
│   ├── TitleBar.qml
│   ├── CoverZone.qml
│   ├── NowPlaying.qml
│   ├── ProgressBar.qml
│   ├── TransportBar.qml
│   ├── VolumeControl.qml
│   ├── PlaylistPanel.qml
│   ├── TrackRow.qml
│   ├── IconButton.qml
│   ├── EmptyState.qml
│   ├── ConfirmDialog.qml
│   └── Toast.qml
├── icons/                     # SVG 图标集（替换旧 PNG）
│   ├── play.svg pause.svg previous.svg next.svg
│   ├── repeat.svg repeat-one.svg shuffle.svg sequential.svg
│   ├── volume-high.svg volume-low.svg volume-mute.svg
│   ├── folder-add.svg trash.svg minus.svg heart.svg heart-filled.svg
│   ├── list.svg chevron-down.svg chevron-up.svg search.svg
│   └── window-min.svg window-close.svg app.svg(托盘)
└── tests/                     # (可选, M4) QtQuick Test / C++ QTest
```

CMake 要点：

```cmake
cmake_minimum_required(VERSION 3.21)
project(valleyPlayer VERSION 2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 Multimedia QuickEffects Svg Widgets)
# Widgets 必链：Qt.labs.platform 在无原生实现的平台回退到 QtWidgets（官方要求 QApplication）

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(valleyPlayer src/main.cpp src/playercontroller.cpp ...)

qt_add_qml_module(valleyPlayer
    URI ValleyPlayer
    VERSION 1.0
    QML_FILES qml/Main.qml qml/Theme.qml ...
    RESOURCES icons/play.svg ...
)
target_link_libraries(valleyPlayer PRIVATE
    Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::QuickEffects Qt6::Svg Qt6::Widgets)
```

- `qt_add_qml_module` 带来 qmllint/编译期检查与 `qml/` 文件的模块化导入（`import ValleyPlayer`），旧 `qml.qrc/img.qrc` 及 `qrc:/img/img/...` 双重前缀问题一并消失。
- Qt6 高 DPI 常开，**删除** `AA_EnableHighDpiScaling`。
- 开发期每次构建跑 `qmllint`（CMake 目标 `qt_add_qml_module` 自动生成 lint 支持），旧代码那种无用 import（Controls.Styles 1.4）会在编译期暴露。

---

## 3. C++ 模块划分

### 3.1 PlayerController（核心，M1）

```cpp
class PlayerController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)   // 有 notify，QML 直接绑定，不用 Timer
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool seekable READ seekable NOTIFY seekableChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(LoopMode loopMode READ loopMode WRITE setLoopMode NOTIFY loopModeChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QString title / artist / album ...)                     // 来自 metaData，空时回退文件名解析
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorChanged) // 独立错误位，不再塞进歌手位
public:
    enum LoopMode { Sequential, RepeatList, RepeatOne, Shuffle };      // 取代魔法数 1..4
    Q_INVOKABLE void playIndex(int i);
    Q_INVOKABLE void toggle();  void next();  void previous();
    Q_INVOKABLE void seek(qint64 ms);
    Q_INVOKABLE void cycleLoopMode();
    ...
private:
    QMediaPlayer m_player;      // source 由 currentIndex 驱动
    QAudioOutput m_audio;       // volume/muted 在这里，不在 player 上
    QStringList m_shuffleHistory; // Shuffle 模式下 previous 的回退栈
};
```

行为约定：
- `mediaStatus == EndOfMedia` → 按 LoopMode 决定 next/stop/replay（RepeatOne 也可用 `loops = MediaPlayer.Infinite`，二选一，推荐统一走切歌逻辑）。
- `errorOccurred` → 记录 errorString（Toast 展示）、自动跳下一首；连续失败 N 首则停止并提示，避免旧代码"坏文件死循环"。
- `metaData` 变化 → 更新 title/artist/album 与封面（`metaMetaData::CoverArtImage`，回退 `ThumbnailImage`）。QML 侧键名写法：`player.metaData.stringValue(mediaMetaData.Title)`（值类型名小写 m，已在 6.12 qmltypes 核实）；**推荐键值解析全部放在 C++**（`QMediaMetaData::Title`；专辑以 `AlbumTitle` 为主、`AlbumArtist` 仅 fallback——后者语义是专辑艺术家，不能直接当专辑名），QML 只读字符串属性。
- 音量/静音/循环模式写入 QSettings（组织 `ValleyPlayer`、应用 `valleyPlayer`），启动时恢复。
- 注意：Windows 后端 metadata 仅支持本地文件——本项目恰为本地播放器，无影响。

### 3.2 PlaylistModel（M1 简版 → M3 完整）

```cpp
class PlaylistModel : public QAbstractListModel {
    Q_OBJECT QML_ELEMENT QML_SINGLETON
    enum Roles { UrlRole = Qt::UserRole + 1, TitleRole, ArtistRole, DurationRole, FileNameRole };
    Q_INVOKABLE int addUrls(const QList<QUrl> &urls);   // 去重、过滤不存在文件
    Q_INVOKABLE void removeAt(int i);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void move(int from, int to);            // M3 拖拽排序可选
    Q_PROPERTY(int count / totalDuration ...)
};
```

- M1：显示名 = 文件名解析（去扩展名；按 `" - "` 拆 Artist/Title；拆不出则 Title=文件名、Artist 空）。
- M3：持久化 `QStandardPaths::AppDataLocation/playlist.json`（url 列表 + 顺序），变更防抖 500ms 落盘；启动恢复歌单与 currentIndex（恢复后暂停态，不自动响）。
- M4 可选：TagLib（`taglib-devel` / vcpkg）在 QtConcurrent 里批量补全 tag/时长，`dataChanged` 增量刷新，避免逐首开 QMediaPlayer 读 tag 的慢路径。
- 增删用 `beginInsertRows/endInsertRows` 等细粒度信号，不要 whole-model reset（旧 QML Playlist 的行为），保证 ListView 动画与滚动位置稳定。

### 3.3 CoverProvider（M2）

`QQuickImageProvider(QQuickImageProvider::Image)`，id `cover`；`requestImage` 返回当前曲目封面 QImage（无封面时返回默认占位图）。QML：`Image { source: "image://cover/current"; cache: false }`，切歌时改 source 后缀或 `reload()`。封面同时供 CoverZone 的模糊环境光与展开态缩略图使用（同一 provider，不同 id 参数）。

### 3.4 main.cpp

```cpp
QApplication app(argc, argv);            // labs.platform 回退要求 Widgets/QApplication
QApplication::setOrganizationName("ValleyPlayer");
QApplication::setApplicationName("valleyPlayer");
QQmlApplicationEngine engine;
engine.loadFromModule("ValleyPlayer", "Main");   // Qt6 推荐，替代 qrc:/main.qml
```

音乐目录默认值不再用 context property：QML 侧 `import QtCore` 后 `StandardPaths.writableLocation(StandardPaths.MusicLocation)` 直接可得。

---

## 4. QML 模块与 UI 规格

### 4.1 窗口双态（核心形态决策）

单 `ApplicationWindow`，无边框 + 透明圆角，两个状态：

| 状态 | 尺寸(起始值) | 上区内容 | 触发 |
|---|---|---|---|
| mini | 440×480 | CoverZone：封面 + 模糊环境光 + 暗渐变 scrim | 默认 |
| expanded | 440×760 | NowPlaying 横条(48px 缩略图+标题/歌手) + 搜索框 + 完整列表 + 列表脚栏 | 标题栏列表键 / 点击封面 / Ctrl+L |

- 下区两态共用：NowPlaying(mini 为整行) → ProgressBar → TransportBar。
- 切换动画：`NumberAnimation on height`（220ms, OutCubic）+ 上区 `StackLayout` 交叉淡入；**不要**用 SwipeView（桌面手势不可发现，旧代码第一页还是空页）。
- 展开态、窗口位置用 `QtCore` 的 `Settings` 持久化；mini/expanded 高度为起始值，实现时用 anchors + Layouts 自适应，**禁止**旧代码 240+230>460 式的硬编码叠加。
- 不做自由 resize（非目标）；如后期需要，加右下角 resize grip 调 `startSystemResize()`。

布局骨架（mini）：

```
ApplicationWindow (frameless, transparent, radius 12)
└─ ColumnLayout (margins 0)
   ├─ TitleBar        h32   [app 图标+名] ──拖拽区── [列表键][最小化][关闭]
   ├─ CoverZone       flex  封面圆角卡 + MultiEffect 模糊背景 + scrim；点击→expanded
   ├─ NowPlaying      h56   标题 18px/600 整行 elide + 歌手 12px 次级色
   ├─ ProgressBar     h28   细条 4px，hover 8px+handle；两端时间 11px
   └─ TransportBar    h84   [循环][上一首][ 播放大圆 ][下一首][音量]
```

expanded 上区替换为：

```
   ├─ NowPlayingStrip h64   [48px 封面][标题/歌手][收起键]
   ├─ SearchField     h36   搜索标题/歌手（代理过滤 QSortFilterProxyModel 或模型内 filter）
   ├─ ListView        flex  TrackRow h44：播放指示条|标题+歌手|时长|hover 删除
   └─ ListFooter      h40   [添加文件][清空(确认)]  共 N 首 · 总时长
```

### 4.2 设计 token（Theme.qml singleton）

| token | 值 | 用途 |
|---|---|---|
| accent | `#E0705F`（暖珊瑚，延续旧 `#ee938b` 基因但更沉稳） | 进度、选中、收藏、激活态，**唯一**强调色 |
| panel | `#F7F7F8` / surface `#FFFFFF` | 下区背景/卡片 |
| ink / ink2 | `#1F2328` / `#6B7280` | 主/次文字（下区） |
| darkInk / darkInk2 | `#FFFFFF` / `#D9D9D9` | 上区文字 |
| scrim | 黑渐变 `0.55 → 0.25`（顶→底） | 模糊图上的可读性遮罩，**修复旧版最大硬伤** |
| hover / pressed | 黑 6% / 黑 10%（下区），白 10% / 白 16%（上区） | 统一按钮态 |
| radius | 窗 12 / 卡 10 / 按钮 8 / 行 6 | 圆角节奏 |
| spacing | 4 / 8 / 12 / 16 / 24 | 间距节奏 |
| font | 系统默认（`Qt.application.font`，自动 CJK fallback）；18/600、14、12、11 | 取代旧版失效的 font.family 语句块 |

图标：全部换 **SVG**（Feather 或 Material Symbols，MIT/Apache-2.0，README 注明出处），单色路径 + `ColorOverlay` 不可用时用 MultiEffect colorization 或直接多套着色 svg；旧 PNG（含 `volumHigh.png` 拼写错误、message.png 气泡）全部退役。

### 4.3 组件要点

- **IconButton**：封装 hover/pressed/focus/checked 态 + `ToolTip.text` + 可选 accent 激活色 + 键盘 focus ring。消灭旧代码十份重复 MouseArea。所有图标按钮必须给 tooltip（循环模式 tooltip 显示当前模式名，如"循环：单曲循环"）。
- **TitleBar**：拖拽用 `window.startSystemMove()`（Qt6 原生，跨平台，取代旧版手动 delta 计算）；最小化/关闭**常驻可见**；关闭语义：托盘可用时=收托盘，否则=退出（见 §5）；不再把退出藏进 Drawer。
- **ProgressBar**：`Slider` 自定义 background/handle；`value` 绑定 `PlayerController.position`（有 notify，**删除 500ms Timer**）；`onPressedChanged: if (!pressed) seek(value)`；hover 时条加粗、handle 显现；时间标签 11px 放条两端下方。
- **VolumeControl**：图标点击=静音切换；hover 150ms 意图延迟后弹出 `Popup` 圆角卡片（MultiEffect shadow）内横滑条；Popup 内 hover 保持、离开 200ms 关闭（用 Timer 统一管理，取代旧版多重 hovered/focusing 判断）；handle ≥12px 可抓。
- **TrackRow**：`required property` 接 role；双击播放；hover 显示删除 IconButton；右键菜单（播放/删除/收藏 M4）；当前曲左侧 3px accent 指示条 + 播放态微动效；**不再显示 `.mp3` 原始文件名**。
- **PlaylistPanel 脚栏**：清空走 ConfirmDialog；添加走 labs.platform FileDialog（原生、多选）；支持整窗 DropArea 拖入音频文件（M3）。
- **EmptyState**：无歌单时上区显示"拖入音频文件，或点击添加"引导 + 大添加按钮，取代空模糊图。
- **Toast**：错误/提示独立展示位（底部浮层 3s 自动消失），取代 `errorString || author` 的 hack。
- **收藏**：M1 不做假按钮；M4 做真收藏（QSettings 存 url 集合 + heart-filled 态），否则不放该图标。

### 4.4 快捷键（Main.qml `Shortcut`）

| 键 | 动作 | 键 | 动作 |
|---|---|---|---|
| Space | 播放/暂停 | Ctrl+O | 添加文件 |
| ← / → | seek ∓5s | ↑ / ↓ | 音量 ±5% |
| N / P | 下一首/上一首 | M | 静音 |
| Ctrl+L | 展开/收起列表 | Esc | 收起列表 |
| Ctrl+Q | 退出 | Ctrl+W | 收托盘/最小化 |

---

## 5. 跨平台要点（Linux + Win10/11）

| 事项 | Linux | Windows 10/11 |
|---|---|---|
| 应用类 | `QApplication` + 链 `Qt6::Widgets`（labs.platform 官方回退要求） | 同左 |
| 无边框+透明圆角 | X11/Wayland 均成熟 | DWM 合成下可用；若遇阴影/渲染伪影，按 `Qt.platform.os` 回退系统边框（标题栏组件保留自绘按钮仅 Linux） |
| 窗口拖动 | `startSystemMove()`（Wayland 走 xdg-toplevel move） | 同左，原生体验 |
| 托盘 | KDE/StatusNotifier 可用；**GNOME 无 AppIndicator 扩展时 `SystemTrayIcon.available === false`** → 隐藏托盘相关入口，关闭键语义改退出 | 原生可用 |
| 托盘 API | `icon.source`（**旧 `iconSource` 已删除**）；`onActivated` 恢复窗口 | 同左 |
| 文件对话框 | `Qt.labs.platform` FileDialog（原生 GTK/KDE） | 原生 Win32 |
| 字体 | 默认 fontconfig fallback（Noto Sans CJK） | Segoe UI + 微软雅黑 自动 fallback |
| 解码 | FFmpeg 后端（6.5+ 默认）：mp3/flac/ogg/wav/ape/wma 视构建 | Qt 自带 FFmpeg，同上；M1 用真实文件做格式矩阵测试 |
| 媒体键 | M4 可选 MPRIS2（DBus） | 非目标（SMTC 成本高，不做） |
| 打包 | 系统包或 linuxdeployqt/AppImage（M5） | 在线安装器 Qt 6.8 LTS + MSVC2022/MinGW；`windeployqt`（M5） |

其他：
- `MultiEffect` 在 `QT_QUICK_BACKEND=software` 下不可用 → 启动检测并降级为无模糊纯色背景（graceful degradation）。
- Tumbleweed 滚动更新可能跳 Qt 版本；发布构建建议固定 Qt（安装器或容器），开发随系统即可。
- 高 DPI：Qt6 自动；Windows  Per-Monitor v2 自动；图标用 SVG 保证清晰。

---

## 6. Qt5 → Qt6 API 对照表（旧代码逐条）

| 旧代码位置 | Qt5 写法 | Qt6 写法 |
|---|---|---|
| 全部 qml | `import QtQuick 2.8` 等带版本 | 无版本 import：`import QtQuick` |
| main.qml / TopBar / TimeBar | `QtGraphicalEffects 1.0`：FastBlur/OpacityMask/Glow/LinearGradient | `QtQuick.Effects` **MultiEffect**：`blurEnabled/blur/blurMax`、`maskEnabled/maskSource`、`shadowEnabled/shadowColor`；渐变用 `Rectangle.gradient`（Qt6 支持）或 Shape；兼容过渡才用 `Qt5Compat.GraphicalEffects`（官方不推荐新代码） |
| main.qml | QML `Playlist` + `MediaPlayer.playlist`、`playbackMode` | **已删除**。自建 PlaylistModel + PlayerController.LoopMode |
| main.qml | `player.volume` | `AudioOutput.volume / muted` |
| main.qml | `metaData.title`（分组属性） | `player.metaData`（值类型 `mediaMetaData`）：QML `metaData.stringValue(mediaMetaData.Title)`；C++ `QMediaMetaData::Title`；封面 `CoverArtImage/ThumbnailImage` |
| main.qml | `onError`、`status` | `onErrorOccurred`、`mediaStatus`（`EndOfMedia` 常量仍在） |
| main.qml | `SystemTrayIcon.iconSource` | `icon.source`（labs.platform 仍在 Qt6） |
| main.cpp | `setContextProperty("musicUrl", ...)` | QML `QtCore` `StandardPaths`；C++ 单例暴露 |
| main.cpp | `AA_EnableHighDpiScaling` | 删除（常开） |
| PlayListView.qml | `import QtQuick.Controls.Styles 1.4` | **删除**（Controls 1 已移除，Qt6 直接报错） |
| PlayListView.qml | delegate 隐式 `source/index` | `required property url url` 等显式 role |
| ControlBar.qml | `QtQuick.Dialogs 1.2` FileDialog：`selectMultiple/fileUrls/folder` | `Qt.labs.platform` FileDialog：`fileMode: FileDialog.OpenFiles`、`files`(list<url>)、`folder`、`nameFilters`（注意 `selectedFiles/currentFolder` 是 QtQuick.Dialogs 新 API 的属性名，勿混用） |
| ControlBar.qml | `QtQuick.XmlListModel 2.0`（未使用） | 删除；Qt6 中该模块已移入 qtdeclarative 简化版，但本项目用 JSON 持久化，不需要 |
| ControlBar.qml | 手动 MouseArea delta 拖窗 | `window.startSystemMove()` |
| TimeBar.qml | 500ms Timer 轮询 position | 直接绑定（position 有 notify） |
| 各处 | `font.family: { 多行字符串 }`（JS 块只取末行，fallback 失效） | 系统默认字体 / `font.families` 列表 |
| 各处 | `playbackState === 1`、`playbackMode 1..4` | 枚举：`MediaPlayer.PlayingState`、`LoopMode.RepeatOne` |
| 构建 | `valleyPlayer.pro` + qrc | CMake + `qt_add_qml_module`（qmake 在 Qt6 仍可用但非推荐） |

参考：[Qt Multimedia 变更](https://doc.qt.io/qt-6.8/qtmultimedia-changes-qt6.html)、[Qt5Compat Graphical Effects 说明](https://doc.qt.io/qt-6/qtgraphicaleffects5-index.html)、[MultiEffect](https://doc.qt.io/qt-6/qml-qtquick-effects-multieffect.html)、[labs.platform 变更](https://doc.qt.io/qt-6/qtquicklabsplatform-changes-qt6.html)、[MediaPlayer QML](https://doc.qt.io/qt-6/qml-qtmultimedia-mediaplayer.html)、[SystemTrayIcon QML](https://doc.qt.io/qt-6/qml-qt-labs-platform-systemtrayicon.html)。

---

## 7. 里程碑与验收

> 各里程碑的自动化测试门禁、验收命令与职责划分见 **§10 测试与验收方案**。

**M0 骨架（0.5–1 天）**
CMake + qt_add_qml_module 跑通；Main.qml 无边框圆角窗口 + Theme + IconButton + TitleBar（startSystemMove、min/close）；Linux 构建运行。
验收：窗口可拖、可关、圆角透明正常；qmllint 零错误。

**M1 播放闭环（1–2 天）**
PlayerController + PlaylistModel 简版；FileDialog 加歌；transport 五键 + 循环四态；ProgressBar 绑定与 seek；音量/静音；错误跳歌 + Toast。
验收：mp3/flac/ogg/wav（+ape/wma 抽查）可播、可切、可seek；坏文件不死循环；重启恢复音量/循环模式。

**M2 迷你窗完整 UI（1–2 天）**
CoverZone（封面 + MultiEffect 模糊 + scrim）、NowPlaying、tooltip 全覆盖、快捷键表、托盘（available 检测与降级）、空态。
验收：截图对比旧版——列表/封面文字在任何背景上可读；所有图标有 tooltip；GNOME 无托盘时功能不残缺。

**M3 展开列表（1–2 天）**
双态切换动画；搜索过滤；TrackRow hover 删除/右键/双击；清空确认；拖拽加歌；playlist.json 持久化与会话恢复。
验收：440×760 展开态千首列表滚动流畅（细粒度 model 信号）；重启恢复歌单/顺序/当前曲/展开态/窗口位置。

**M4 打磨与跨平台（2–3 天）**
Windows 构建与伪影修复（必要时边框回退）；SVG 图标集替换；动画与 focus ring；TagLib 批量 tag（可选）；真收藏（可选）；MPRIS（可选 Linux）。
验收：Win10/11 实机或 VM 全功能通过；格式矩阵双端一致；图标在高 DPI 下清晰。

**M5 打包与文档（1 天）**
windeployqt / linuxdeployqt；README 更新（新截图、构建步骤、快捷键、图标许可）；删除旧 qrc/pro/PNG 残留。
验收：干净机器（无 Qt 开发环境）可运行安装包。

总计约 6–10 个业余工作日；M0–M3 结束即有完整可用的新播放器。

---

## 8. 风险与坑清单

1. **Windows 无边框+透明**：个别驱动/远程桌面下有黑底或阴影伪影 → 预留 `Qt.platform.os` 分支回退系统边框（M4 验证）。
2. **GNOME 托盘缺失**：`available === false` 必须走降级路径，否则"关闭=收托盘"会把窗口弄丢。
3. **MultiEffect 性能**：模糊源不要每帧变化；封面切换时才重生成；`autoPaddingEnabled: false` + 固定 `paddingRect` 防溢出窗口；software backend 降级。
4. **labs.platform 是 labs**：API 不保证长期稳定 → 托盘/原生对话框集中在 1–2 个 QML 文件内隔离，将来可换 QtWidgets 实现。
5. **FFmpeg 格式差异**：ape/wma 依赖构建配置 → M1 格式矩阵实测，不支持的格式加歌时提示而非播放时崩溃。
6. **模型信号粒度**：整表 reset 会毁掉 ListView 滚动与动画 → 坚持 insert/remove/move 细粒度信号。
7. **CMake 4.x**：你机器 cmake 4.5.1 已移除 <3.5 兼容；`cmake_minimum_required(3.21)` 无碍，但别抄旧教程的 2.8/3.0 写法。
8. **Tumbleweed Qt 跳版本**：开发随系统、发布固定版本；MultiEffect 要求 ≥6.5，别在更老 Qt 上承诺功能。
9. **旧资产诱惑**：旧 QML 逻辑（swipe、Drawer 退出、hover 音量）不要"顺手搬过来"，它们正是本次要修的问题。

---

## 9. 旧资产取舍

- 保留：BSD LICENSE、git 历史、"迷你双区 + 圆形播放键 + 圆角"的形态基因、暖珊瑚 accent 基因。
- 退役：全部 QML 逻辑代码、PNG 图标、bg-*.jpg（改真实封面）、qrc/pro、message.png 气泡、SwipeView/Drawer 交互。
- 参考不复制：旧截图 [img/screenshots.png](img/screenshots.png) 作为 redesign 前后对比基线。

---

## 10. 测试与验收方案

### 10.1 工程接线与隔离

- `valleyPlayer_core` 为 **STATIC lib** 且作为 `qt_add_qml_module` 的 backing target：静态 backing 会生成共享 plugin 与 qmldir 于 build 树，因此 `qmltestrunner -import ${CMAKE_BINARY_DIR}` 与集成测试 `engine.addImportPath(build)` 都能加载 `ValleyPlayer` 模块；app 与测试可执行文件均链 core。
- ctest 目标：

| 目标 | 层 | 内容 | 运行方式 |
|---|---|---|---|
| `tst_core` | L1 | C++ 单元：model/解析/LoopPolicy/持久化 | QtTest 可执行，直接跑 |
| `tst_qml` | L2 | QML 组件与窗口行为 | `Qt6::qmltestrunner -import build -input tests/qml`，env `QT_QPA_PLATFORM=offscreen` |
| `tst_integration` | L3 | 真实文件播放闭环/持久化恢复 | offscreen + 会话 PipeWire 音频 |
| `grab_screenshots` | L4 | 视觉验收截图工具（非 ctest） | offscreen `grabWindow()` → `build/screenshots/*.png` |

- 隔离：测试内 `QStandardPaths::setTestModeEnabled(true)` + `QTemporaryDir`，不污染真实歌单/设置。
- 可测试性入口：app 接受**位置参数文件路径**自动加歌（集成测试与日常共用）。
- 组件约定：**属性注入依赖**（如 ProgressBar 收 `position/duration/seekable` 属性 + `seekRequested(ms)` 信号，由 Main 绑定单例），L2 才能不依赖真实播放驱动 UI。
- 交互控件统一给 `objectName`（如 `closeButton`、`playButton`），供 QML 测试 `findChild` 定位。

### 10.2 L1 C++ 单元测试（tests/tst_core.cpp）

- PlaylistModel：addUrls 去重/过滤不存在文件；removeAt；move；count/totalDuration；**细粒度信号断言**（QSignalSpy：加歌/删歌触发 rowsInserted/rowsRemoved，**不得** modelReset）。
- 持久化：playlist.json round-trip（顺序、url 完整）。
- 文件名解析用例表：`"Artist - Title"`、多 dash（`"纯音乐 - 上海滩 - 钢琴版纯音乐"`）、无 dash、CJK、带/不带扩展名。
- LoopPolicy 纯函数：Sequential/RepeatList/RepeatOne/Shuffle 的 next/previous；shuffle 回退栈；空列表/单曲边界。

### 10.3 L2 QML 组件测试（tests/qml/tst_*.qml）

| 文件 | 里程碑 | 断言 |
|---|---|---|
| tst_window.qml | M0 | 窗口 visible/440×480/无边框；标题栏 min/close 存在且可点 |
| tst_iconbutton.qml | M0 | hover/pressed/checked 态色变化；tooltip 文本 |
| tst_progressbar.qml | M1 | value 随注入 position 变化；pressed 释放发 seekRequested |
| tst_volumecontrol.qml | M1 | 点击静音切换；Popup 意图延迟显隐 |
| tst_trackrow.qml | M3 | 双击发 playRequested；hover 显现删除键 |
| tst_confirmdialog.qml | M3 | 清空需确认；取消不触发 cleared |
| tst_main_states.qml | M3 | mini/expanded 高度切换；Space/Ctrl+L/Esc 快捷键 |

### 10.4 L3 集成测试（tests/tst_integration.cpp）

环境 `QT_QPA_PLATFORM=offscreen`，音频走会话 PipeWire（已确认 socket 存在）；不可达时 `QSKIP` 并报告转手动验收。

1. argv 注入 `/home/roger/Music/` 的 flac+mp3+wav+ape → `playing==true`、position 推进、duration>0。
   > APE 首开需 FFmpeg 建索引（本机实测约 12s）：position 断言上限 20s，playing/duration 仍 5s；**UI 必须给加载态**（M2 的 loading 指示），不得让用户以为卡死。测试期间 `muted=true`，自动化不在用户机器上出声。
2. `seek(duration-500)` → EndOfMedia → RepeatList 下 currentIndex+1 且继续播放。
3. 临时坏 .mp3（垃圾字节）→ errorOccurred → 自动跳歌、不死循环、errorString 非空。
4. 同测试 scope 二次启动 → 歌单/顺序/当前曲/音量/展开态恢复。
5. QSettings：音量/静音/循环模式 round-trip。

### 10.5 L4 视觉验收（grab_screenshots + 人工/AI 审图）

产出 `mini.png / expanded.png / empty.png / error.png`（注入 3 首真实文件；empty 为空歌单；error 为坏文件 toast）。审图 checklist：

- [ ] 上区文字在 scrim 下任何背景可读；
- [ ] 无区域重叠（旧版 240+230>460 切行问题不复现）；
- [ ] 标题/歌手 elide 正常、时间标签完整；
- [ ] 圆角/间距/单一 accent 符合 Theme token；
- [ ] 展开态列表行、搜索框、脚栏完整；
- [ ] 空态有引导文案与添加按钮；错误 toast 独立展示位。

审图人：lead（read_image）；不通过项回炉 coder。

### 10.6 格式矩阵与性能验收

- 矩阵：mp3(ID3v2.3/2.4) / flac / wav / ape × 加歌/播放/seek/切歌/tag 显示（素材即 /home/roger/Music，51 文件）。**wma/ogg 无样本，不承诺**。
- 性能：测试生成 1000 条合成 url 加歌 → 断言无 modelReset、加歌耗时 <200ms；展开态 ListView  delegate 复用（cacheBuffer 合理）滚动流畅。

### 10.7 里程碑门禁

| 里程碑 | 门禁 |
|---|---|
| M0 | qmllint 零错误 + tst_window/tst_iconbutton 绿 |
| M1 | L1 全绿 + L3 用例 1–3、5 绿 |
| M2 | L2(M0/M1 部分) 绿 + mini/empty/error 截图过 checklist |
| M3 | L2 全绿 + L3 用例 4 绿 + 性能断言绿 + expanded 截图过 checklist |
| M4 | 全量 ctest 绿 + 四图复审 + README/图标许可更新 |

### 10.8 命令与脚本

```bash
cmake -B build -G Ninja && cmake --build build
ctest --test-dir build --output-on-failure
bash scripts/run-tests.sh        # configure+build+ctest+qmllint 一键
bash scripts/grab-screenshots.sh # 产出 build/screenshots/*.png
```

> 主机工具链注意（openSUSE）：`/usr/bin/qmllint` 与 `/usr/bin/qmltestrunner` 是 **Qt5** 符号链接；Qt6 须用 `/usr/bin/qmllint6`、`/usr/bin/qmltestrunner6`（即 `/usr/lib64/qt6/bin/*`），CMake 内用 `$<TARGET_FILE:Qt6::qmltestrunner>`。脚本与手动命令禁止裸名。

### 10.9 Windows 手动验收 checklist（用户实机执行）

- [ ] Qt 6.8 LTS+MSVC2022/MinGW 构建通过；windeployqt 后干净机可运行；
- [ ] 无边框透明圆角无黑底/阴影伪影（否则启用系统边框回退分支）；
- [ ] 托盘图标/菜单/恢复窗口正常；startSystemMove 拖动正常；
- [ ] 格式矩阵与 Linux 一致；高 DPI 下 SVG 图标清晰；
- [ ] 快捷键与双态切换正常。

### 10.10 职责与降级

- lead：写 §10、派工、逐里程碑审 diff、亲跑 build/ctest/qmllint、截图审图、集成期小修、提交。
- coder（子代理 deepseek-v4.1-flash-1017）：按里程碑写代码与同批测试，交接条件=构建+ctest 绿+qmllint 零错误；不 commit。
- 用户：桌面真机体验、Windows checklist。
- 降级：offscreen 无托盘 → 跳过托盘断言（真机手动覆盖）；PipeWire 不可达 → L3 QSKIP 转手动并明确报告。