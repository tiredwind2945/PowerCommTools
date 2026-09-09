#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QUrl>
#include <QVector>

struct Iec104PointDefinition
{
    int ioa = 0;
    int type = 1;
    QString name;
    QString unit;
    QString source;
};

struct Iec104PointImportResult
{
    QVector<Iec104PointDefinition> points;
    QVector<Iec104PointDefinition> controls;
    QString error;
    int ignoredControls = 0;
    int skippedRows = 0;
    int overwrittenRows = 0;
};

// Product import policy and asynchronous scheduling; file syntax belongs to Core.
class Iec104PointImporter : public QObject
{
    Q_OBJECT
public:
    explicit Iec104PointImporter(QObject *parent = nullptr);
    bool loading() const { return m_loading; }
    bool load(const QUrl &url, bool useHeaderStart, const QString &encoding,
              int maximumPoints, bool uniqueAcrossTypes, bool includeControls = false);
    static Iec104PointImportResult read(const QString &path, bool useHeaderStart,
                                         const QString &encoding, int maximumPoints,
                                         bool uniqueAcrossTypes, bool includeControls = false);
signals:
    void loadingChanged();
    void completed(const Iec104PointImportResult &result);
private:
    bool m_loading = false;
    QFutureWatcher<Iec104PointImportResult> m_watcher;
};
