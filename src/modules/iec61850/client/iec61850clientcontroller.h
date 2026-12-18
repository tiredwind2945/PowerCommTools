#pragma once

#include "communicationlogcontroller.h"
#include "iec61850clientmodels.h"
#include "iec61850pointmodels.h"
#include "iec61850reportmapping.h"

#include <QFutureWatcher>
#include <QHash>
#include <QQueue>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QVector>

#include <memory>
#include <functional>

#include <powercomm/data/model/scdmodel.h>
#include <powercomm/iec61850/iec61850client.h>

class Iec61850ClientController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(quint64 controlContextRevision READ controlContextRevision NOTIFY controlContextChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool hasModel READ hasModel NOTIFY modelChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    /// 工程模型与远端模型不一致时的差异摘要（为空表示一致或尚未核验）。
    Q_PROPERTY(QString modelMismatchDetail READ modelMismatchDetail NOTIFY messageChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY modelChanged)
    Q_PROPERTY(QString currentIedName READ currentIedName NOTIFY selectionChanged)
    Q_PROPERTY(QString currentIedAddress READ currentIedAddress NOTIFY selectionChanged)
    /// 地址输入框的可编辑值：随 IED/访问点选择重置，用户输入后以输入为准。
    Q_PROPERTY(QString addressText READ addressText WRITE setAddressText
               NOTIFY addressTextChanged)
    Q_PROPERTY(QStringList accessPointOptions READ accessPointOptions NOTIFY accessPointOptionsChanged)
    Q_PROPERTY(int accessPointIndex READ accessPointIndex WRITE setAccessPointIndex
               NOTIFY selectionChanged)
    Q_PROPERTY(int iedCount READ iedCount NOTIFY modelChanged)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY filterChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY filterChanged)
    Q_PROPERTY(bool hasSelectedControl READ hasSelectedControl NOTIFY stateChanged)
    Q_PROPERTY(QString selectedControlReference READ selectedControlReference NOTIFY stateChanged)
    Q_PROPERTY(bool autoRefresh READ autoRefresh WRITE setAutoRefresh NOTIFY autoRefreshChanged)
    /// 进入遥控/遥调/报告视图时的临时暂停：只影响定时器，不改写用户保存的开关偏好。
    Q_PROPERTY(bool autoRefreshSuspended READ autoRefreshSuspended
               NOTIFY autoRefreshSuspendedChanged)
    Q_PROPERTY(QVariantList iedTreeRows READ iedTreeRows NOTIFY modelChanged)
    Q_PROPERTY(QVariantList modelTreeRows READ modelTreeRows NOTIFY pointsChanged)
    Q_PROPERTY(QVariantList categoryCounts READ categoryCounts NOTIFY pointsChanged)
    Q_PROPERTY(QString portText READ portText WRITE setPortText NOTIFY configurationChanged)
    Q_PROPERTY(int localAddressIndex READ localAddressIndex
               NOTIFY localAddressSelectionChanged)
    Q_PROPERTY(QStringList localAddressOptions READ localAddressOptions NOTIFY localAddressOptionsChanged)
    Q_PROPERTY(QStringList visiblePointOptions READ visiblePointOptions NOTIFY filterChanged)
    Q_PROPERTY(QAbstractItemModel *iedModel READ iedModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *pointModel READ pointModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *reportModel READ reportModel CONSTANT)
    Q_PROPERTY(int reportCount READ reportCount NOTIFY reportsChanged)
    Q_PROPERTY(int visibleReportCount READ visibleReportCount NOTIFY reportsChanged)
    Q_PROPERTY(int controllableVisibleReportCount READ controllableVisibleReportCount NOTIFY reportsChanged)
    Q_PROPERTY(bool reportOperationsAllowed READ reportOperationsAllowed NOTIFY stateChanged)
    Q_PROPERTY(int selectedReportCount READ selectedReportCount NOTIFY reportsChanged)
    Q_PROPERTY(int selectedVisibleReportCount READ selectedVisibleReportCount NOTIFY reportsChanged)
    Q_PROPERTY(bool autoRestoreReports READ autoRestoreReports WRITE setAutoRestoreReports NOTIFY reportsChanged)
    /// 报告条目（数据集成员的实际上送记录），供现场核对 SOE 顺序与上送原因。
    Q_PROPERTY(QAbstractItemModel *reportEntryModel READ reportEntryModel CONSTANT)
    Q_PROPERTY(int reportEntryCount READ reportEntryCount NOTIFY reportsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit Iec61850ClientController(QObject *parent = nullptr);
    ~Iec61850ClientController() override;

    quint64 controlContextRevision() const { return m_controlContextRevision; }
    bool loading() const { return hasBusyFlag(BusyLoading); }
    bool connected() const;
    bool connecting() const;
    bool busy() const;
    bool hasModel() const { return !m_filePath.isEmpty(); }
    QString stateText() const;
    QString statusText() const { return m_statusText; }
    QString errorText() const { return m_errorText; }
    QString modelMismatchDetail() const { return m_modelMismatchDetail; }
    QString fileName() const;
    QString currentIedName() const;
    QString currentIedAddress() const;
    QString addressText() const { return m_addressText; }
    void setAddressText(const QString &text);
    void setPortText(const QString &text);
    /// 选择本地绑定网卡：0 表示自动选择出口网卡，其余按 localAddressOptions 下标取值。
    Q_INVOKABLE void setLocalAddressIndex(int index);
    /// 当前 IED 可选的访问点/网络腿地址（默认第一项为主用地址）。
    QStringList accessPointOptions() const;
    int accessPointIndex() const { return m_accessPointIndex; }
    void setAccessPointIndex(int index);
    int iedCount() const { return m_ieds.rowCount(); }
    int category() const { return m_category; }
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_pointFilter.rowCount(); }
    bool hasSelectedControl() const;
    QString selectedControlReference() const;
    bool autoRefresh() const { return m_autoRefresh; }
    bool autoRefreshSuspended() const { return m_autoRefreshSuspended; }
    /// 已选择（SBO）且未超时的遥控对象可以立即 Cancel，不必等 10 秒超时。
    Q_INVOKABLE bool cancelSelectedControl();
    QVariantList iedTreeRows() const;
    QVariantList modelTreeRows() const;
    QVariantList categoryCounts() const;
    QString portText() const { return m_portText; }
    /// 本地绑定网卡在 localAddressOptions 中的下标；0 表示自动选择出口网卡。
    int localAddressIndex() const;
    QStringList localAddressOptions() const { return m_localAddressOptions; }
    QStringList visiblePointOptions() const;
    QAbstractItemModel *iedModel() { return &m_iedFilter; }
    QAbstractItemModel *pointModel() { return &m_pointFilter; }
    QAbstractItemModel *reportModel() { return &m_reportFilter; }
    int reportCount() const { return m_reports.rowCount(); }
    int visibleReportCount() const { return m_reportFilter.rowCount(); }
    int selectedReportCount() const;
    int controllableVisibleReportCount() const;
    bool reportOperationsAllowed() const { return m_onlineDiscoveryComplete && m_modelMatchesRemote; }
    int selectedVisibleReportCount() const;
    bool autoRestoreReports() const { return m_autoRestoreReports; }
    void setAutoRestoreReports(bool enabled);
    QAbstractItemModel *reportEntryModel() { return &m_reportEntries; }
    int reportEntryCount() const { return m_reportEntries.count(); }
    CommunicationLogController *logController() { return &m_log; }

    void setCategory(int category);
    void setAutoRefresh(bool enabled);
    /// 暂停/恢复自动刷新：页面进入遥控、遥调、报告视图时暂停，避免读取队列长期占用
    /// 唯一在途请求，使控制类操作按钮持续不可用。
    Q_INVOKABLE void setAutoRefreshSuspended(bool suspended);
    /// 重新枚举可用出口网卡；网卡热插拔后由页面显式触发。
    Q_INVOKABLE void refreshLocalAddressOptions();

    Q_INVOKABLE void openModel(const QUrl &fileUrl);
    Q_INVOKABLE bool selectIed(int visibleRow);
    Q_INVOKABLE void setIedSearchText(const QString &text);
    Q_INVOKABLE void setPointSearchText(const QString &text);
    Q_INVOKABLE void setPointColumnFilter(int column, const QString &text);
    Q_INVOKABLE int categoryCount(int category) const;
    Q_INVOKABLE bool connectToIed(const QString &address, const QString &port,
                                  const QString &localAddress = {});
    Q_INVOKABLE void disconnectFromIed();
    Q_INVOKABLE bool readPoint(int visibleRow);
    Q_INVOKABLE bool readVisiblePoints();
    Q_INVOKABLE bool writePoint(int visibleRow, const QString &valueText);
    Q_INVOKABLE bool operatePoint(int visibleRow, bool value, bool selectOnly = false,
                                  int valueKindOverride = -1);
    /// 遥控提交前的预览：确认框据此展示实际下发的控制值、控制模式和来源，
    /// 与 operatePoint 共用同一套判定，避免展示与命令不一致。
    Q_INVOKABLE QVariantMap controlPreview(int visibleRow, bool value,
                                           int valueKindOverride = -1) const;
    Q_INVOKABLE bool operateConfirmedPoint(int visibleRow, bool value, int valueKindOverride,
                                           const QVariantMap &preview);
    Q_INVOKABLE QVariantMap pointDetails(int visibleRow) const;
    /// row 为报告列表（过滤后）的可见行下标。
    Q_INVOKABLE bool setReportEnabled(int row, bool enabled);
    Q_INVOKABLE void setReportSelected(int row, bool selected);
    Q_INVOKABLE void selectVisibleReports(bool selected);
    Q_INVOKABLE bool setSelectedReportsEnabled(bool enabled);
    Q_INVOKABLE bool triggerGeneralInterrogation(int row);
    Q_INVOKABLE void setReportSearchText(const QString &text);
    /// 清空报告条目（不改变订阅状态）。
    Q_INVOKABLE void clearReportEntries();
    /// 导出当前分类的点表，顺序与页面可见顺序一致；CSV（UTF-8 BOM，Excel 可直接打开）。
    Q_INVOKABLE bool exportPoints(const QUrl &fileUrl);
    /// 导出报告条目；CSV（UTF-8 BOM）。
    Q_INVOKABLE bool exportReportEntries(const QUrl &fileUrl);
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    Q_INVOKABLE bool requestClose();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void modelLoaded();
    void controlContextChanged();
    void loadingChanged();
    void modelChanged();
    void selectionChanged();
    void accessPointOptionsChanged();
    void stateChanged();
    void filterChanged();
    void pointsChanged();
    void pointValueReceived(int visibleRow);
    void reportsChanged();
    void messageChanged();
    void autoRefreshChanged();
    void autoRefreshSuspendedChanged();
    void configurationChanged();
    void localAddressOptionsChanged();
    void localAddressSelectionChanged();
    void addressTextChanged();

