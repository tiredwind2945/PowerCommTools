#pragma once

#include "iec104servermodels.h"
#include "communicationlogcontroller.h"
#include "iec104pointimporter.h"
#include <powercomm/iec104/iec104server.h>
#include <QHash>
#include <QSet>
#include <QTimer>

class Iec104ServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(QString importMessage READ importMessage NOTIFY importChanged)
    Q_PROPERTY(QString pointTableName READ pointTableName NOTIFY importChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY pointsChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY messageChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY messageChanged)
    Q_PROPERTY(QString listenAddress READ listenAddress NOTIFY configurationChanged)
    Q_PROPERTY(int listenPort READ listenPort NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddress READ commonAddress NOTIFY configurationChanged)
    Q_PROPERTY(int maximumClients READ maximumClients NOTIFY configurationChanged)
    Q_PROPERTY(bool automaticInterrogation READ automaticInterrogation WRITE setAutomaticInterrogation NOTIFY configurationChanged)
    Q_PROPERTY(bool clockSyncResponse READ clockSyncResponse WRITE setClockSyncResponse NOTIFY configurationChanged)
    Q_PROPERTY(int clientCount READ clientCount NOTIFY sessionsChanged)
    Q_PROPERTY(int activeClientCount READ activeClientCount NOTIFY sessionsChanged)
    Q_PROPERTY(QVariantList sendTargets READ sendTargets NOTIFY sessionsChanged)
    Q_PROPERTY(QAbstractItemModel *sessionModel READ sessionModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *pointModel READ pointModel CONSTANT)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY pointsChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY pointsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
    Q_PROPERTY(bool commandVisible READ commandVisible NOTIFY commandStateChanged)
    Q_PROPERTY(int commandIoa READ commandIoa NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandTypeText READ commandTypeText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandPointName READ commandPointName NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandDescription READ commandDescription NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandStateText READ commandStateText NOTIFY commandStateChanged)
    Q_PROPERTY(QString commandCorrelationId READ commandCorrelationId NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandApplied READ commandApplied NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandRejected READ commandRejected NOTIFY commandStateChanged)
    Q_PROPERTY(bool commandKnown READ commandKnown NOTIFY commandStateChanged)
public:
    bool importing() const { return m_importer.loading() || m_importApplying; }
    QString importMessage() const { return m_importMessage; }
    QString pointTableName() const { return m_pointTableName; }
    /// addressRule：0 工程规则 / 1 点号直用 / 2 四遥固定分段（pointNoBase 0 基或 1 基）。
    Q_INVOKABLE bool importPointTable(const QUrl &url, int addressRule = 0,
                                     const QString &encoding = QStringLiteral("UTF-8"),
                                     int pointNoBase = 0);
    explicit Iec104ServerController(QObject *parent = nullptr);
    bool running() const { return m_phase == Listening; }
    bool busy() const { return m_phase == Starting || m_phase == Stopping; }
    bool sending() const { return !m_pendingSubmissions.isEmpty(); }
    QString stateText() const;
    QString errorText() const { return m_error; }
    QString statusText() const { return m_status; }
    QString listenAddress() const { return m_address; }
    int listenPort() const { return m_port; }
    int commonAddress() const { return m_ca; }
    int maximumClients() const { return m_maximum; }
    bool automaticInterrogation() const { return m_interrogation; }
    bool clockSyncResponse() const { return m_clockSync; }
    void setAutomaticInterrogation(bool enabled);
    void setClockSyncResponse(bool enabled);
    int clientCount() const { return m_sessions.rowCount(); }
    int activeClientCount() const { return m_sessions.activeCount(); }
    QVariantList sendTargets() const { return m_sessions.targets(); }
    QAbstractItemModel *sessionModel() { return &m_sessions; }
    QAbstractItemModel *pointModel() { return &m_filter; }
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_filter.rowCount(); }
    int selectedCount() const { return m_points.selectedIoas().size(); }
    quint32 receiveCount() const { return m_server.rxCount(); }
    quint32 sendCount() const { return m_server.txCount(); }
    CommunicationLogController *logController() { return &m_log; }
    bool commandVisible() const { return m_commandVisible; }
    int commandIoa() const { return m_commandIoa; }
    QString commandTypeText() const { return m_commandTypeText; }
    QString commandPointName() const { return m_commandPointName; }
    QString commandDescription() const { return m_commandDescription; }
    QString commandStateText() const { return m_commandStateText; }
    QString commandCorrelationId() const { return m_commandCorrelationId; }
    bool commandApplied() const { return m_commandApplied; }
    bool commandRejected() const { return m_commandRejected; }
    bool commandKnown() const { return m_commandKnown; }

    Q_INVOKABLE bool start(const QString &address, const QString &port,
                           const QString &ca, const QString &maximum);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool saveConfiguration(const QString &address, const QString &port,
                                       const QString &ca, const QString &maximum);
    Q_INVOKABLE void disconnectClient(const QString &key);
    Q_INVOKABLE void selectPoint(int ioa, bool selected);
    Q_INVOKABLE void selectVisible(bool selected);
    /// 四遥页签筛选：0 = 全部，1..4 = 遥信/遥测/遥控/遥调。
    Q_INVOKABLE void filterPoints(int type);
    Q_INVOKABLE void setPointColumnFilter(int column, const QString &text);
    Q_INVOKABLE bool sendSelected(const QString &targetKey);
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void dismissCommand();
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    /// 四遥类型显示文本，与点表模型共用同一份映射。
    Q_INVOKABLE QString pointTypeText(int type) const;
