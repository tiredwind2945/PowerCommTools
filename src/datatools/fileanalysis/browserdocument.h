#pragma once

#include <QHash>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QVariantList>
#include <QVariantMap>

struct BrowserWaveformChannel {
    QString name;
    QString unit;
    bool digital = false;
    QVector<QPointF> samples;
};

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
    QVector<BrowserWaveformChannel> waveformChannels;
};
