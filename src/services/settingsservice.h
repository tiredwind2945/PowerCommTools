#pragma once
#include <QVariantMap>
namespace SettingsService {
QVariantMap readGroup(const QString &group);
void writeGroup(const QString &group, const QVariantMap &values);
}
