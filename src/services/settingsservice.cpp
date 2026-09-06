#include "settingsservice.h"
#include <QSettings>
QVariantMap SettingsService::readGroup(const QString &group)
{
    QSettings settings; settings.beginGroup(group);
    QVariantMap values;
    for (const auto &key : settings.childKeys()) values.insert(key, settings.value(key));
    return values;
}
void SettingsService::writeGroup(const QString &group, const QVariantMap &values)
{
    QSettings settings; settings.beginGroup(group);
    for (auto it = values.cbegin(); it != values.cend(); ++it) settings.setValue(it.key(), it.value());
}
