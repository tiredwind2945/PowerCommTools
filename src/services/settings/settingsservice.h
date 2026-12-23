#pragma once
#include <QStringList>
#include <QVariantMap>
namespace SettingsService {
QVariantMap readGroup(const QString &group);
QVariantMap readVersionedGroup(const QString &group, int currentVersion,
                               const QStringList &legacyGroups = {});
bool writeGroup(const QString &group, const QVariantMap &values);
bool writeSelection(const QString &group, const QString &key, const QString &id);
bool removeGroup(const QString &group);
bool writeVersionedGroup(const QString &group, int currentVersion,
                         const QVariantMap &values);
}
