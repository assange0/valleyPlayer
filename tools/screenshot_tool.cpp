#include "playercontroller.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QThread>
#include <QUrl>

#include <functional>

namespace {

// 离屏截图工具没有 QtTest；用 processEvents + 小睡实现 QTRY 式等待。
bool waitFor(const std::function<bool()> &predicate, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(10);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    return predicate();
}

void processFor(int milliseconds)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(10);
    }
}

bool saveWindow(QQuickWindow *window, const QString &path)
{
    if (!window)
        return false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    const QImage image = window->grabWindow();
    if (image.isNull()) {
        qCritical("grabWindow returned a null image for %s", qPrintable(path));
        return false;
    }
    if (!image.save(path)) {
        qCritical("Failed to save screenshot %s", qPrintable(path));
        return false;
    }
    qInfo("saved %s (%dx%d)", qPrintable(path), image.width(), image.height());
    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    // 截图只在 offscreen 下跑；显式 OpenGL backend 让 MultiEffect 走真实
    // shader 路径（纯 software 时 CoverZone 会按设计降级为纯色背景，
    // 视觉审图就看不到模糊环境光）。若宿主只有软件渲染，Qt 会自动回退。
    qputenv("QT_QPA_PLATFORM", "offscreen");
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND"))
        qputenv("QT_QUICK_BACKEND", "opengl");

    // 截图进程使用独立的临时配置目录：Settings(category:"window") 不会把
    // 上一次的 expanded/x/y 带进来，保证每次截图从同一状态开始。
    const QString screenshotConfig = QDir::tempPath()
        + QStringLiteral("/valleyPlayer-screenshots-config");
    QDir(screenshotConfig).removeRecursively();
    QDir().mkpath(screenshotConfig);
    qputenv("XDG_CONFIG_HOME", screenshotConfig.toLocal8Bit());

    QGuiApplication app(argc, argv);
    // expanded.png 在 OpenGL/offscreen 下跨 resize 抓图会拿到黑帧（RHI
    // offscreen surface 未完整重建）；脚本用第二次 software pass 专门抓它。
    const bool expandedOnly = QCoreApplication::arguments().contains(
        QStringLiteral("--expanded-only"));
    const bool softwareBackend = qEnvironmentVariable("QT_QUICK_BACKEND")
        == QStringLiteral("software");
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayer"));
    QCoreApplication::setApplicationName(QStringLiteral("valleyPlayer-screenshots"));
    QCoreApplication::setApplicationVersion(QStringLiteral("2.0"));

    QQmlApplicationEngine engine;
    engine.addImportPath(QCoreApplication::applicationDirPath());
    if (expandedOnly)
        engine.setInitialProperties({{QStringLiteral("expanded"), true},
                                     {QStringLiteral("ready"), false}});
    engine.loadFromModule("ValleyPlayer", "Main");
    if (engine.rootObjects().isEmpty()) {
        qCritical("Failed to load ValleyPlayer/Main");
        return 1;
    }

    QObject *rootObject = engine.rootObjects().constFirst();
    // Qt Quick Controls 的 ApplicationWindow 是 QQuickWindow 的 QML 子类。
    // 用 inherits() + static_cast 判断/转换，避免跨静态库/qml plugin 的
    // qobject_cast 因重复 metaobject 识别失败。
    if (!rootObject->inherits("QQuickWindow")) {
        fprintf(stderr, "Root object %s is not a QQuickWindow\n",
                rootObject->metaObject()->className());
        return 1;
    }
    auto *window = static_cast<QQuickWindow *>(rootObject);
    // 截图工具也要确定性：Settings(category:"window") 可能恢复上次 expanded，
    // 先强制目标状态，保证截图尺寸不随上一次运行漂移。
    rootObject->setProperty("expanded", expandedOnly);
    if (expandedOnly) {
        // 展开态必须从 760 直接出现；若先 show 再动画 resize，OpenGL/offscreen
        // 会抓到黑帧。临时关掉 Behavior，让窗口以最终尺寸启动。
        rootObject->setProperty("ready", false);
        rootObject->setProperty("expanded", true);
    }
    window->show();
    processFor(400);
    if (expandedOnly)
        rootObject->setProperty("ready", true);

    PlayerController *controller = PlayerController::instance();
    controller->setMuted(true); // 截图过程不出声

    const QStringList audioFiles = {
        QStringLiteral("/home/roger/Music/01 完美的一天.flac"),
        QStringLiteral("/home/roger/Music/安琴 - 传奇.mp3"),
        QStringLiteral("/home/roger/Music/林志炫 - 你的样子.wav"),
    };

    QList<QUrl> urls;
    for (const QString &path : audioFiles) {
        if (!QFileInfo::exists(path)) {
            qCritical("Missing screenshot audio: %s", qPrintable(path));
            return 1;
        }
        urls.append(QUrl::fromLocalFile(path));
    }

    // 截图工具必须可重复运行：先清空上次残留的 playlist.json，否则 addUrls
    // 会把 3 首全部当重复返回 -1，截图就永远停在 empty 状态。
    controller->playlist()->clear();
    const int first = controller->playlist()->addUrls(urls);
    if (first < 0) {
        qCritical("Failed to add screenshot playlist");
        return 1;
    }
    // 先逐首短暂装载，把 duration 回填到 PlaylistModel；否则 expanded.png
    // 只有当前曲有 04:14，其他行/总时长都是 00:00，无法审脚栏。
    for (int i = 0; i < controller->playlist()->count(); ++i) {
        controller->playIndex(i);
        waitFor([controller] { return controller->duration() > 0; }, 5000);
        controller->stop();
    }

    // 01 完美的一天.flac 没有内嵌封面；若直接 playIndex(first)，mini.png 只能
    // 看到 app.svg 占位，无法审 CoverZone 的封面/模糊/scrim。这里仍按指定
    // 顺序加入 3 首，但为视觉验收播放第 2 首（安琴 - 传奇.mp3 内嵌 PNG 封面）。
    controller->playIndex(first + 1);

    if (!waitFor([controller] { return controller->playing() && controller->position() > 0; }, 15000)) {
        qCritical("Playback did not start for mini screenshot");
        return 1;
    }
    // 等封面 metadata 到达并渲染一帧；没有封面的格式也不阻断截图。
    waitFor([controller] { return controller->hasCover(); }, 4000);
    processFor(800);

    const QDir appDir(QCoreApplication::applicationDirPath());
    const QString outputDir = appDir.filePath(QStringLiteral("screenshots"));
    if (!QDir().mkpath(outputDir)) {
        qCritical("Cannot create screenshot directory %s", qPrintable(outputDir));
        return 1;
    }

    bool ok = true;

    if (expandedOnly) {
        // 单独 process：software 后端，窗口从展开态渲染，避开 OpenGL
        // offscreen 的 resize 黑帧；歌单仍为 3 首。
        rootObject->setProperty("expanded", true);
        processFor(800);
        ok = saveWindow(window, QDir(outputDir).filePath(QStringLiteral("expanded.png"))) && ok;
        controller->stop();
        return ok ? 0 : 1;
    }

    ok = saveWindow(window, QDir(outputDir).filePath(QStringLiteral("mini.png"))) && ok;

    // 直接以 software 后端运行时顺手抓 expanded；OpenGL 下交给脚本的
    // --expanded-only 第二遍（原因见文件顶部注释）。
    if (softwareBackend) {
        rootObject->setProperty("expanded", true);
        processFor(700);
        ok = saveWindow(window, QDir(outputDir).filePath(QStringLiteral("expanded.png"))) && ok;
        rootObject->setProperty("expanded", false);
        processFor(500);
    }

    // empty：清空歌单后 CoverZone 显示 EmptyState。
    controller->stop();
    controller->playlist()->clear();
    processFor(300);
    ok = saveWindow(window, QDir(outputDir).filePath(QStringLiteral("empty.png"))) && ok;

    // error：临时坏 mp3 → errorOccurred → Toast 展示；保留 3s Toast 窗口。
    QTemporaryDir badDir;
    if (!badDir.isValid()) {
        qCritical("Cannot create temporary directory for bad mp3");
        return 1;
    }
    const QString badPath = badDir.filePath(QStringLiteral("broken.mp3"));
    QFile badFile(badPath);
    if (!badFile.open(QIODevice::WriteOnly)) {
        qCritical("Cannot create temporary bad mp3");
        return 1;
    }
    badFile.write("this is definitely not an mp3 frame");
    badFile.close();

    const int badIndex = controller->playlist()->addUrls({QUrl::fromLocalFile(badPath)});
    if (badIndex < 0) {
        qCritical("Failed to add bad mp3");
        return 1;
    }
    controller->playIndex(badIndex);
    if (!waitFor([controller] { return !controller->errorString().isEmpty(); }, 6000)) {
        qCritical("Bad file did not produce errorString");
        return 1;
    }
    processFor(300);
    ok = saveWindow(window, QDir(outputDir).filePath(QStringLiteral("error.png"))) && ok;

    controller->stop();
    return ok ? 0 : 1;
}