#pragma once

#include "iec104servermodels.h"
#include "communicationlogcontroller.h"
#include "iec104pointimporter.h"
#include <powercomm/iec104/iec104server.h>
#include <QSet>

class Iec104ServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(QString importMessage READ importMessage NOTIFY importChanged)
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
    Q_PROPERTY(QAbstractItemModel *controlModel READ controlModel CONSTANT)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointsChanged)
    Q_PROPERTY(int visiblePointCount READ visiblePointCount NOTIFY pointsChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY pointsChanged)
    Q_PROPERTY(int controlCount READ controlCount NOTIFY controlsChanged)
    Q_PROPERTY(int unmappedControlCount READ unmappedControlCount NOTIFY controlsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
public:
    bool importing() const { return m_importer.loading() || m_importApplying; }
    QString importMessage() const { return m_importMessage; }
    Q_INVOKABLE bool importPointTable(const QUrl &url, bool useHeaderStart = true,
                                     const QString &encoding = QStringLiteral("UTF-8"));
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
    QAbstractItemModel *controlModel() { return &m_controls; }
    int pointCount() const { return m_points.rowCount(); }
    int visiblePointCount() const { return m_filter.rowCount(); }
    int selectedCount() const { return m_points.selectedIoas().size(); }
    int controlCount() const { return m_controls.rowCount(); }
    int unmappedControlCount() const { return m_controls.unmappedCount(); }
    quint32 receiveCount() const { return m_server.rxCount(); }
    quint32 sendCount() const { return m_server.txCount(); }
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE bool start(const QString &address, const QString &port,
                           const QString &ca, const QString &maximum);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool saveConfiguration(const QString &address, const QString &port,
                                       const QString &ca, const QString &maximum);
    Q_INVOKABLE void disconnectClient(const QString &key);
    Q_INVOKABLE bool savePoint(int originalIoa, const QString &ioa, int type,
                               const QString &name, const QString &value,
                               const QString &unit, int quality);
    Q_INVOKABLE bool saveControl(int originalIoa, int originalType,
                                 const QString &ioa, int type, const QString &name,
                                 const QString &feedbackIoa);
    Q_INVOKABLE QVariantMap controlAt(int row) const { return m_controls.controlMapAt(row); }
    Q_INVOKABLE QVariantMap selectedPoint() const;
    Q_INVOKABLE void selectPoint(int ioa, bool selected);
    Q_INVOKABLE void selectVisible(bool selected);
    Q_INVOKABLE void filterPoints(const QString &search, int type);
    Q_INVOKABLE void setPointColumnFilter(int column, const QString &text);
    Q_INVOKABLE bool sendSelected(const QString &targetKey);
    Q_INVOKABLE void clearError();
signals:
    void importChanged();
    void stateChanged();
    void messageChanged();
    void configurationChanged();
    void sessionsChanged();
    void pointsChanged();
    void controlsChanged();
    void statisticsChanged();
private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    Iec104PointImporter m_importer;
    QString m_importMessage;
    bool m_importApplying = false;
    QVector<Iec104PointDefinition> m_importPoints;
    QVector<Iec104PointDefinition> m_importControls;
    int m_importOffset = 0;
    int m_importControlOffset = 0;
    void applyImportBatch();
    enum Phase { Stopped, Starting, Listening, Stopping };
    bool applyConfiguration(const QString &address, const QString &port,
                            const QString &ca, const QString &maximum);
    void invalidateControlMappingsForFeedback(int feedbackIoa, int actualPointType);
    bool fail(const QString &message);
    void event(const QString &message);
    void setPhase(Phase phase);
    PowerComm::Iec104::Iec104Server m_server;
    Iec104ServerPointModel m_points;
    Iec104ServerControlModel m_controls;
    Iec104ServerPointFilter m_filter;
    Iec104ServerSessionModel m_sessions;
    CommunicationLogController m_log;
    QSet<int> m_pendingSubmissions;
    Phase m_phase = Stopped;
    QString m_address = QStringLiteral("0.0.0.0");
    int m_port = 2404;
    int m_ca = 1;
    int m_maximum = 5;
    bool m_interrogation = true;
    bool m_clockSync = true;
    QString m_error;
    QString m_status;
};
