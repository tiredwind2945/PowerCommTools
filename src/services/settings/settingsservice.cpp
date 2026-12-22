#include "settingsservice.h"
#include <QSettings>

namespace {
const QString schemaVersionKey = QStringLiteral("schemaVersion");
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

bool SettingsService::removeGroup(const QString &group)
{
    // QSettings::remove("") 会删除根组下的全部设置。
    if (group.trimmed().isEmpty() || group.startsWith('/') || group.endsWith('/'))
        return false;
    QSettings settings;
    settings.remove(group);
    settings.sync();
    return settings.status() == QSettings::NoError;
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
