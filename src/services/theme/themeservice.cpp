#include "themeservice.h"

#include "settingsservice.h"

ThemeService::ThemeService(QObject *parent) : QObject(parent)
{
    const auto saved = SettingsService::readGroup(QStringLiteral("interface"));
    QString mode = saved.value(QStringLiteral("themeMode"),
                               QStringLiteral("light")).toString();
    if (!isValidMode(mode))
        mode = QStringLiteral("light");
    m_mode = mode;
}

bool ThemeService::isValidMode(const QString &mode)
{
    return mode == QStringLiteral("standard") || mode == QStringLiteral("light")
        || mode == QStringLiteral("dark");
}

bool ThemeService::setMode(const QString &mode)
{
    if (!isValidMode(mode))
        return false;
    if (mode == m_mode)
        return true;
    m_mode = mode;
    // 主题是即时视觉状态：先通知界面切换，持久化失败不回退当前显示，
    // 下次启动回落到上次成功写入的模式。
    emit modeChanged();
    SettingsService::writeGroup(QStringLiteral("interface"),
                                 {{QStringLiteral("themeMode"), mode}});
    return true;
}
