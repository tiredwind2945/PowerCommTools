#include "settingsservice.h"
#include <QSettings>

namespace {
const QString schemaVersionKey = QStringLiteral("schemaVersion");
}

bool SettingsService::isGroupEmpty(const QString &group)
{
    if (group.trimmed().isEmpty())
        return false;
    QSettings settings;
    settings.beginGroup(group);
    return settings.allKeys().isEmpty() && settings.status() == QSettings::NoError;
}

QVariantMap SettingsService::readGroup(const QString &group)
{
    if (group.trimmed().isEmpty())
        return {};
    QSettings settings; settings.beginGroup(group);
    QVariantMap values;
    for (const auto &key : settings.childKeys()) values.insert(key, settings.value(key));
    return values;
}

QVariantMap SettingsService::readVersionedGroup(const QString &group, int currentVersion,
                                                const QStringList &legacyGroups)
{
    if (currentVersion < 1)
        return {};

    QVariantMap values = readGroup(group);
    if (!values.isEmpty()) {
        if (!values.contains(schemaVersionKey)) {
            writeVersionedGroup(group, currentVersion, values);
            values.insert(schemaVersionKey, currentVersion);
        }
        return values;
    }

    for (const QString &legacyGroup : legacyGroups) {
        values = readGroup(legacyGroup);
        if (values.isEmpty())
            continue;
        values.remove(schemaVersionKey);
        writeVersionedGroup(group, currentVersion, values);
        values.insert(schemaVersionKey, currentVersion);
        return values;
    }
    return {};
}

bool SettingsService::writeGroup(const QString &group, const QVariantMap &values)
{
    if (group.trimmed().isEmpty())
        return false;
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        if (it.key().trimmed().isEmpty())
            return false;
    }

    QSettings settings; settings.beginGroup(group);
    for (auto it = values.cbegin(); it != values.cend(); ++it) settings.setValue(it.key(), it.value());
    settings.endGroup();
    settings.sync();
    return settings.status() == QSettings::NoError;
}

bool SettingsService::writeSelection(const QString &group, const QString &key, const QString &id)
{
    if (group.trimmed().isEmpty() || key.trimmed().isEmpty() || id.isEmpty())
        return false;
#ifdef Q_OS_WIN
    if (QSettings::defaultFormat() == QSettings::NativeFormat) {
        // 原生后端 setValue 同步写注册表。回读当前用户的实际值，避免每次切换
        // 都用 sync() 强制刷新整个注册表配置单元，磁盘写回交给 Windows。
        QSettings settings;
        settings.setFallbacksEnabled(false);
        settings.beginGroup(group);
        settings.setValue(key, id);
        return settings.value(key).toString() == id && settings.status() == QSettings::NoError;
    }
#endif
    return writeGroup(group, {{key, id}});
}

bool SettingsService::removeGroup(const QString &group)
{
    // QSettings::remove("") 会删除根组下的全部设置。
    if (group.trimmed().isEmpty() || group.startsWith('/') || group.endsWith('/'))
        return false;
    QSettings settings;
    settings.setFallbacksEnabled(false);
    settings.remove(group);
    settings.sync();
    if (settings.status() != QSettings::NoError) return false;

    // Windows 后端删除子键失败时可能只输出警告。枚举父组可检测残留的空子键，
    // 也不会因尝试打开刚删除的子组而重新创建它。
    const auto slash = group.lastIndexOf('/');
    if (slash >= 0) settings.beginGroup(group.left(slash));
    const auto name = group.mid(slash + 1);
    auto sensitivity = Qt::CaseSensitive;
#ifdef Q_OS_WIN
    if (settings.format() == QSettings::NativeFormat)
        sensitivity = Qt::CaseInsensitive;
#endif
    return !settings.childGroups().contains(name, sensitivity)
        && !settings.contains(name) && settings.status() == QSettings::NoError;
}

bool SettingsService::writeVersionedGroup(const QString &group, int currentVersion,
                                          const QVariantMap &values)
{
    if (currentVersion < 1)
        return false;
    QVariantMap versionedValues = values;
    versionedValues.insert(schemaVersionKey, currentVersion);
    return writeGroup(group, versionedValues);
}