private:
    friend class Iec61850ClientSessionManager;
    void copyEngineeringModelFrom(const Iec61850ClientController &source, int selectedIed);
    bool hasPendingControlOperation() const;
    std::function<bool()> m_connectionAllowed;
    std::function<bool()> m_modelReplacementAllowed;
    struct LoadResult {
        QString path;
        QString error;
        PowerComm::Data::SclModel model;
        QVector<PowerComm::Data::IEDInfo> addresses;
    };

    struct SelectedControl {
        PowerComm::Iec61850::Iec61850Client::ControlCommand command;
        PowerComm::Iec61850::Iec61850Client::SelectMode selectMode =
            PowerComm::Iec61850::Iec61850Client::SelectMode::SelectWithValue;
        QDateTime expiresAt;
    };

    /// 一次遥控请求的完整决议：域名、控制对象、命令、选择模式与是否要求 Select。
    struct ControlPlan {
        bool valid = false;
        QString error;
        QString domain;
        QString object;
        PowerComm::Iec61850::Iec61850Client::ControlCommand command;
        PowerComm::Iec61850::Iec61850Client::SelectMode selectMode =
            PowerComm::Iec61850::Iec61850Client::SelectMode::SelectWithValue;
        bool selectionRequired = false;
    };

    struct PendingControl {        QString domain;
        QString object;
        PowerComm::Iec61850::Iec61850Client::ControlCommand command;
        PowerComm::Iec61850::Iec61850Client::SelectMode selectMode =
            PowerComm::Iec61850::Iec61850Client::SelectMode::SelectWithValue;
        bool operateAfterSelect = false;
    };

    void applyLoadResult(LoadResult result);
    void rebuildPoints();
    void rebuildReports();
    /// 点表或工程模型变化后重建报告成员解析器（内含按成员引用的缓存）。
    void rebuildReportResolver();
    /// 把一条报告成员落到点表：值、品质、时标，或标注未落地原因。
    void applyReportMember(const QString &domain, const QString &item,
                           const PowerComm::Iec61850::ReportItem &report,
                           const QDateTime &receivedAt, QString *entryText,
                           QDateTime *deviceTime);
    /// 同一个成员只提示一次，避免高频报告把事件列表刷满。
    void noteUnmappedReportMember(const QString &reference, const QString &reason);
    void rebuildTreeRows() const;
    void startOnlineDiscovery();
    void requestNextDomain();
    void finishOnlineDiscovery();
    void appendDiscoveredPoints(const QString &domain, const QStringList &names);
    void reconcileOnlineModel();
    void startNextRead();
    void finishReadQueue();
    void clearReadQueue();
    bool readVisiblePointsInternal(bool automatic);
    /// 入队一个读取并统计本轮结果；队列由空转为非空时开始新一轮统计。
    void queueRead(const QString &domain, const QString &item);
    void appendEvent(const QString &categoryKey, const QString &categoryLabel,
                     const QString &summary, const QString &severity = QStringLiteral("info"),
                     const QString &detail = {}, const QString &correlationId = {});
    void appendFrame(const QByteArray &raw, bool sent);
    // 通信日志的会话与操作关联：会话按关联尝试计数，操作编号用于事件与报文互相定位。
    QString nextCorrelationId(const QString &kind);
    void beginReadBatch(int requestCount);
    void finishReadBatch();
    void flushReportWindows();
    void persistConfiguration();
    void loadReportPreferences();
    void persistReportPreferences();
    void disableAutoRefreshForReport();
    void startNextReportOperation();
    bool startReportOperations(const QList<QPair<QString, QString>> &reports, bool enabled,
                               bool restore = false);
    void setError(const QString &message, const QString &correlationId = {});
    void setError(const PowerComm::Error &error, const QString &message = {});
    void setStatus(const QString &message);
    /// 写出 CSV：统一 BOM、逗号转义与错误上报，成功时用 successText 更新状态栏。
    bool writeCsv(const QUrl &fileUrl, const QVector<QStringList> &rows,
                  const QString &successText);
    static QString csvField(const QString &text);
    void clearControlState();
    /// 遥控受理后读取同一数据对象的 stVal，作为操作结果的第一手反馈。
    void requestControlStatusRead(const QString &domain, const QString &object);
    bool submitControl(const QString &domain, const QString &object,
                       PowerComm::Iec61850::Iec61850Client::ControlAction action,
                       const PowerComm::Iec61850::Iec61850Client::ControlCommand &command,
                       PowerComm::Iec61850::Iec61850Client::SelectMode selectMode,
                       bool operateAfterSelect);
    ControlPlan planControl(int visibleRow, bool value, int valueKindOverride) const;
    bool controlRequiresSelection(const QString &domain, const QString &object) const;
    PowerComm::Iec61850::Iec61850Client::SelectMode controlSelectMode(
        const QString &domain, const QString &object) const;
    const Iec61850PointRow *visiblePoint(int visibleRow, int *sourceRow = nullptr) const;
    /// 报告列表（过滤后）的可见行下标 → 报告行；报告订阅与 GI 都以此定位目标。
    const Iec61850ClientReportRow *visibleReport(int visibleRow) const;
    static QVariant parsedValue(const QString &text, const QString &basicType,
                                bool *ok, QString *error);

    enum BusyFlag {
        BusyLoading = 0x1,
        BusyDiscovering = 0x2,
        BusyCommandPending = 0x4,
    };
    bool hasBusyFlag(quint8 flag) const { return (m_busyFlags & flag) != 0; }
    void setBusyFlag(quint8 flag) { m_busyFlags |= flag; }
    void clearBusyFlag(quint8 flag) { m_busyFlags &= ~flag; }

    QFutureWatcher<LoadResult> m_loadWatcher;
    quint8 m_busyFlags = 0;
    bool m_wasAssociated = false;
    QString m_filePath;
    PowerComm::Data::SclModel m_document;
    // 只缓存最近两份未包含运行值的工程点表，避免来回切换时重复展开和排序。
    QHash<QPair<int, QString>, QVector<Iec61850PointRow>> m_engineeringPointCache;
    QList<QPair<int, QString>> m_engineeringPointCacheOrder;
    QHash<QString, QString> m_iedAddresses;
    int m_selectedIed = -1;
    int m_category = Iec61850PointRow::TeleSignal;
    Iec61850IedModel m_ieds;
    Iec61850IedFilterModel m_iedFilter;
    Iec61850PointModel m_points;
    Iec61850PointFilterModel m_pointFilter;
    Iec61850ClientReportModel m_reports;
    Iec61850ClientReportFilterModel m_reportFilter;
    struct ReportOperation {
        QString domain;
        QString reference;
        bool enabled = false;
    };
    QQueue<ReportOperation> m_reportOperations;
    ReportOperation m_activeReportOperation;
    bool m_reportOperationsActive = false;
    bool m_reportRestoreInitialRead = false;
    int m_reportOperationsSucceeded = 0;
    int m_reportOperationsFailed = 0;
    bool m_autoRestoreReports = false;
    QString m_reportPreferencesGroup;
    QStringList m_savedReportReferences;
    std::unique_ptr<PowerCommTools::Iec61850::ReportMemberResolver> m_reportResolver;
    QSet<QString> m_unmappedReportMembers;
    PowerComm::Iec61850::Iec61850Client m_client;
    CommunicationLogController m_log;
    QTimer m_refreshTimer;
    QTimer m_controlSelectionTimer;
    bool m_autoRefresh = false;
    bool m_autoRefreshSuspended = false;
    bool m_automaticRead = false;
    int m_cancelledAutomaticReads = 0;
    int m_refreshOffset = 0;
    // 本轮读取（含单点读取与写后回读）的成功/失败统计，用于结束语与状态栏。
    int m_readRunTotal = 0;
    int m_readRunFailed = 0;
    QString m_readRunFailureText;
    QDateTime m_lastReceivedAt;
    bool m_onlineDiscoveryComplete = false;
    bool m_modelMatchesRemote = false;
    quint64 m_controlContextRevision = 0;
    QStringList m_pendingDomains;
    QString m_activeDomain;
    QHash<QString, QStringList> m_onlineVariables;
    QVector<Iec61850PointRow> m_discoveredPoints;
    /// 一次读取请求：仅追加工程模型明确给出的品质与时标引用。
    struct ReadRequest {
        QString domain;
        QString item;
        QString qualityItem;
        QString timeItem;
    };
    QQueue<ReadRequest> m_readQueue;
    QString m_activeReadReference;
    // 一个 IED 的 SCL AccessPoint 与服务地址；一次 MMS 关联只对应其中一个访问点。
    struct IedAccessPoint {
        QString accessPoint;
        QString address;
        QString networkLeg;
    };
    QHash<QString, QVector<IedAccessPoint>> m_iedAccessPoints;
    int m_accessPointIndex = 0;
    // 点表只展开当前选择的 AccessPoint，避免把其它访问点的逻辑设备当成同一台装置。
    QString m_accessPointFilter;
    void updateAccessPointSelection(int index);
    QString accessPointAddress(const QString &iedName, int index) const;
    /// 选择变化后把地址输入值同步为 SCL 地址（无 SCL 地址时回退到最近一次连接/配置值）。
    void syncAddressTextFromSelection();
    quint64 m_logSession = 0;
    quint64 m_correlationSequence = 0;
    QString m_associationCorrelationId;
    QString m_activeCorrelationId;
    int m_readBatchTotal = 0;
    int m_readBatchFailed = 0;
    struct ReportWindow {
        QString dataset;
        QString correlationId;
        quint64 reports = 0;
        quint64 items = 0;
        quint32 lastSequenceNumber = 0;
        bool bufferOverflow = false;
    };
    QHash<QString, ReportWindow> m_reportWindows;
    QTimer m_reportFlushTimer;
    QString m_connectedAddress;
    // 用户配置经统一 Settings Service 持久化：最后一次使用的地址、端口和出口网卡。
    QString m_lastAddress;
    // 页面地址输入框的实际值：用户可改，切换 IED/访问点时按 SCL 地址重置。
    QString m_addressText;
    QString m_localAddress;
    QString m_portText = QStringLiteral("102");
    QStringList m_localAddressOptions;
    int m_connectedPort = 102;
    quint8 m_controlNumber = 0;
    QHash<QString, SelectedControl> m_selectedControls;
    PendingControl m_pendingControl;
    /// 遥控后状态点回读的目标（"域/对象"），用于把结束语归到这次控制上。
    QString m_controlStatusContext;
    QString m_writeReadbackReference;
    QVariant m_writeReadbackExpected;
    QString m_writeReadbackResult;
    QString m_statusText;
    QString m_errorText;
    QString m_modelMismatchDetail;
    Iec61850ReportEntryModel m_reportEntries;
    mutable QVariantList m_iedTreeRows;
    mutable QVariantList m_modelTreeRows;
    mutable bool m_treeRowsDirty = true;
};
