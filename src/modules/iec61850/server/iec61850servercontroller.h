#pragma once

#include "communicationlogcontroller.h"
#include "iec61850networkhelper.h"
#include "iec61850networkmodels.h"
#include "iec61850pointmodels.h"
#include "iec61850serverreportmodel.h"

#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QHash>
#include <QTimer>
#include <QTemporaryDir>
#include <memory>
#include <QUrl>
#include <QVariantMap>

#include <powercomm/data/model/scdmodel.h>
#include <powercomm/iec61850/iec61850server.h>

class Iec61850ServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool hasModel READ hasModel NOTIFY modelChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool networkBusy READ networkBusy NOTIFY stateChanged)
    Q_PROPERTY(bool networkHealthy READ networkHealthy NOTIFY stateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY modelChanged)
    Q_PROPERTY(QString currentIedName READ currentIedName NOTIFY selectionChanged)
    Q_PROPERTY(QString currentIedDescription READ currentIedDescription NOTIFY selectionChanged)
    Q_PROPERTY(QString listenAddress READ listenAddress NOTIFY configurationChanged)
    Q_PROPERTY(int maxMmsConnections READ maxMmsConnections WRITE setMaxMmsConnections NOTIFY configurationChanged)
    Q_PROPERTY(int listenPort READ listenPort NOTIFY configurationChanged)
    Q_PROPERTY(int clientCount READ clientCount NOTIFY sessionsChanged)
    Q_PROPERTY(QStringList activeIedNames READ activeIedNames NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap iedSessionCounts READ iedSessionCounts NOTIFY sessionsChanged)
    Q_PROPERTY(int iedCount READ iedCount NOTIFY modelChanged)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY filterChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY filterChanged)
    Q_PROPERTY(bool dualNetworkAvailable READ dualNetworkAvailable NOTIFY networkConfigurationChanged)
    Q_PROPERTY(bool useBNetwork READ useBNetwork WRITE setUseBNetwork NOTIFY networkConfigurationChanged)
    Q_PROPERTY(int selectedNetworkAdapter READ selectedNetworkAdapter NOTIFY networkConfigurationChanged)
    Q_PROPERTY(QString selectedAdapterName READ selectedAdapterName NOTIFY networkConfigurationChanged)
    Q_PROPERTY(QString selectedAdapterAddress READ selectedAdapterAddress NOTIFY networkConfigurationChanged)
    Q_PROPERTY(QString selectedAdapterNetmask READ selectedAdapterNetmask NOTIFY networkConfigurationChanged)
    Q_PROPERTY(int networkIedCount READ networkIedCount NOTIFY networkConfigurationChanged)
    Q_PROPERTY(int selectedNetworkIedCount READ selectedNetworkIedCount NOTIFY networkConfigurationChanged)
    /// 本次实际挂到网卡上的服务地址与承载网卡，供运行态页面展示（清理后为空）。
    Q_PROPERTY(QVariantList activeServiceAddresses READ activeServiceAddresses
               NOTIFY networkConfigurationChanged)
    Q_PROPERTY(QString activeServiceAdapter READ activeServiceAdapter
               NOTIFY networkConfigurationChanged)
    Q_PROPERTY(bool cleanupNetworkOnStop READ cleanupNetworkOnStop WRITE setCleanupNetworkOnStop NOTIFY networkConfigurationChanged)
    Q_PROPERTY(QVariantList categoryCounts READ categoryCounts NOTIFY pointsChanged)
    Q_PROPERTY(QVariantList modelTreeRows READ modelTreeRows NOTIFY pointsChanged)
    Q_PROPERTY(QAbstractItemModel *iedModel READ iedModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *pointModel READ pointModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *reportStateModel READ reportStateModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *networkAdapterModel READ networkAdapterModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *networkIedModel READ networkIedModel CONSTANT)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit Iec61850ServerController(QObject *parent = nullptr);
    ~Iec61850ServerController() override;

    bool loading() const { return m_loading; }
    bool hasModel() const { return !m_filePath.isEmpty(); }
    bool running() const;
    bool busy() const;
    bool networkBusy() const { return m_networkBusy; }
    bool networkHealthy() const { return m_networkHealthy; }
    QString stateText() const;
    QString errorText() const { return m_errorText; }
    QString statusText() const { return m_statusText; }
    QString fileName() const;
    QString currentIedName() const;
    QString currentIedDescription() const;
    QString listenAddress() const { return m_listenAddress; }
    int maxMmsConnections() const { return m_maxMmsConnections; }
    void setMaxMmsConnections(int count);
    int listenPort() const { return m_listenPort; }
    int clientCount() const { return m_server.clientCount(); }
    QStringList activeIedNames() const { return m_activeIedNames; }
    QVariantMap iedSessionCounts() const;
    int iedCount() const { return m_ieds.rowCount(); }
    int category() const { return m_category; }
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_pointFilter.rowCount(); }
    bool dualNetworkAvailable() const { return m_dualNetworkAvailable; }
    bool useBNetwork() const { return m_useBNetwork; }
    int selectedNetworkAdapter() const { return m_selectedNetworkAdapter; }
    QString selectedAdapterName() const;
    QString selectedAdapterAddress() const;
    QString selectedAdapterNetmask() const;
    int networkIedCount() const { return m_networkIeds.availableCount(); }
    int selectedNetworkIedCount() const { return m_networkIeds.selectedCount(); }
    QVariantList activeServiceAddresses() const;
    QString activeServiceAdapter() const;

    bool cleanupNetworkOnStop() const { return m_cleanupNetworkOnStop; }
    QVariantList categoryCounts() const;
    QVariantList modelTreeRows() const;
    QAbstractItemModel *iedModel() { return &m_iedFilter; }
    QAbstractItemModel *pointModel() { return &m_pointFilter; }
    QAbstractItemModel *reportStateModel() { return &m_reportStates; }
    QAbstractItemModel *networkAdapterModel() { return &m_networkAdapters; }
    QAbstractItemModel *networkIedModel() { return &m_networkIeds; }
    CommunicationLogController *logController() { return &m_log; }

    void setCategory(int category);
    void setUseBNetwork(bool useBNetwork);
    void setCleanupNetworkOnStop(bool cleanup);

    Q_INVOKABLE void openModel(const QUrl &fileUrl);
    Q_INVOKABLE bool restoreLastModel();
    Q_INVOKABLE bool selectIed(int visibleRow);
    Q_INVOKABLE void setIedSearchText(const QString &text);
    Q_INVOKABLE void setPointSearchText(const QString &text);
    Q_INVOKABLE void setPointColumnFilter(int column, const QString &text);
    Q_INVOKABLE int categoryCount(int category) const;
    Q_INVOKABLE bool prepareNetworkConfiguration();
    Q_INVOKABLE void refreshNetworkAdapters();
    Q_INVOKABLE bool selectNetworkAdapter(int row);
    Q_INVOKABLE bool setNetworkIedSelected(int row, bool selected);
    Q_INVOKABLE void selectAllNetworkIeds(bool selected);
    Q_INVOKABLE bool applyNetworkAndStart(const QString &port);
    /// 无网络配置的简单监听入口，仅供自动化测试与脚本使用：直接按给定地址端口启动 Core
    /// 服务，不做承载网卡选择、辅助 IP 申请与清理。页面启动必须走
    /// prepareNetworkConfiguration() + applyNetworkAndStart()，不得暴露给 QML。
    bool start(const QString &address, const QString &port);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool updatePoint(int visibleRow, const QString &valueText);
    Q_INVOKABLE bool requestClose();
    /// 服务已停止但辅助 IP 清理失败时，用户确认“保留地址并退出”。
    /// 地址与管理员侧恢复记录都保留，下次启动或手动清理仍可回收。
    Q_INVOKABLE void closeKeepingNetworkAddresses();
    /// 清理失败后重试清理（会再次请求管理员权限）。
    Q_INVOKABLE void retryNetworkCleanup();
    /// 仅自动化测试使用：注入一次“关闭过程中清理失败”的结果，不启动提权助手。
    void simulateCleanupFailureWhileClosing(const QString &message);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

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
    void networkConfigurationChanged();
    void networkConfigurationFinished(bool started);
    /// 关闭过程中辅助 IP 清理失败：必须由用户决定“保留地址退出”还是“重试清理”。
    void networkCleanupFailedOnClose(const QString &message);
    void closeReady();

