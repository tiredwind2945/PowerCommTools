#pragma once

#include <QHash>
#include <QString>

class QUrl;

namespace Iec103Mapping {

struct Record
{
    QString name;
    QString unit;
    double scale = 1.0;
};

struct ReadResult
{
    QHash<int, Record> table;
    QString error;
};

// Wire-measurement index is zero-based; -1 means an indication and is a distinct key.
int key(int fun, int inf, int measurementIndex = -1);

// Local UTF-8 CSV only. No records are returned on any failure.
ReadResult read(const QUrl &url);

} // namespace Iec103Mapping
