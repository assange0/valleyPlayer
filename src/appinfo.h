#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

/*
 * AppInfo —— M0 的 C++/QML 桥接示例，同时承载应用元信息。
 *
 * 为什么用 QML_ELEMENT + QML_SINGLETON，而不是 main.cpp 里的
 * setContextProperty("appInfo", ...)？
 *
 * 1. QML_ELEMENT 让 qmltyperegistrar 在构建期扫描到这个类，并把“类名 AppInfo
 *    → C++ 类型”的注册代码生成到 CMake target 的 *_qmltyperegistrations.cpp。
 *    这些注册代码再由 qt_add_qml_module 生成的 plugin（registerTypes）在
 *    QML 引擎 `import ValleyPlayer` 时调用。于是 QML 里直接写 AppInfo.name，
 *    不依赖任何全局上下文属性，类型检查（qmllint/qmlls）也能看到它。
 *
 * 2. QML_SINGLETON 声明“这个类型在模块里只有一个实例”。引擎第一次访问
 *    AppInfo 时创建它并托管生命周期；QML 侧不需要、也不能自己 new。
 *    URI 与版本来自 CMake 的 qt_add_qml_module(URI ValleyPlayer VERSION 1.0)。
 *
 * 3. 单例必须能无参构造（引擎通过元对象创建），所以构造函数给 parent 默认值。
 *
 * M1 的 PlayerController 会沿用同一套方式暴露，QML 只读属性/调 invokable，
 * 不再出现 setContextProperty。
 */
class AppInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(bool systemTraySupported READ systemTraySupported CONSTANT)
    Q_PROPERTY(bool nativeFrameFallback READ nativeFrameFallback CONSTANT)

public:
    explicit AppInfo(QObject *parent = nullptr);

    // 展示名（区别于 QCoreApplication::applicationName() 的 "valleyPlayer"）
    QString name() const;
    // 应用版本，来自 main.cpp 的 setApplicationVersion()
    QString version() const;
    // 运行时 Qt 版本，排查发行版差异时很有用
    QString qtVersion() const;

    // Qt.labs.platform 的 SystemTrayIcon/Menu 在没有原生实现的平台会回退
    // QtWidgets，构造时要求 QApplication；qmltestrunner / 截图工具是
    // QGuiApplication，若在 Main 里直接实例化托盘会打印 QCRITICAL。
    // QML 据此决定是否 Loader 激活托盘组件。
    bool systemTraySupported() const;

    // Windows 个别驱动/远程桌面下透明无边框会有黑底/阴影伪影；设置
    // VALLEYPLAYER_NATIVE_FRAME=1 时 Main 改用系统边框。QML 没有
    // qEnvironmentVariableIsSet() 全局函数，所以在 C++ 侧暴露这个只读属性。
    bool nativeFrameFallback() const;

    Q_DISABLE_COPY(AppInfo)
};