#include "appinfo.h"

#include <QCoreApplication>
#include <QtGlobal>

AppInfo::AppInfo(QObject *parent)
    : QObject(parent)
{
    // 单例由 QQmlEngine 在首次访问时创建；这里不需要手动注册或保存指针。
}

QString AppInfo::name() const
{
    return QStringLiteral("Valley Player");
}

QString AppInfo::version() const
{
    // main.cpp 里设置了 setApplicationVersion("2.0")；测试环境未设置时返回空串，
    // 比硬编码版本号更能反映“当前运行的这个程序”。
    return QCoreApplication::applicationVersion();
}

QString AppInfo::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

bool AppInfo::systemTraySupported() const
{
    // 不直接 include/link QtWidgets：用元对象类名判断当前 application 是否
    // 是 QApplication。app 是 QApplication；qmltestrunner/截图工具是
    // QGuiApplication，返回 false，Main 就不会实例化 labs.platform 托盘。
    QCoreApplication *app = QCoreApplication::instance();
    return app && app->inherits("QApplication");
}

bool AppInfo::nativeFrameFallback() const
{
    return qEnvironmentVariableIsSet("VALLEYPLAYER_NATIVE_FRAME");
}