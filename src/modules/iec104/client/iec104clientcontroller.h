#pragma once

#include "iec104datamodel.h"
#include "iec104eventmodel.h"
#include "communicationlogcontroller.h"
#include "iec104pointimporter.h"
#include "iec104triage.h"
#include "iec104settings.h"

#include <powercomm/iec104/iec104client.h>

#include <QAbstractItemModel>
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <utility>

class Iec104ClientController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(QString importMessage READ importMessage NOTIFY importChanged)
    Q_PROPERTY(QString pointTableName READ pointTableName NOTIFY importChanged)
    Q_PROPERTY(bool examplePointTable READ examplePointTable NOTIFY importChanged)
    Q_PROPERTY(bool exampleNeedsConfirmation READ exampleNeedsConfirmation NOTIFY exampleNeedsConfirmationChanged)
    /// 上次导入点表所在目录；为空表示没有历史，选择文件时由系统对话框决定起点。
    Q_PROPERTY(QUrl pointTableFolder READ pointTableFolder NOTIFY importChanged)

    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
    Q_PROPERTY(bool connected READ connected NOTIFY connectionStateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectionStateChanged)
    Q_PROPERTY(bool retryPending READ retryPending NOTIFY connectionStateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY connectionStateChanged)
    Q_PROPERTY(QString connectionSummary READ connectionSummary NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString connectionSummaryDetail READ connectionSummaryDetail NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString emptyFrameHint READ emptyFrameHint NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString onlineTimeText READ onlineTimeText NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(QString dataRateText READ dataRateText NOTIFY statisticsChanged)
    Q_PROPERTY(int totalDataCount READ totalDataCount NOTIFY dataCountChanged)
    Q_PROPERTY(int receivedDataCount READ receivedDataCount NOTIFY dataCountChanged)
    Q_PROPERTY(int visibleDataCount READ visibleDataCount NOTIFY dataCountChanged)
    /// 当前选中四遥页签的已接收点数：数据区标题按页签显示。
    Q_PROPERTY(int activeTabReceivedCount READ activeTabReceivedCount NOTIFY dataCountChanged)
    /// 六个数据页签（遥信/遥测/遥控/遥调/遥脉/变位SOE）的可用状态：
    /// 点表中没有该类定义且没有对应数据时置灰。
    Q_PROPERTY(QVariantList tabAvailability READ tabAvailability NOTIFY dataCountChanged)
    Q_PROPERTY(int pointDefinitionCount READ pointDefinitionCount NOTIFY dataCountChanged)
    /// 实时数据表是否在“类型/质量”列显示协议详情浮层。关闭只影响提示，不影响数据。
    Q_PROPERTY(bool dataToolTips READ dataToolTips NOTIFY dataToolTipsChanged)
    /// 快速排查：本次会话的自动判定结论（场景键、五步状态、原因、建议）。
    Q_PROPERTY(QVariantMap triage READ triage NOTIFY triageChanged)
    Q_PROPERTY(QString triageSceneKey READ triageSceneKey NOTIFY triageChanged)
    /// 排查结论文本背后的可核对数据：总召点数对比、缺失清单、质量位分布。
    /// 数值由总召窗口结算，界面只呈现，不重新统计。
    Q_PROPERTY(QVariantMap triageDetails READ triageDetails NOTIFY triageChanged)
    /// 结论对应的证据入口（目前是总召相关的关联报文）。
    Q_PROPERTY(QVariantList triageEvidence READ triageEvidence NOTIFY triageChanged)
    Q_PROPERTY(QVariantList triageCommandEvidence READ triageCommandEvidence NOTIFY triageCommandEvidenceChanged)
    Q_PROPERTY(QAbstractItemModel *realTimeDataModel READ realTimeDataModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *eventHistoryModel READ eventHistoryModel CONSTANT)
    Q_PROPERTY(int eventHistoryCount READ eventHistoryCount NOTIFY eventHistoryChanged)
    Q_PROPERTY(int visibleEventHistoryCount READ visibleEventHistoryCount NOTIFY eventHistoryChanged)
    Q_PROPERTY(quint64 droppedEventHistoryCount READ droppedEventHistoryCount NOTIFY eventHistoryChanged)
    Q_PROPERTY(bool eventSpontaneousOnly READ eventSpontaneousOnly WRITE setEventSpontaneousOnly NOTIFY eventHistoryChanged)
    Q_PROPERTY(QString eventSearchText READ eventSearchText WRITE setEventSearchText NOTIFY eventHistoryChanged)
    Q_PROPERTY(bool eventExporting READ eventExporting NOTIFY eventExportChanged)
    Q_PROPERTY(QString eventExportMessage READ eventExportMessage NOTIFY eventExportChanged)
    Q_PROPERTY(QString serverAddress READ serverAddress NOTIFY configurationChanged)
    Q_PROPERTY(int serverPort READ serverPort NOTIFY configurationChanged)
    Q_PROPERTY(QString localAddress READ localAddress NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddress READ commonAddress NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddressSize READ commonAddressSize NOTIFY configurationChanged)
    Q_PROPERTY(bool autoReconnect READ autoReconnect NOTIFY configurationChanged)
    Q_PROPERTY(int reconnectIntervalMs READ reconnectIntervalMs NOTIFY configurationChanged)
    Q_PROPERTY(QString typeFilter READ typeFilter WRITE setTypeFilter
                   NOTIFY typeFilterChanged)
    Q_PROPERTY(bool commandBusy READ commandBusy NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandSelected READ commandSelected NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandSucceeded READ commandSucceeded NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandFailed READ commandFailed NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandStateText READ commandStateText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandResultText READ commandResultText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandCorrelationId READ commandCorrelationId NOTIFY commandStateChanged)
    Q_PROPERTY(int commandIoa READ commandIoa NOTIFY commandStateChanged)
    Q_PROPERTY(int commandPointType READ commandPointType NOTIFY commandStateChanged)
    Q_PROPERTY(int commandTypeId READ commandTypeId NOTIFY commandStateChanged)

public:
    enum CommandStage {
        CommandIdle,
        CommandWaitingSelect,
        CommandSelected,
        CommandWaitingExecute,
        CommandWaitingCancel,
        CommandSucceeded,
        CommandFailed
    };
    Q_ENUM(CommandStage)

    bool importing() const { return m_importer.loading(); }
    QString importMessage() const { return m_importMessage; }
    QString pointTableName() const { return m_pointTableName; }
    bool examplePointTable() const;
    bool exampleNeedsConfirmation() const;
    QUrl pointTableFolder() const;
    Q_INVOKABLE bool importPointTable(
        const QUrl &url, const QString &encoding = QStringLiteral("UTF-8"));
    Q_INVOKABLE bool generatePointTable(int statusCount, int measurementCount, int counterCount);
    Q_INVOKABLE bool loadExamplePointTable();
    Q_INVOKABLE bool clearPointTable();
    Q_INVOKABLE bool saveExamplePointTable(const QUrl &url);
    explicit Iec104ClientController(QObject *parent = nullptr);
    // Managed connections never read or overwrite the legacy single-client settings.
    Iec104ClientController(const Iec104Shared::ClientConnectionSettings &settings,
                           QObject *parent);
    Iec104Shared::ClientConnectionSettings connectionSettings() const;
    void setEndpointValidator(std::function<QString(const QString &, int, int)> validate)
    { m_validateEndpoint = std::move(validate); }
    void setSettingsWriter(std::function<bool()> writer) { m_settingsWriter = std::move(writer); }
    /// 连接列表中的稳定身份：用于日志组标识和诊断包清单区分不同连接。
    /// 未托管的单连接保持旧格式，不影响既有日志与测试契约。
    void setConnectionIdentity(const QString &id, const QString &name);

    CommunicationLogController *logController() { return &m_log; }
    bool connected() const;
    bool connecting() const;
    bool retryPending() const { return m_retryPending; }
    QString stateText() const;
    QString connectionSummary() const;
    QString connectionSummaryDetail() const;
    QString emptyFrameHint() const;
    QString errorText() const;
    QString onlineTimeText() const;
    quint32 receiveCount() const;
    quint32 sendCount() const;
    QString dataRateText() const;
    int totalDataCount() const;
    int receivedDataCount() const;
    int visibleDataCount() const;
    int activeTabReceivedCount() const;
    QVariantList tabAvailability() const;
    int pointDefinitionCount() const;
    bool dataToolTips() const { return m_dataToolTips; }
    /// 切换悬浮说明并立即持久化；只影响界面提示。
    Q_INVOKABLE void setDataToolTips(bool enabled);
    Iec104Triage::Input triageInput() const;
    QVariantMap triage() const;
    QString triageSceneKey() const;
    QVariantMap triageDetails() const;
    QVariantList triageEvidence() const;
    QVariantList triageCommandEvidence() const;
    Q_INVOKABLE bool locateTriageCommandEvidence(int index);
    /// 把第 index 条证据定位到原始日志（切到报文页签并选中关联帧）；失败返回 false。
    Q_INVOKABLE bool locateTriageEvidence(int index);
    /// 复制总召缺失点清单（每行 "IOA 名称"）；无缺失时返回 false。
    Q_INVOKABLE bool copyTriageMissingList();
    /// 手动查看指定场景：按该场景规则重算，明确返回成立 / 不成立 / 证据不足。
    Q_INVOKABLE QVariantMap triageScene(const QString &sceneKey) const;
    /// 可供下拉展示的场景清单（sceneKey + title）。
    Q_INVOKABLE QVariantList triageScenes() const;
    QAbstractItemModel *realTimeDataModel();
    QAbstractItemModel *eventHistoryModel() { return &m_eventFilterModel; }
    int eventHistoryCount() const { return m_eventModel.rowCount(); }
    int visibleEventHistoryCount() const { return m_eventFilterModel.rowCount(); }
    quint64 droppedEventHistoryCount() const { return m_eventModel.droppedCount(); }
    bool eventSpontaneousOnly() const { return m_eventSpontaneousOnly; }
    void setEventSpontaneousOnly(bool enabled);
    QString eventSearchText() const { return m_eventSearchText; }
    void setEventSearchText(const QString &text);
    bool eventExporting() const { return m_eventExporting; }
    QString eventExportMessage() const { return m_eventExportMessage; }
    Q_INVOKABLE void clearEventHistory();
    Q_INVOKABLE bool exportEventHistory(const QUrl &url);

    QString serverAddress() const;
    int serverPort() const;
    QString localAddress() const;
    int commonAddress() const;
    int commonAddressSize() const { return m_commonAddressSize; }
    bool autoReconnect() const { return m_autoReconnect; }
    int reconnectIntervalMs() const { return m_reconnectIntervalMs; }

    QString typeFilter() const;
    void setTypeFilter(const QString &type);
    Q_INVOKABLE void setDataColumnFilter(int column, const QString &text);
    Q_INVOKABLE QString dataColumnFilter(int column) const { return m_filterModel.columnFilter(column); }
    /// 实时数据类别过滤键，页面页签按索引取值。
    Q_INVOKABLE QStringList pointKindKeys() const;

    bool commandBusy() const;
    bool commandSelected() const { return m_commandStage == CommandSelected; }
    bool commandSucceeded() const { return m_commandStage == CommandSucceeded; }
    bool commandFailed() const { return m_commandStage == CommandFailed; }
    QString commandStateText() const;
    QString commandResultText() const;
    QString commandCorrelationId() const { return m_commandCorrelationId; }
    int commandIoa() const { return m_commandIoa; }
    int commandPointType() const { return m_commandPointType; }
    int commandTypeId() const { return m_commandTypeId; }
    Q_INVOKABLE bool prepareCommand(int ioa, int pointType);
    Q_INVOKABLE bool sendRemoteSelect(bool close);
    Q_INVOKABLE bool sendRemoteExecute(bool close);
    Q_INVOKABLE bool sendSetpointSelect(double value);
    Q_INVOKABLE bool sendSetpointExecute(double value);
    Q_INVOKABLE bool sendTypedSelect(int typeId, double value);
    Q_INVOKABLE bool sendTypedExecute(int typeId, double value, bool direct);
    Q_INVOKABLE bool cancelCommand();
    Q_INVOKABLE bool resetCommand();

    Q_INVOKABLE bool connectToServer(const QString &serverAddress, int serverPort);
    Q_INVOKABLE void disconnectFromServer();
    Q_INVOKABLE bool saveConfiguration(const QString &serverAddress, int serverPort);
    /// 只更新内存中的目标端点（含取消进行中的重连），不写配置。
    /// 连接列表编辑需要把名称和端点作为一次整组保存，避免半更新。
    bool applyServerEndpoint(const QString &serverAddress, int serverPort, bool validateEndpoint = true);
    /// 连接高级选项：公共地址及长度、本端绑定 IP、断线自动重连开关与间隔。
    /// 仅允许空闲时修改，校验成功后立即写入配置，供下次启动复用；
    /// 返回空串表示成功，否则返回可在弹窗内展示的错误。
    Q_INVOKABLE QString applyConnectionOptions(int commonAddress,
                                               const QString &localAddress,
                                               bool autoReconnect,
                                               int reconnectIntervalMs,
                                               int commonAddressSize = 2);
    /// 只改公共地址与本端绑定 IP 的兼容入口，自动重连参数保持当前值。
    Q_INVOKABLE QString applyAdvancedSettings(int commonAddress,
                                              const QString &localAddress);
    /// 发送总召（C_IC_NA_1）：未连接或本地未提交时返回 false 并给出提示，
    /// 提交成功后的最终结果由 generalInterrogationFinished 汇报。
    Q_INVOKABLE bool requestGeneralInterrogation();
    /// 发送链路测试帧（TESTFR_ACT）：未连接时返回 false 并给出提示。
    Q_INVOKABLE bool sendTestFrame();
    Q_INVOKABLE void clearData();
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    /// 命中的品质位名称（“、”连接），供点详情弹窗展示质量位明细；
    /// 无已知位时返回空串，由界面决定“无/未知”文案。
    Q_INVOKABLE QString qualityFlagText(int quality) const;
    /// 累计量的 BCR 序号及 CY/CA/IV 与普通 QDS 分开解释。
    Q_INVOKABLE QString counterQualityFlagText(int quality) const;

signals:
    void importChanged();
    /// 一次导入结束（含自动恢复）：true 表示点表已替换。
    /// 界面据此在成功时关闭导入对话框，失败时保留对话框就地显示原因。
    void importFinished(bool success);
    void importEncodingWarning(const QString &message);
    void exampleNeedsConfirmationChanged();
    void examplePointTableSaved(bool success, const QString &message);
    /// 总召成功结束（失败仍走 errorText）：界面据此给出可见完成提示，
    /// 避免结果只落在通信日志里。
    void generalInterrogationCompleted(int receivedCount);
    void connectionStateChanged();
    void connectionSummaryChanged();
    void errorTextChanged();
    void statisticsChanged();
    void dataCountChanged();
    void dataToolTipsChanged();
    /// 排查结论变化（连接阶段、总召结果或数据到达）。
    void triageChanged();
    void triageCommandEvidenceChanged();
    void configurationChanged();
    void typeFilterChanged();
    void dataArrived();
    void dataAutoScrollRequested(const QPersistentModelIndex &index);
    void eventHistoryChanged();
    void eventExportChanged();
    void commandStateChanged();
    void commandAutoDismissRequested();

private:
    Iec104ClientController(QObject *parent,
                           const Iec104Shared::ClientConnectionSettings *settings);
    bool m_managedSettings = false;
    std::function<bool()> m_settingsWriter;
    std::function<QString(const QString &, int, int)> m_validateEndpoint;
    Iec104PointImporter m_importer;
    QString m_importMessage;
    QString m_pointTableName;
    QString m_pendingPointTablePath;
    // 配置里记录的上次成功导入点表路径；导入成功后与配置同步更新。
    QString m_savedPointTablePath;
    // 当前这次导入来自上次配置的自动恢复：失败只提示，不写错误事件。
    bool m_restoringPointTable = false;
    void setErrorText(const QString &error, bool sessionScoped = true);
    void updateErrorText(const QString &error);
    quint64 submitGeneralInterrogation();
    void setRetryPending(bool pending);
    void loadConfiguration(const Iec104Shared::ClientConnectionSettings &settings);
    /// 显示设置：实时数据表的协议详情浮层开关。
    void loadDisplaySettings();
    /// 把当前内存中的完整连接配置写回设置；成功返回 true。
    bool persistClientSettings();
    bool canReplacePointTableOffline() const;
    /// 启动后异步恢复上次成功导入的点表；文件缺失或解析失败只提示，不产生错误事件。
    void restoreLastPointTable();
    void logEvent(const QString &summary, const QString &severity,
                  const QString &categoryKey, const QString &categoryLabel,
                  bool sessionScoped = true,
                  const QString &correlationId = {},
                  const PowerComm::Error *error = nullptr);
    void logFrame(const PowerComm::Iec104::FrameObservation &frame);
    void appendConnectionMetadata(QVariantMap &metadata) const;
    /// 日志中的连接组标识：托管连接带稳定 id，未托管连接沿用单连接格式。
    QString sessionGroupId() const;
    /// 日志面板标题与诊断包清单中的来源名称：托管连接追加连接名。
    void updateLogDisplayName();
    enum CommandResultKind {
        ResultNone,
        RemoteSelectSent,
        RemoteExecuteSent,
        SetpointSelectSent,
        SetpointExecuteSent,
        CancelSent,
        SelectConfirmed,
        ExecuteConfirmed,
        CancelConfirmed,
        FailureResult
    };
    enum CommandFailureKind {
        FailureNone,
        FailureDisconnectedBeforeSend,
        FailureChannelBusy,
        FailureNegativeOrTimeout,
        FailureSelectionInvalidated,
        FailureExternal
    };
    bool beginCommandStep(CommandStage waitingStage, CommandResultKind resultKind,
                           const std::function<bool()> &sender);
    bool validateTypedCommand(int typeId, double value);
    void finishCommand(bool ok, const QString &description);
    void setCommandFailure(CommandFailureKind failure, const QString &detail = {});
    void setTriageCommandCorrelation(const QString &correlation);
    void invalidateCommandOnDisconnect();
    static QString formatDuration(qint64 seconds);

    PowerComm::Iec104::Iec104Client m_client;
    // 连接列表托管的稳定 id 与显示名；空表示未托管（单连接兼容/测试）。
    QString m_connectionId;
    QString m_connectionName;
    Iec104DataModel m_dataModel;
    Iec104DataFilterModel m_filterModel;
    Iec104EventModel m_eventModel;
    Iec104EventFilterModel m_eventFilterModel;
    QFutureWatcher<QString> m_eventExportWatcher;
    bool m_eventSpontaneousOnly = false;
    QString m_eventSearchText;
    bool m_eventExporting = false;
    int m_eventExportedRows = 0;
    QString m_eventExportMessage;
    QTimer m_statisticsTimer;
    CommunicationLogController m_log;
    quint64 m_logSession = 0;
    // Core 的连接代次与产品日志会话编号是独立命名空间。
    quint64 m_coreSession = 0;
    quint64 m_lastCoreSession = 0;
    quint64 m_connectionGroup = 0;
    quint64 m_connectionAttempt = 0;
    QString m_logRemoteEndpoint;
    QString m_logLocalEndpoint;
    bool m_linkConfirmed = false;
    bool m_interrogationPending = false;
    bool m_interrogationCompleted = false;
    bool m_interrogationFailed = false;
    QString m_interrogationError;
    QString m_connectionError;
    QHash<quint64, CommunicationEventRecord> m_interrogationLogContexts;
    QString m_errorText;
    QString m_serverAddress = QStringLiteral("192.168.1.100");
    int m_serverPort = 2404;
    QString m_localAddress;
    int m_commonAddress = 1;
    int m_commonAddressSize = 2;
    bool m_autoReconnect = true;
    int m_reconnectIntervalMs = 5000;
    bool m_dataToolTips = true;
    // --- 快速排查所需的会话事实（只记录，不做判定；判定逻辑在 Iec104Triage）---
    QElapsedTimer m_attemptTimer;
    /// 本次连接尝试收到的帧数。Core 在通知失败状态前会清零 rxCount。
    quint32 m_attemptFrames = 0;
    bool m_attemptFailed = false;
    qint64 m_attemptDurationMs = -1;
    int m_disconnectCount = 0;
    /// 本次会话收到过业务数据的 IOA：排查要说"本次会话收到多少点"，
    /// 不能拿实时数据表（跨会话保留）的行数冒充。
    QSet<quint32> m_sessionIoas;
    QDateTime m_lastDataAtUtc;
    QDateTime m_interrogationStartedAtUtc;
    bool m_interrogationTimedOut = false;
    quint64 m_triageInterrogationRequest = 0;
    Iec104Triage::InterrogationConfirmation m_interrogationConfirmation =
        Iec104Triage::InterrogationConfirmation::Unknown;
    /// 最近一次总召请求的关联号：排查结论据此定位"请求及应答"那组报文。
    QString m_lastInterrogationCorrelationId;
    // --- 总召窗口统计（完整性 / 质量位）---
    QVector<Iec104PointDefinition> m_giExpectedDefinitions;
    QSet<quint64> m_giPoints;
    QSet<quint64> m_giSpontaneousPoints;
    quint16 m_giCommonAddress = 0;
    bool m_giBroadcast = false;
    int m_giValidQuality = 0;
    int m_giInvalidQuality = 0;
    int m_giDefinedPoints = 0;
    int m_giMissingPoints = 0;
    QStringList m_giMissingExamples;
    // --- 自发上送观察窗与时标新鲜度 ---
    QDateTime m_giCompletedAtUtc;
    int m_spontaneousSinceGi = 0;
    QDateTime m_lastDeviceTimestamp;
    bool m_timestampFromDevice = false;
    void resetInterrogationWindow();
    void finishInterrogationWindow();
    QVariantMap triageToMap(const Iec104Triage::Verdict &verdict) const;
    /// 只在判定内容真正变化时发 triageChanged：1 秒节拍会持续触发重算，
    /// 无条件重发会让界面每秒销毁重建全部结论委托。
    void refreshTriage();
    QVariantMap m_publishedTriage;
    QVariantMap m_publishedTriageDetails;
    QString m_typeFilter;
    bool applyConfiguration(const QString &serverAddress, int serverPort,
                            QString *error, bool validateEndpoint = true);
    bool m_manualDisconnectRequested = false;
    bool m_retryPending = false;
    quint64 m_bytesSinceLastTick = 0;
    quint64 m_bitsPerSecond = 0;
    CommandStage m_commandStage = CommandIdle;
    int m_commandIoa = 0;
    int m_commandPointType = 0;
    int m_commandTypeId = 0;
    double m_commandValue = 0;
    bool m_commandCloseValue = false;
    float m_commandSetpointValue = 0.0f;
    bool m_commandCancelStep = false;
    CommandResultKind m_commandResultKind = ResultNone;
    CommandFailureKind m_commandFailureKind = FailureNone;
    QString m_commandFailureDetail;
    QString m_commandCorrelationId;
    /// 排查用事实：最近一次命令失败且尚无后续命令动作；新命令提交或新会话时清除。
    bool m_lastCommandFailed = false;
    QString m_lastCommandFailure;
    QString m_triageCommandCorrelationId;
    quint64 m_commandSession = 0;
    QString m_commandOperationId;
    quint64 m_commandRequestId = 0;
    quint64 m_commandSequence = 0;
};
