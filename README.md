# valleyPlayer

一个基于 **Qt 6 / Qt Quick / C++** 的本地音乐播放器，无边框窗口 + 自绘标题栏，播放逻辑全部在 C++ 里，QML 只负责界面。

> 这个项目最早是 2017 年五一用 Qt 5 + QML 写的练手项目（当时的界面见 [img/screenshots.png](img/screenshots.png)），只写了一点就停了。
> 2026 年 12 月迁移到 Qt 6：Qt 6 已经移除了 QML 的 `MediaPlayer` / `Playlist` 和 C++ 的 `QMediaPlaylist`，所以播放功能顺势全部改用 C++ 实现，构建也从 qmake 换成了 CMake。

## 界面预览

> 截图待添加，建议放到 `docs/` 目录下：
>
> - 主界面（封面，播放列表收起）—— `docs/screenshot-cover.png`
> - 播放列表展开（背景虚化）—— `docs/screenshot-playlist.png`
> - 列表项悬停出现移除按钮 —— `docs/screenshot-remove.png`

## 功能

- **无边框窗口**：自绘标题栏，可拖拽移动窗口，带最小化 / 关闭按钮
- **播放列表**：右下角按钮打开 / 关闭，淡入淡出，封面背景原地虚化；默认收起
- **播放控制**：播放 / 暂停、上一首 / 下一首、进度条拖拽跳转、两端时间显示
- **播放模式**：单曲循环 / 顺序播放 / 列表循环 / 随机播放（默认列表循环）
- **音量**：悬停音量图标弹出滑块，点击图标切换静音，图标随音量三态变化
- **列表管理**：悬停某一行时右侧出现 `×` 移除该首；标题栏的垃圾桶清空列表
- **自动切歌**：播完按当前模式自动切到下一首；无法播放的文件会自动移出列表并继续
- **托盘**：托盘图标点击可唤起窗口，右键菜单可退出
- **持久化**：退出再打开，播放列表（含顺序）、当前歌曲（暂停待播，不自动播放）、喜欢标记、音量、播放模式都在
- **喜欢**：控制栏右侧红心按钮切换当前歌曲的喜欢状态（空心 `heart.png` ↔ 实心 `love.png`）；按歌曲文件路径记忆，移除再添加、清空列表都不丢失
- **封面**：上半背景优先用当前歌曲的嵌入封面（`CoverArtImage`），无封面回退默认图；列表打开时照常虚化
- **歌曲信息**：标题下副标题只显「艺人 - 专辑」，无相关信息留空
- **标题栏**：不透明近黑 `#202020`，文字/图标对比稳定

## 目录结构

```
valleyPlayer/
├── CMakeLists.txt          CMake 工程（qt_add_executable + qt_add_qml_module）
├── main.cpp                程序入口，QApplication + QQmlApplicationEngine
├── Main.qml                窗口骨架：标题栏 + 顶部区域（封面 / 播放列表）+ 控制栏 + 托盘
├── PlayListView.qml        播放列表（ListView + 悬停移除按钮）
├── common/
│   ├── TitleBar.qml        无边框标题栏（拖拽、最小化、关闭、清空列表）
│   ├── TopBar.qml          封面背景（可虚化）
│   ├── ControlBar.qml      底部控制栏（歌曲信息、播放控制、循环、音量、添加音乐）
│   └── TimeBar.qml         进度条
├── src/
│   ├── playercontroller.*  播放控制器：QMediaPlayer + QAudioOutput，QML 里是单例 Player
│   └── playlistmodel.*     播放列表模型：QAbstractListModel，替代已删除的 QMediaPlaylist
├── img/                    图片资源（背景图 + 控件图标）
├── img.qrc                 图片资源索引（qrc:/img/img/xxx.png）
└── qtquickcontrols2.conf   Qt Quick Controls 2 样式配置
```

## 构建与运行

### 依赖

- **Qt 6.12**（开发环境为 openSUSE Tumbleweed 6.12.1），需要组件：
  `Core` `Gui` `Qml` `Quick` `QuickControls2` `Multimedia` `Widgets`
- 运行时还需要这些 QML 模块：`Qt5Compat.GraphicalEffects`、`Qt.labs.platform`、`QtQuick.Dialogs`
- **CMake ≥ 3.21**、Ninja（或 Make）
- Qt Multimedia 默认走 **ffmpeg** 后端，需要系统装有 ffmpeg
- 最小化图标是 SVG，需要 Qt 的 `qsvg` 图片格式插件

### 命令

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/valleyPlayer
```

### QML 静态检查

```bash
qmllint6 -I build Main.qml PlayListView.qml common/*.qml
```

> 注意：openSUSE 上 `qmllint` 指向的是 Qt 5 版本，Qt 6 的要写 `qmllint6`。
> 报 `import ValleyPlayer` 找不到模块属于预期（需要构建产物里的 qmldir），可以加 `--bare` 只做语法与属性检查。

## 实现要点（Qt 6 相关）

- **QML 模块化**：`qt_add_qml_module` 统一管理 QML 文件和 C++ 类型，`engine.loadFromModule("ValleyPlayer", "Main")` 加载入口
- **C++ 类型自动注册**：`QML_NAMED_ELEMENT(Player)` + `QML_SINGLETON` 暴露播放控制器，`QML_ELEMENT` + `QML_UNCREATABLE` 暴露列表模型，QML 里直接写 `Player.playAt(index)`
- **播放逻辑全在 C++**：`QMediaPlayer`（播放 / 位置 / 时长 / 元数据）+ `QAudioOutput`（Qt 6 的音量在这里）+ 自写的 `QAbstractListModel` 列表
- **无边框窗口拖拽**：`DragHandler` + `Window.startSystemMove()`，交给窗口管理器处理（X11 / Wayland 通用）
- **列表显隐**：`StackView` push / pop 一个**常驻 Item 实例**（不是 Component），pop 后不会被销毁，滚动位置能保留；栈里留一个空底页，因为 StackView 不允许 pop 掉最后一个 item
- **Qt 5 特效的兼容入口**：`import Qt5Compat.GraphicalEffects`（模糊、圆角遮罩、发光）
- **控件状态全部声明式绑定**：播放 / 暂停图标、循环模式图标、音量图标都绑定到 `Player` 的属性，不再有命令式的 `setXxxIcon()` 函数
- **状态持久化**：`QSettings`（INI）写 `~/.config/ValleyPlayer/valleyPlayer.conf`，键位 `playlist/urls`、`playlist/currentIndex`、`favorites/urls`、`playback/loopMode`、`playback/volume`（后三者兼容旧 Qt5 版配置）。列表 / 喜欢 / 切歌 / 模式等离散变化即时落盘，音量在退出时保存；恢复时丢弃已不存在的文件并重映射当前索引，且不会自动播放
- **封面与副标题**：封面经 `CoverArtImage` 读嵌入图、编码为 data-URI 供 QML `Image` 绑定（免 image provider / 跨线程锁）；艺人按 `Author → ContributingArtist → AlbumArtist` 键链取第一个非空（ffmpeg 后端通常不填 `Author`），与 `AlbumTitle` 拼成副标题，无则留空

## 已知问题与待办

- 本机 ffmpeg 播放某些 `.ape` 文件时会时断时续（暂未处理）
- 图标目前是旧的 PNG（`#AAAAAA` 风格），计划统一重画一套 SVG；右下角「播放列表开关」暂时还在用 `window.png`
- 尚未实现：窗口边缘缩放（`startSystemResize`）、标题栏双击最大化

## 许可

见 [LICENSE](LICENSE)。