signals:
    void importChanged();
    void stateChanged();
    void messageChanged();
    void configurationChanged();
    void sessionsChanged();
    void pointsChanged();
    void statisticsChanged();
    void commandStateChanged();
    void commandAutoDismissRequested();
private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    Iec104PointImporter m_importer;
    QString m_importMessage;
    QString m_pointTableName;
    QString m_pendingPointTableName;
    bool m_importApplying = false;
    QVector<Iec104PointDefinition> m_importPoints;
    QVector<Iec104PointDefinition> m_importControls;
    int m_importOffset = 0;
    int m_importControlOffset = 0;
    int m_importSkippedRows = 0;
    int m_importOverwrittenRows = 0;
    void applyImportBatch();
    enum Phase { Stopped, Starting, Listening, Stopping };
    bool applyConfiguration(const QString &address, const QString &port,
                            const QString &ca, const QString &maximum);
    void invalidateControlMappingForFeedback(int feedbackIoa, int actualPointType);
    bool fail(const QString &message);
    void event(const QString &message);
    void logMessage(const QString &message, const QString &severity);
    void setPhase(Phase phase);
    PowerComm::Iec104::Iec104Server m_server;
    Iec104ServerPointModel m_points;
    Iec104ServerPointFilter m_filter;
    Iec104ServerSessionModel m_sessions;
    CommunicationLogController m_log;
    QSet<int> m_pendingSubmissions;
    QHash<int, int> m_controlTypes;
    /// 命令关联窗口：仅在该窗口内的原始 APDU 会带上当前命令的关联号。
    QTimer m_commandCaptureTimer;
    Phase m_phase = Stopped;
    QString m_address = QStringLiteral("0.0.0.0");
    int m_port = 2404;
    int m_ca = 1;
    int m_maximum = 5;
    bool m_interrogation = true;
    bool m_clockSync = true;
    QString m_error;
    QString m_status;
    bool m_commandVisible = false;
    bool m_commandApplied = false;
    bool m_commandRejected = false;
    bool m_commandKnown = false;
    /// 仅当显示中的执行命令已获肯定确认后才把反馈视为命令应用，
    /// 避免主站上送数据或旧命令反馈被误认为当前命令已生效。
    bool m_commandAwaitingFeedback = false;
    bool m_commandCaptureActive = false;
    int m_commandIoa = 0;
    int m_commandPointType = 0;
    QString m_commandTypeText;
    QString m_commandPointName;
    QString m_commandDescription;
    QString m_commandStateText;
    QString m_commandCorrelationId;
    quint64 m_commandSequence = 0;
};
