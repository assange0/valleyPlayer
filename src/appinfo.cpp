#include "appinfo.h"

#include <QCoreApplication>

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