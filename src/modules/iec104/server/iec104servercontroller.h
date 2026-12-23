#pragma once

#include "iec104servermodels.h"
#include "iec104conformancematrix.h"
#include "communicationlogcontroller.h"
#include "iec104pointimporter.h"
#include "iec104servertriage.h"
#include "iec104serversimulation.h"
#include <powercomm/iec104/iec104server.h>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <functional>
#include <utility>

class Iec104ServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(QString importMessage READ importMessage NOTIFY importChanged)
    Q_PROPERTY(QString pointTableName READ pointTableName NOTIFY importChanged)
    Q_PROPERTY(bool examplePointTable READ examplePointTable NOTIFY importChanged)
    /// 上次导入点表所在目录；为空表示没有历史，选择文件时由系统对话框决定起点。
    Q_PROPERTY(QUrl pointTableFolder READ pointTableFolder NOTIFY importChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY pointsChanged)
    Q_PROPERTY(bool simulationActive READ simulationActive NOTIFY simulationChanged)
    Q_PROPERTY(int simulationState READ simulationState NOTIFY simulationChanged)
    Q_PROPERTY(QString simulationStatus READ simulationStatus NOTIFY simulationChanged)
    Q_PROPERTY(QVariantMap simulationOptions READ simulationOptions NOTIFY simulationChanged)
    Q_PROPERTY(int cachedTestEventCount READ cachedTestEventCount NOTIFY cachedTestEventsChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(QString connectionSummary READ connectionSummary NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString connectionSummaryDetail READ connectionSummaryDetail NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString emptyFrameHint READ emptyFrameHint NOTIFY connectionSummaryChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    /// 快速排查：服务端五步判定（监听 → 会话 → 数据传输 → 点表 → 上送）。
    Q_PROPERTY(QVariantMap triage READ triage NOTIFY triageChanged)
    Q_PROPERTY(QString triageSceneKey READ triageSceneKey NOTIFY triageChanged)
    Q_PROPERTY(QVariantMap triageDetails READ triageDetails NOTIFY triageChanged)
    Q_PROPERTY(QVariantList triageEvidence READ triageEvidence NOTIFY triageChanged)
    Q_PROPERTY(QString listenAddress READ listenAddress NOTIFY configurationChanged)
    Q_PROPERTY(int listenPort READ listenPort NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddress READ commonAddress NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddressSize READ commonAddressSize NOTIFY configurationChanged)
    Q_PROPERTY(bool soeEnabled READ soeEnabled NOTIFY configurationChanged)
    Q_PROPERTY(int maximumClients READ maximumClients NOTIFY configurationChanged)
    Q_PROPERTY(bool automaticInterrogation READ automaticInterrogation WRITE setAutomaticInterrogation NOTIFY configurationChanged)
    Q_PROPERTY(bool clockSyncResponse READ clockSyncResponse WRITE setClockSyncResponse NOTIFY configurationChanged)
    Q_PROPERTY(int clientCount READ clientCount NOTIFY sessionsChanged)
    Q_PROPERTY(int activeClientCount READ activeClientCount NOTIFY sessionsChanged)
    Q_PROPERTY(QVariantList sendTargets READ sendTargets NOTIFY sessionsChanged)
    Q_PROPERTY(QString sendTargetKey READ sendTargetKey WRITE setSendTargetKey NOTIFY sendTargetKeyChanged)
    Q_PROPERTY(QAbstractItemModel *sessionModel READ sessionModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *pointModel READ pointModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *feedbackPointModel READ feedbackPointModel CONSTANT)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY pointsChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY pointsChanged)
    /// 当前四遥筛选类别（0 = 全部，1..4 = 遥信/遥测/遥控/遥调）。
    Q_PROPERTY(int pointFilterType READ pointFilterType NOTIFY pointsChanged)
    /// 四个数据页签的可用状态：点表中没有该类点时置灰。
    Q_PROPERTY(QVariantList tabAvailability READ tabAvailability NOTIFY pointsChanged)
    Q_PROPERTY(bool testSubmission READ testSubmission WRITE setTestSubmission NOTIFY submissionOptionsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
    Q_PROPERTY(Iec104ConformanceMatrix *conformanceMatrix READ conformanceMatrix CONSTANT)
    Q_PROPERTY(bool commandVisible READ commandVisible NOTIFY commandStateChanged)
    Q_PROPERTY(int commandIoa READ commandIoa NOTIFY commandStateChanged)
    Q_PROPERTY(int commandTypeId READ commandTypeId NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandTypeText READ commandTypeText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandPointName READ commandPointName NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandDescription READ commandDescription NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandStateText READ commandStateText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandCorrelationId READ commandCorrelationId NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandSessionKey READ commandSessionKey NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandEndpoint READ commandEndpoint NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandApplied READ commandApplied NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandRejected READ commandRejected NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandKnown READ commandKnown NOTIFY commandStateChanged)
    Q_PROPERTY(bool conformanceFeedbackConfigured READ conformanceFeedbackConfigured NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(bool conformanceFeedbackSubmitted READ conformanceFeedbackSubmitted NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(int conformanceFeedbackIoa READ conformanceFeedbackIoa NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(int conformanceFeedbackTypeId READ conformanceFeedbackTypeId NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(double conformanceFeedbackValue READ conformanceFeedbackValue NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(int conformanceFeedbackQuality READ conformanceFeedbackQuality NOTIFY conformanceFeedbackChanged)
    Q_PROPERTY(QString conformanceFeedbackUpdatedAt READ conformanceFeedbackUpdatedAt NOTIFY conformanceFeedbackChanged)
public:
    bool importing() const { return m_importer.loading() || m_importApplying; }
    QString importMessage() const { return m_importMessage; }
    QString pointTableName() const { return m_pointTableName; }
    bool examplePointTable() const;
    QUrl pointTableFolder() const;
    Q_INVOKABLE bool importPointTable(
        const QUrl &url, const QString &encoding = QStringLiteral("UTF-8"));
    Q_INVOKABLE bool generatePointTable(int statusCount, int measurementCount, int counterCount);
    Q_INVOKABLE bool loadExamplePointTable();
    Q_INVOKABLE bool clearPointTable();
    Q_INVOKABLE bool saveExamplePointTable(const QUrl &url);
    explicit Iec104ServerController(QObject *parent = nullptr);
    Iec104ServerController(const QString &instanceId, QObject *parent);
    void setPortValidator(std::function<QString(int)> validator)
    { m_validatePort = std::move(validator); }
    void setInstanceName(const QString &name);
    /// 仅给新站复制配置。重新导入点表，不沿用源站的运行状态或点值。
    bool copySettingsFrom(const Iec104ServerController &source, int port);
    bool simulationActive() const { return m_simulation.active(); }
    int simulationState() const { return int(m_simulation.state()); }
    QString simulationStatus() const;
    QVariantMap simulationOptions() const { return m_simulationOptions.toMap(); }
    Q_INVOKABLE bool saveSimulationOptions(const QVariantMap &options);
    Q_INVOKABLE bool startSimulation(const QVariantMap &options);
    Q_INVOKABLE void stopSimulation();
    bool running() const { return m_phase == Listening; }
    bool busy() const { return m_phase == Starting || m_phase == Stopping; }
    bool sending() const
    {
        return !m_pendingSubmissions.isEmpty() || !m_pendingAssignments.isEmpty();
    }
    QString stateText() const;
    QString connectionSummary() const;
    QString connectionSummaryDetail() const;
    QString emptyFrameHint() const;
    QString errorText() const { return m_error; }
    QString statusText() const { return m_status; }
    Iec104ServerTriage::Input triageInput() const;
    QVariantMap triage() const;
    QString triageSceneKey() const;
    Q_INVOKABLE QVariantMap triageScene(const QString &sceneKey) const;
    Q_INVOKABLE QVariantList triageScenes() const;
    /// 服务端暂无“点表缺失清单”（子站点表由本地维护，不涉及对端比对）。
    QVariantMap triageDetails() const { return {}; }
    /// 服务端暂无关联号级证据入口；保留同名接口，界面可共用一套排查视图。
    QVariantList triageEvidence() const { return {}; }
    Q_INVOKABLE bool locateTriageEvidence(int) { return false; }
    Q_INVOKABLE bool copyTriageMissingList() { return false; }
    QString listenAddress() const { return m_address; }
    int listenPort() const { return m_port; }
    int commonAddress() const { return m_ca; }
    int commonAddressSize() const { return m_caSize; }
    bool soeEnabled() const { return m_soeEnabled; }
    int maximumClients() const { return m_maximum; }
    bool automaticInterrogation() const { return m_interrogation; }
    bool clockSyncResponse() const { return m_clockSync; }
    void setAutomaticInterrogation(bool enabled);
    void setClockSyncResponse(bool enabled);
    int clientCount() const { return m_sessions.rowCount(); }
    int activeClientCount() const { return m_sessions.activeCount(); }
    QVariantList sendTargets() const { return m_sessions.targets(); }
    QString sendTargetKey() const { return m_sendTargetKey; }
    void setSendTargetKey(const QString &key);
    QAbstractItemModel *sessionModel() { return &m_sessions; }
    QAbstractItemModel *pointModel() { return &m_filter; }
    QAbstractItemModel *feedbackPointModel() { return &m_feedbackFilter; }
    Q_INVOKABLE void searchFeedbackPoints(int commandIoa, const QString &text);
    Q_INVOKABLE QVariantMap feedbackMapping(int commandIoa) const;
    /// feedbackIoa=0 恢复同 IOA 默认行为。
    Q_INVOKABLE bool setFeedbackMapping(int commandIoa, int feedbackIoa);
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_filter.rowCount(); }
    int selectedCount() const { return m_points.selectedCount(); }
    int pointFilterType() const { return m_pointFilterType; }
    QVariantList tabAvailability() const;
    /// 本地发起的上送（含赋值的立即变位上送）是否置 COT 的 TEST 位。
    bool testSubmission() const { return m_testSubmission; }
    void setTestSubmission(bool enabled);
    /// APDU 计数从本次开始监听起算：Core 的计数是对象级累计值，
    /// 停止后重新监听必须从 0 开始，否则页面显示的是跨会话的累计量。
    quint32 receiveCount() const { return m_server.rxCount() - m_rxBaseline; }
    quint32 sendCount() const { return m_server.txCount() - m_txBaseline; }
    CommunicationLogController *logController() { return &m_log; }
    Iec104ConformanceMatrix *conformanceMatrix() { return &m_conformanceMatrix; }
    bool commandVisible() const { return m_commandVisible; }
    int commandIoa() const { return m_commandIoa; }
    int commandTypeId() const { return m_commandTypeId; }
    QString commandTypeText() const;
    QString commandPointName() const;
    QString commandDescription() const;
    QString commandStateText() const;
    QString commandCorrelationId() const { return m_commandCorrelationId; }
    QString commandSessionKey() const { return m_commandSessionId ? QString::number(m_commandSessionId) : QString(); }
    QString commandEndpoint() const { return m_commandEndpoint; }
    bool commandApplied() const { return m_commandApplied; }
    bool commandRejected() const { return m_commandRejected; }
    bool commandKnown() const { return m_commandKnown; }
    bool conformanceFeedbackConfigured() const
    {
        return m_conformanceCommandIoa > 0 && m_conformanceFeedbackIoa > 0;
    }
    bool conformanceFeedbackSubmitted() const { return m_conformanceFeedbackSubmitted; }
    int conformanceFeedbackIoa() const { return m_conformanceFeedbackIoa; }
    int conformanceFeedbackTypeId() const { return m_conformanceFeedbackTypeId; }
    double conformanceFeedbackValue() const { return m_conformanceFeedbackValue; }
    int conformanceFeedbackQuality() const { return m_conformanceFeedbackQuality; }
    QString conformanceFeedbackUpdatedAt() const { return m_conformanceFeedbackUpdatedAt; }

    /// 启动监听：端口与客户端数为持久化的主参数（监听 IP 与公共地址见
    /// applyAdvancedSettings，仅当前会话生效）。
    Q_INVOKABLE bool start(const QString &port, const QString &maximum);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool saveConfiguration(const QString &port, const QString &maximum);
    /// 高级配置仅写入当前应用会话。省略 SOE 参数时，保留当前设置。
    /// 返回空串表示成功，否则返回可在弹窗内展示的错误。监听中禁止修改。
    Q_INVOKABLE QString applyAdvancedSettings(const QString &listenAddress,
                                              int commonAddress, int commonAddressSize = 2);
    Q_INVOKABLE QString applyAdvancedSettings(const QString &listenAddress, int commonAddress,
                                              int commonAddressSize, bool soeEnabled);
    Q_INVOKABLE void disconnectClient(const QString &key);
    /// 从当前结构化命令定位同一会话的通信事件和精确关联报文。
    Q_INVOKABLE bool showCommandRelatedFrames();
    /// 规约测试页的受控断链：-1 为 STARTDT 前断链，-2 为活动会话断链并验证重连。
    Q_INVOKABLE bool triggerConformanceLinkFault(int caseTypeId, int timeoutSeconds = 10);
    Q_INVOKABLE void selectPoint(int ioa, bool selected);
    Q_INVOKABLE void selectVisible(bool selected);
    /// 点表页签筛选：0 = 全部，1..5 = 遥信/遥测/遥控/遥调/遥脉。
    Q_INVOKABLE void filterPoints(int type);
    Q_INVOKABLE void setPointColumnFilter(int column, const QString &text);
    Q_INVOKABLE QString pointColumnFilter(int column) const { return m_filter.columnFilter(column); }
    Q_INVOKABLE bool sendSelected(const QString &targetKey);
    /// 赋值（模拟装置点值变化）：布尔用于遥信/遥控点，数值用于遥测/遥调点；
    /// 遥控/遥调行写入其关联反馈点。spontaneous=true 时立即以 COT=3 上送
    /// （test 置测试位），false 仅更新总召数据源，不产生报文。
    Q_INVOKABLE bool assignStatusValue(int ioa, bool on, int quality,
                                       bool spontaneous, bool test);
    Q_INVOKABLE bool assignMeasurementValue(int ioa, double value, int quality,
                                            bool spontaneous, bool test);
    /// 规约测试页的数据入口：建立一个不依赖工程点表的手工测试点。
    /// 支持 TypeId 1、3、5、7、9、11、13、15、20、21、30、31。
    Q_INVOKABLE bool prepareManualTestPoint(int typeId, int ioa,
                                            const QString &name = QString());
    /// 以 COT=3、SQ=0、单对象方式立即上送手工测试点；品质位由控制器组合。
    Q_INVOKABLE bool submitManualTestPoint(int typeId, int ioa, double value,
                                           bool invalid, bool notTopical,
                                           bool substituted, bool blocked, bool test);
    Q_INVOKABLE bool configureConformance(
        const QUrl &file = QUrl(),
        const QString &fileIoa = QStringLiteral("1"),
        int fileNumber = 1);
    /// 规约测试页的遥控/遥调受检点：命令与反馈使用独立 IOA，
    /// 兼容入口：TypeId 45 建立遥控→遥信映射，TypeId 50 建立遥调→遥测映射。
    Q_INVOKABLE bool configureConformanceCommand(int typeId, int commandIoa,
                                                 int feedbackIoa,
                                                 double initialValue = 0.0);
    /// 完整命令族入口：支持 45–51、58–64、直接执行/SBO、QU/QL 和 CP56Time2a。
    Q_INVOKABLE bool configureConformanceCommandOptions(const QVariantMap &options);
    Q_INVOKABLE bool applyManualTestData(const QVariantMap &options, bool spontaneous);
    int cachedTestEventCount() const { return m_cachedTestEvents.size(); }
    Q_INVOKABLE bool cacheManualTestEvent(const QVariantMap &options);
    Q_INVOKABLE bool sendCachedTestEvents();
    Q_INVOKABLE void clearCachedTestEvents();
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void dismissCommand();
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    /// 四遥类型显示文本，与点表模型共用同一份映射。
    Q_INVOKABLE QString pointTypeText(int type) const;
signals:
    void manualTestSubmissionFinished(bool success);
    void cachedTestEventsChanged();
    void importChanged();
    /// 一次点表导入结束：true 表示点表已替换并生效。
    /// 界面据此在成功时关闭导入对话框，失败时保留对话框就地显示原因。
    void importFinished(bool success);
    void importEncodingWarning(const QString &message);
    void examplePointTableSaved(bool success, const QString &message);
    void stateChanged();
    /// 排查结论变化（监听状态、会话或上送计数）。
    void triageChanged();
    void connectionSummaryChanged();
    void messageChanged();
    void configurationChanged();
    void sessionsChanged();
    void sendTargetKeyChanged();
    void pointsChanged();
    void statisticsChanged();
    void commandStateChanged();
    void conformanceFeedbackChanged();
    void submissionOptionsChanged();
    void simulationChanged();
private:
    const QString m_instanceId;
    QString m_instanceName;
    std::function<QString(int)> m_validatePort;
    void updateLogDisplayName();
    void initializeSimulation();
    void beginSimulationBatch(const QVector<Iec104ServerSimulationPoint> &points);
    void finishSimulationUpdates();
    void sendNextSimulationPoint();
    void finishSimulationBatch();
    QVariantMap triageToMap(const Iec104ServerTriage::Verdict &verdict) const;
    /// 只在判定内容真正变化时发 triageChanged：统计节拍会持续触发重算，
    /// 无条件重发会让界面每秒销毁重建全部结论委托。
    void refreshTriage();
    QVariantMap m_publishedTriage;
    Iec104PointImporter m_importer;
    QString m_importMessage;
    QString m_pointTableName;
    /// 本次导入的本地文件绝对路径或示例资源路径，整表生效后才写入设置。
    QString m_pendingPointTablePath;
    /// 最近一次成功导入的点表路径；空表示没有可恢复的点表。
    QString m_savedPointTablePath;
    /// 当前导入是否由启动自动恢复触发：失败时保留空点表且不报启动错误。
    bool m_restoringPointTable = false;
    bool m_importApplying = false;
    QVector<Iec104PointDefinition> m_importPoints;
    QVector<Iec104PointDefinition> m_importControls;
    int m_importOffset = 0;
    int m_importControlOffset = 0;
    int m_importSkippedRows = 0;
    int m_importOverwrittenRows = 0;
    QString m_importBaseSummary;
    QByteArray m_pointTableDigest;
    QByteArray m_pendingPointTableDigest;
    bool m_previousFeedbackNotApplied = false;
    QHash<int, int> m_feedbackMappings;
    QMultiHash<int, int> m_feedbackCommands;
    void restoreFeedbackMappings();
    bool persistFeedbackMappings(const QHash<int, int> &mappings);
    void syncControlFeedbackValues(int feedbackIoa);
    bool canReplacePointTable() const;
    void resetPointData();
    void applyImportBatch();
    /// 按上次成功导入的文件重建模拟点表；文件缺失时保持空点表且不报错。
    void restoreLastPointTable();
    enum Phase { Stopped, Starting, Listening, Stopping };
    bool validateConfiguration(int port, int maximum);
    void applyConfiguration(int port, int maximum);
    void invalidateControlMappingForFeedback(int feedbackIoa, int actualPointType);
    bool fail(const QString &message, const PowerComm::Error *error = nullptr);
    void event(const QString &message);
    void logInterrogation(const PowerComm::Iec104::ServerInterrogationEvent &event);
    /// 赋值公共实现：coreType 决定写入的 Core 点类型（遥控/遥调写同 IOA 反馈点）。
    bool assignPointValue(int ioa, int coreType, bool yxOn, double ycValue, int quality,
                          bool spontaneous, bool test);
    /// 统一的点快照上送入口：普通服务端页与规约测试页共用 Core 的
    /// sendPoint 路径，避免同一业务动作走两套会话发送实现。
    bool submitPointSnapshots(const QList<int> &ioas, quint64 sessionId, bool test);
    void applyAssignedValue(int ioa, bool yxOn, double ycValue, int coreType, quint8 quality,
                            bool markSubmitted);
    void logMessage(const QString &message, const QString &severity,
                    const PowerComm::Error *error = nullptr);
    QString sessionEndpoint(quint64 sessionId) const;
    void logSessionEvent(quint64 sessionId, const QString &endpoint,
                         const QString &state, const QString &message,
                         const QString &closeReason = {});
    QString commandFailureText() const;
    QString commandFailureText(PowerComm::Iec104::CommandFailureReason failure,
                               const QString &detail) const;
    /// 已返回确认的阶段文案：抽屉状态与通信日志终态共用同一份映射。
    QString commandConfirmationText(PowerComm::Iec104::CommandStage stage) const;
    QString commandCompletionText(const PowerComm::Iec104::ServerCommandResult &result) const;
    void setPhase(Phase phase);
    PowerComm::Iec104::Iec104Server m_server;
    Iec104ServerPointModel m_points;
    Iec104ServerPointFilter m_filter;
    Iec104ServerFeedbackFilter m_feedbackFilter;
    Iec104ServerSessionModel m_sessions;
    QString m_sendTargetKey = QStringLiteral("0");
    QSet<quint64> m_sessionsWithBusinessData;
    CommunicationLogController m_log;
    Iec104ConformanceMatrix m_conformanceMatrix;
    Iec104ServerSimulation m_simulation;
    Iec104ServerSimulationOptions m_simulationOptions;
    QVector<Iec104ServerSimulationPoint> m_simulationBatch;
    QHash<quint64, int> m_simulationUpdates;
    QHash<int, double> m_simulationValues;
    QSet<int> m_simulationSubmissions;
    QSet<int> m_simulationSubmitted;
    QTimer m_simulationSendTimer;
    QVector<int> m_simulationSendQueue;
    int m_simulationSendCursor = 0;
    QElapsedTimer m_simulationClock;
    QElapsedTimer m_simulationSummaryClock;
    qint64 m_simulationBackoffUntil = 0;
    quint64 m_simulationUpdatedCount = 0;
    quint64 m_simulationSubmittedCount = 0;
    quint64 m_simulationFailedCount = 0;
    QString m_simulationBatchError;
    bool m_simulationUpdateFailed = false;
    bool m_simulationTest = false;
    bool m_stopListenerAfterSimulation = false;
    struct PendingSubmission {
        quint64 sessionId;
        QString endpoint;
    };
    QHash<int, PendingSubmission> m_pendingSubmissions;
    QHash<int, int> m_controlTypes;
    /// 赋值即上送：Core 异步返回终态后才落模型，避免表中出现未真正发布的值。
    struct PendingAssignment {
        int ioa = 0;
        int coreType = 0;
        bool yxOn = false;
        double ycValue = 0;
        quint8 quality = 0;
        bool test = false;
    };
    QHash<quint64, PendingAssignment> m_pendingAssignments;
    bool m_testSubmission = false;
    /// 仅由 powercomm104test 配置；普通 powercomm104 服务端仍要求先导入点表。
    bool m_conformanceMode = false;
    int m_conformanceCommandIoa = 0;
    int m_conformanceFeedbackIoa = 0;
    int m_conformanceCommandType = 0;
    int m_conformanceCommandTypeId = 0;
    int m_conformanceFeedbackTypeId = 0;
    double m_conformanceFeedbackValue = 0.0;
    int m_conformanceFeedbackQuality = 0x80;
    bool m_conformanceFeedbackSubmitted = false;
    QString m_conformanceFeedbackUpdatedAt;
    int m_manualTestPointIoa = 0;
    int m_manualTestCount = 0;
    /// 当前点表筛选类别（0 = 全部）；页签置灰回退时同步更新。
    int m_pointFilterType = 0;
    quint64 m_manualRequest = 0;
    QList<QVariantMap> m_cachedTestEvents;
    bool m_drainingTestEvents = false;
    /// 当前命令的捕获：Core 交换身份关联匹配收发帧，旧来源仅匹配请求字节。
    struct CommandCapture {
        QString correlationId;
        quint32 ioa = 0;
        quint8 typeId = 0;
        PowerComm::Iec104::CommandStage stage = PowerComm::Iec104::CommandStage::Unknown;
        quint64 exchangeId = 0;
    };
    /// 终态/反馈是否属于会话中记录的那条命令：畸形帧不产生“收到命令”事件，
    /// 其 IOA 只是载荷前缀的猜测，不能冒用会话上残留的捕获。
    static bool commandCaptureMatches(
        const CommandCapture &capture,
        const PowerComm::Iec104::ServerCommandResult &result);
    QHash<quint64, CommandCapture> m_commandCaptures;
    Phase m_phase = Stopped;
    quint32 m_rxBaseline = 0;
    quint32 m_txBaseline = 0;
    QString m_address = QStringLiteral("0.0.0.0");
    int m_port = 2404;
    int m_ca = 1;
    int m_caSize = 2;
    bool m_soeEnabled = false;
    int m_maximum = 5;
    bool m_interrogation = true;
    bool m_clockSync = true;
    QString m_error;
    QString m_listenerError;
    /// 只记录"启动监听"失败的原因：排查窗口据此判定第 1 步，
    /// 不能复用 m_error（赋值失败等运行期错误会让停止后误报启动失败）。
    QString m_startError;
    QString m_status;
    QTimer m_commandDismissTimer;
    bool m_commandVisible = false;
    bool m_commandApplied = false;
    bool m_commandRejected = false;
    bool m_commandKnown = false;
    int m_commandIoa = 0;
    int m_commandPointType = 0;
    int m_commandTypeId = 0;
    QString m_commandPointName;
    QVariant m_commandValue;
    int m_commandQualifier = 0;
    PowerComm::Iec104::Timestamp m_commandTimestamp;
    PowerComm::Iec104::CommandStage m_commandProtocolStage = PowerComm::Iec104::CommandStage::Unknown;
    PowerComm::Iec104::CommandFailureReason m_commandFailure = PowerComm::Iec104::CommandFailureReason::None;
    QString m_commandFailureDetail;
    enum CommandDisplayState {
        CommandStateNone,
        CommandReceivedUnknown,
        CommandReceivedSelect,
        CommandReceivedExecute,
        CommandReceivedCancel,
        CommandRejectedState,
        CommandSelectConfirmed,
        CommandExecuteConfirmed,
        CommandCancelConfirmed,
        CommandConfirmed,
        CommandAppliedState
    };
    CommandDisplayState m_commandDisplayState = CommandStateNone;
    QString m_commandCorrelationId;
    quint64 m_commandSessionId = 0;
    QString m_commandEndpoint;
    quint64 m_commandSequence = 0;
};
