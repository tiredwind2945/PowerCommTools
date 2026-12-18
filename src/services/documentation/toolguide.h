#pragma once

#include <QHash>
#include <QString>
#include <QVariantList>

namespace ToolGuide {
struct Illustration {
    QString url;
    QString caption;
};

QVariantList read(const QString &resourcePath, const QHash<QString, Illustration> &illustrations);
}
