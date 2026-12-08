# 架构与状态流

## 分层

```
QML (Main / 控件)
   │ 属性绑定 + Q_INVOKABLE
   ▼
PlayerController  (QML 单例 "Player")
   ├─ PlaylistModel      条目、显示名、可用性、count
   ├─ SettingsStore      QSettings 唯一入口
   ├─ LoopPolicy         纯函数顺序策略
   └─ QMediaPlayer + QAudioOutput

CoverProvider (image://cover/<revision>)
   └─ 读取 PlayerController::coverImage()
```

`PlayerController` 是 C++ 持有的单例（挂在 `QCoreApplication` 动态属性上），
`QML_SINGLETON` 的 `create()` 返回同一个对象；main、QML、测试不会各拿一份状态。
裁剪后的 QML 不再有 `setContextProperty("musicUrl")`，音乐目录通过
`Player.musicFolder` 提供。

## 播放列表状态

`PlaylistModel::Availability`：

- `Available`：文件存在，未被标记为坏文件。
- `Missing`：本地文件当前不存在。
- `Unplayable`：本次会话中 QMediaPlayer 报错。

状态不持久化。启动时 `loadState()` 保留全部 URL，只把不存在的本地文件标为
`Missing`；文件恢复后下一次 `refreshAvailability()` 会回到 `Available`。

## 错误/跳过流程

```
errorOccurred
  ├─ 标记当前条目的 Unplayable
  ├─ 记录 lastError + qWarning
  ├─ stop()
  └─ if (m_wantPlay)
        ├─ 按当前模式寻找下一个 Available
        ├─ 最多尝试 count 次（m_skipAttempts）
        ├─ 找到 -> setCurrentIndex + play
        └─ 找不到 -> 停止并保留 lastError
```

`m_wantPlay` 表示“用户想听歌”，不是 `QMediaPlayer::playbackState()`。
因此错误已经让后端变成 `StoppedState` 时，仍能正确判断是否应该继续。
启动恢复/用户暂停时 `m_wantPlay == false`，只标记，不自动跳，也不会批量清理歌单。

## 保存策略

- 切歌：`currentIndexChanged -> 250ms debounce -> playlist/currentIndex`
- 增删/清空：立即写 `playlist/urls` + `currentIndex`
- 音量/静音/模式：只写对应 `playback/*`
- 喜欢：写 `favorites/urls`
- `aboutToQuit`：停止 debounce、全量保存并 `sync()`

## QML 结构

- `Main.qml`：窗口、标题栏、封面区、播放列表层、控制栏、托盘、确认框/Toast。
- 播放列表层是常驻 `PlayListView`，用 `opacity` + `visible` 控制显隐，不再用
  `StackView` reparent，也不再需要空底页。
- `PlaylistRow` 是 delegate：`required property` 绑定 model role，文本 `elide`，
  不可用状态在行内显示。
- `IconButton` 统一 hover/pressed、tooltip、cursor 和 `Accessible.name`。
- `VolumeControl` 负责图标、Popup、滑块、静音和关闭延时。
- `Theme.qml` 是 `pragma Singleton`，由 CMake 的
  `QT_QML_SINGLETON_TYPE` 生成 qmldir 中的 singleton 条目。

## 测试

- `tst_core`：PlaylistModel 去重/状态/导航、LoopPolicy、NameParser、SettingsStore。
- `tst_state`：启动恢复时缺失文件保留、索引保留、不自动播放。
- `tst_integration`：真实 QMediaPlayer + 坏文件/缺失文件，验证“不删除、标记、跳过、全部坏文件停止”。
- `tst_qml`：窗口加载、关闭到托盘逻辑、行状态。
- `scripts/headless.sh`：所有测试的 offscreen 入口，避免继承宿主 Wayland。
- `scripts/screenshots.sh`：Xvfb + xcb，让 `MultiEffect` 真正渲染截图。