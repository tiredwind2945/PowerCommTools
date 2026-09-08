#pragma once

#include "communicationlogcontroller.h"
#include "iec61850servermodels.h"

#include <QFutureWatcher>
#include <QHash>
#include <QTimer>
#include <QUrl>

#include <powercomm/data/model/scdmodel.h>
#include <powercomm/iec61850/iec61850server.h>

class Iec61850ServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool hasModel READ hasModel NOTIFY modelChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY modelChanged)
    Q_PROPERTY(QString currentIedName READ currentIedName NOTIFY selectionChanged)
    Q_PROPERTY(QString currentIedDescription READ currentIedDescription NOTIFY selectionChanged)
    Q_PROPERTY(QString listenAddress READ listenAddress NOTIFY configurationChanged)
    Q_PROPERTY(int listenPort READ listenPort NOTIFY configurationChanged)
    Q_PROPERTY(int clientCount READ clientCount NOTIFY sessionsChanged)
    Q_PROPERTY(int iedCount READ iedCount NOTIFY modelChanged)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY filterChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY filterChanged)
    Q_PROPERTY(QVariantList categoryCounts READ categoryCounts NOTIFY pointsChanged)
    Q_PROPERTY(QAbstractItemModel *iedModel READ iedModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *pointModel READ pointModel CONSTANT)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit Iec61850ServerController(QObject *parent = nullptr);
    ~Iec61850ServerController() override;

    bool loading() const { return m_loading; }
    bool hasModel() const { return !m_filePath.isEmpty(); }
    bool running() const;
    bool busy() const;
    QString stateText() const;
    QString errorText() const { return m_errorText; }
    QString statusText() const { return m_statusText; }
    QString fileName() const;
    QString currentIedName() const;
    QString currentIedDescription() const;
    QString listenAddress() const { return m_listenAddress; }
    int listenPort() const { return m_listenPort; }
    int clientCount() const { return m_server.clientCount(); }
    int iedCount() const { return m_ieds.rowCount(); }
    int category() const { return m_category; }
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_pointFilter.rowCount(); }
    QVariantList categoryCounts() const;
    QAbstractItemModel *iedModel() { return &m_iedFilter; }
    QAbstractItemModel *pointModel() { return &m_pointFilter; }
    CommunicationLogController *logController() { return &m_log; }

    void setCategory(int category);

    Q_INVOKABLE void openModel(const QUrl &fileUrl);
    Q_INVOKABLE bool selectIed(int visibleRow);
    Q_INVOKABLE void setIedSearchText(const QString &text);
    Q_INVOKABLE void setPointSearchText(const QString &text);
    Q_INVOKABLE int categoryCount(int category) const;
    Q_INVOKABLE bool start(const QString &address, const QString &port);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool updatePoint(int visibleRow, const QString &valueText);

signals:
    void loadingChanged();
    void modelChanged();
    void selectionChanged();
    void configurationChanged();
    void stateChanged();
    void sessionsChanged();
    void filterChanged();
    void pointsChanged();
    void messageChanged();

private:
    struct LoadResult {
        QString path;
        QString error;
        PowerComm::Data::SclModel model;
    };
    struct PendingUpdate {
        QString accessPoint;
        QString reference;
        QString displayReference;
    };

    void applyLoadResult(LoadResult result);
    void rebuildPoints();
    void startValueRefresh();
    void refreshValueBatch();
    bool applyConfiguration(const QString &address, const QString &port);
    QVariant parsedValue(const Iec61850PointRow &point, const QString &text,
                         bool *ok) const;
    void appendEvent(const QString &categoryKey, const QString &categoryLabel,
                     const QString &summary, const QString &severity = QStringLiteral("info"),
                     const QString &detail = {}, const QString &remoteEndpoint = {},
                     const QString &sessionId = {});
    void appendFrame(const QByteArray &raw, bool sent);
    void appendFramePreview(
        const PowerComm::Iec61850::TrafficFramePreview &preview);
    void setError(const QString &message);
    void setStatus(const QString &message);

    QFutureWatcher<LoadResult> m_loadWatcher;
    bool m_loading = false;
    QString m_filePath;
    PowerComm::Data::SclModel m_document;
    int m_selectedIed = -1;
    int m_category = Iec61850PointRow::TeleSignal;
    Iec61850IedModel m_ieds;
    Iec61850IedFilterModel m_iedFilter;
    Iec61850PointModel m_points;
    Iec61850PointFilterModel m_pointFilter;
    PowerComm::Iec61850::Iec61850Server m_server;
    CommunicationLogController m_log;
    QTimer m_refreshTimer;
    int m_refreshRow = 0;
    QHash<quint64, PendingUpdate> m_pendingUpdates;
    QString m_listenAddress = QStringLiteral("0.0.0.0");
    int m_listenPort = 102;
    QString m_errorText;
    QString m_statusText;
};
