#pragma once

#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

struct BrowserDocument {
    QString viewerKind;
    QString fileType;
    QString title;
    QString defaultSection;
    QVariantList navigationItems;
    QVariantMap summary;
    QVariantList diagnostics;
    QHash<QString, QVariantList> rowsBySection;
    QHash<QString, QVariantList> columnsBySection;
    QHash<QString, QString> sectionTitles;
};