private:
    struct LoadResult {
        std::shared_ptr<QTemporaryDir> snapshot;
        QString path;
        QString error;
        PowerComm::Data::SclModel model;
        QVector<PowerComm::Data::IEDInfo> iedAddresses;
    };
    struct PendingUpdate {
        QString iedName;
        QString accessPoint;
        QString domain;
        QString reference;
        QString displayReference;
        bool preset = false;
    };
    /// 服务未启动时记录的模拟值预设，启动后统一应用。
    struct PresetValue {
        QString iedName;
        QString accessPoint;
        QString domain;
        QString reference;
        QString displayReference;
        QVariant value;
    };

    void applyLoadResult(LoadResult result);
    void alignSelectionWithIedNames(const QStringList &iedNames);
    void rebuildPoints();
    void rebuildModelTreeRows() const;
    void startValueRefresh();
    void refreshValueBatch();
    /// 服务启动后把未启动时记录的预设值一次性提交给 Core。
    void applyPresets();
    void checkNetworkHealth();
    bool applyConfiguration(const QString &address, const QString &port);
    bool startConfiguredIeds(
        const QStringList &iedNames,
        const QVector<PowerComm::Iec61850::IedNetworkBinding> &bindings = {});
    void finishNetworkOperation();
    void applyNetworkOperationResult(const Iec61850NetworkOperationResult &result);
    void beginNetworkCleanup();
    void finishPendingClose();
    QVariant parsedValue(const Iec61850PointRow &point, const QString &text,
                         bool *ok, QString *error) const;
    static QString presetKey(const QString &iedName, const QString &accessPoint,
                             const QString &reference);
    void appendEvent(const QString &categoryKey, const QString &categoryLabel,
                     const QString &summary, const QString &severity = QStringLiteral("info"),
                     const QString &detail = {}, const QString &remoteEndpoint = {},
                     const QString &sessionId = {}, const QString &channelId = {},
                     const QString &correlationId = {});
    void appendFrame(const QByteArray &raw, bool sent);
    void appendFramePreview(
        const PowerComm::Iec61850::TrafficFramePreview &preview);
    // 通信日志的操作关联编号：一次总召（GI）流程共用一个编号，便于从事件定位报文。
    QString nextCorrelationId(const QString &kind);
    void setError(const QString &message);
    void setError(const PowerComm::Error &error);
    void setStatus(const QString &message);
    /// 启动耗时分段日志：不写入页面事件列表，只走统一日志，便于现场定位慢在哪一段。
    void logStartupTiming(const QString &summary);
    /// 用户重新选择网卡/地址后清掉上一次启动前检查的错误，避免旧提示挡住再次启动。
    void clearStartPrecheckError();

    QFutureWatcher<LoadResult> m_loadWatcher;
    QFutureWatcher<Iec61850NetworkOperationResult> m_networkWatcher;
    bool m_loading = false;
    QString m_filePath;
    std::shared_ptr<QTemporaryDir> m_modelSnapshot;
    QHash<quint64, Iec61850PointRow> m_pendingReads;
    PowerComm::Data::SclModel m_document;
    // 缓存最近两台 IED 的静态工程点表；预设和运行值始终单独应用。
    QHash<int, QVector<Iec61850PointRow>> m_engineeringPointCache;
    QList<int> m_engineeringPointCacheOrder;
    int m_selectedIed = -1;
    int m_category = Iec61850PointRow::TeleSignal;
    Iec61850IedModel m_ieds;
    Iec61850IedFilterModel m_iedFilter;
    Iec61850PointModel m_points;
    Iec61850PointFilterModel m_pointFilter;
    Iec61850ServerReportModel m_reportStates;
    Iec61850NetworkAdapterModel m_networkAdapters;
    Iec61850ServiceAddressModel m_networkIeds;
    PowerComm::Iec61850::Iec61850Server m_server;
    CommunicationLogController m_log;
    QTimer m_refreshTimer;
    QTimer m_networkMonitorTimer;
    // 一次启动请求从点击到 Running 的分段耗时，仅用于日志与状态提示。
    QElapsedTimer m_startClock;
    qint64 m_networkPhaseMs = -1;
    int m_refreshRow = 0;
    QHash<quint64, PendingUpdate> m_pendingUpdates;
    QHash<QString, PresetValue> m_presets;
    QString m_listenAddress = QStringLiteral("0.0.0.0");
    int m_listenPort = 102;
    int m_maxMmsConnections = 5;
    QString m_errorText;
    QString m_statusText;
    bool m_dualNetworkAvailable = false;
    bool m_useBNetwork = false;
    int m_selectedNetworkAdapter = -1;
    bool m_cleanupNetworkOnStop = true;
    bool m_networkBusy = false;
    bool m_networkCleanupOperation = false;
    bool m_networkHealthy = true;
    bool m_shutdownRequested = false;
    // 当前错误来自启动前的地址检查，用户调整网卡/地址后可以自动清除。
    bool m_startPrecheckError = false;
    // 用户已确认“保留辅助 IP 并退出”：此后关闭不再尝试清理，避免退出被提权失败锁死。
    bool m_closeKeepingNetworkAddresses = false;
    bool m_aligningSelection = false;
    int m_networkFailureCount = 0;
    mutable QVariantList m_modelTreeRows;
    mutable bool m_treeRowsDirty = true;
    Iec61850NetworkOperation m_appliedNetworkOperation;
    Iec61850NetworkOperation m_pendingNetworkOperation;
    Iec61850NetworkOperation m_activeNetworkOperation;
    QStringList m_pendingIedNames;
    QVector<PowerComm::Iec61850::IedNetworkBinding> m_pendingIedBindings;
    QStringList m_activeIedNames;
    QHash<QString, int> m_iedSessionCounts;
    // 服务端报文只有在唯一 association 时才能确定会话归属：Core 的 TrafficFramePreview
    // 不携带 association，多 association 同时活跃时保持为空而不是猜测。
    int m_activeAssociationCount = 0;
    quint64 m_lastAssociationId = 0;
    quint64 m_correlationSequence = 0;
    QString m_activeCorrelationId;
    // Core 的报文预览按窗口限流，省略数必须让用户看见，不能在页面上静默丢帧。
    quint64 m_omittedPreviews = 0;
    qint64 m_omittedPreviewLoggedMs = 0;
};
