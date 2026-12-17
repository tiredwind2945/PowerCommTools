#pragma once

#include "networkinfomodels.h"
#include "networkinfoprovider.h"

#include <QFutureWatcher>
#include <QHash>

class NetworkInfoController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool refreshing READ refreshing NOTIFY refreshingChanged)
    Q_PROPERTY(QString selectedAdapterId READ selectedAdapterId WRITE setSelectedAdapterId
                   NOTIFY selectedAdapterChanged)
    Q_PROPERTY(QVariantMap selectedAdapter READ selectedAdapter NOTIFY selectedAdapterChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY summaryChanged)
    Q_PROPERTY(QVariantMap routeQueryResult READ routeQueryResult NOTIFY routeQueryResultChanged)
    Q_PROPERTY(QVariantList adapterChoices READ adapterChoices NOTIFY adapterChoicesChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QAbstractItemModel *adapters READ adapters CONSTANT)
    Q_PROPERTY(QAbstractItemModel *routes READ routes CONSTANT)
    Q_PROPERTY(QAbstractItemModel *events READ events CONSTANT)

public:
    explicit NetworkInfoController(QObject *parent = nullptr);

    bool refreshing() const;
    QString selectedAdapterId() const;
    void setSelectedAdapterId(const QString &adapterId);
    QVariantMap selectedAdapter() const;
    QVariantMap summary() const;
    QVariantMap routeQueryResult() const;
    QVariantList adapterChoices() const;
    QString statusMessage() const;
    QAbstractItemModel *adapters();
    QAbstractItemModel *routes();
    QAbstractItemModel *events();

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setRouteFilter(const QString &interfaceId,
                                    const QString &searchText);
    Q_INVOKABLE void queryRoute(const QString &targetIp);
    Q_INVOKABLE void refreshRoute(const QString &targetIp);
    Q_INVOKABLE bool exportNetworkInfo(const QUrl &fileUrl);
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE void requestProbe(const QString &probeType);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void refreshingChanged();
    void selectedAdapterChanged();
    void summaryChanged();
    void routeQueryResultChanged();
    void adapterChoicesChanged();
    void statusMessageChanged();
    void probeRequested(const QString &probeType, const QString &interfaceId,
                        const QString &sourceIp);

private:
    void applySnapshot(NetworkSnapshot snapshot);
    void updateSummary();
    void appendArpResult(const NetworkRouteInfo &route, const QString &target);
    void appendRefreshEvents(const QVector<NetworkAdapterInfo> &previousAdapters,
                             const QVariantMap &previousSummary);
    const NetworkRouteInfo *defaultRoute() const;
    QVariantMap adapterMap(const NetworkAdapterInfo *adapter) const;

    QFutureWatcher<NetworkSnapshot> m_refreshWatcher;
    bool m_refreshing = false;
    QString m_pendingRouteTarget;
    bool m_arpReadable = false;
    QDateTime m_arpReadAt;
    QVector<NetworkDiagnostic::ArpCacheEntry> m_arpEntries;
    QHash<QString, QString> m_previousArpMac;
    NetworkAdapterModel m_adapters;
    RouteTableModel m_routes;
    NetworkEventModel m_events;
    QString m_selectedAdapterId;
    QVariantMap m_summary;
    QVariantMap m_routeQueryResult;
    QVariantList m_adapterChoices;
    QString m_statusMessage;
};
