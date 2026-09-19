#include "iec104tablelayoutstore.h"

#include "settingsservice.h"

#include <QStringList>

namespace {
constexpr auto layoutGroupPrefix = "protocols/iec104/ui";
constexpr int layoutSchemaVersion = 1;

QString groupFor(const QString &key)
{
    return QString::fromLatin1(layoutGroupPrefix) + QLatin1Char('/') + key;
}
}

QVariantMap Iec104TableLayoutStore::load(const QString &key) const
{
    if (key.trimmed().isEmpty())
        return {};

    const QVariantMap values = SettingsService::readVersionedGroup(
        groupFor(key), layoutSchemaVersion);
    return {{QStringLiteral("fractions"), values.value(QStringLiteral("fractions"))},
            {QStringLiteral("hidden"), values.value(QStringLiteral("hidden"))}};
}

bool Iec104TableLayoutStore::save(const QString &key, const QVariantMap &state) const
{
    if (key.trimmed().isEmpty())
        return false;

    return SettingsService::writeVersionedGroup(
        groupFor(key), layoutSchemaVersion,
        {{QStringLiteral("fractions"), state.value(QStringLiteral("fractions"))},
         {QStringLiteral("hidden"), state.value(QStringLiteral("hidden"))}});
}
