#pragma once

#include <QObject>

// 主题模式服务：负责模式校验与持久化（interface/themeMode），
// 色板本身由 QML 侧 Theme 单例维护，窗口层负责两者同步。
class ThemeService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)

public:
    explicit ThemeService(QObject *parent = nullptr);

    QString mode() const { return m_mode; }
    Q_INVOKABLE bool setMode(const QString &mode);
    static bool isValidMode(const QString &mode);

signals:
    void modeChanged();

private:
    QString m_mode;
};
