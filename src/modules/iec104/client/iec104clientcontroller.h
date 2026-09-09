#pragma once

#include "iec104datamodel.h"
#include "communicationlogcontroller.h"
#include "iec104pointimporter.h"

#include <powercomm/iec104/iec104client.h>

#include <QAbstractItemModel>
#include <QObject>
#include <QTimer>

class Iec104ClientController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(QString importMessage READ importMessage NOTIFY importChanged)

    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
    Q_PROPERTY(bool connected READ connected NOTIFY connectionStateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectionStateChanged)
    Q_PROPERTY(bool retryPending READ retryPending NOTIFY connectionStateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY connectionStateChanged)
    Q_PROPERTY(QString statusDetail READ statusDetail NOTIFY statusDetailChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString onlineTimeText READ onlineTimeText NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(QString dataRateText READ dataRateText NOTIFY statisticsChanged)
    Q_PROPERTY(int totalDataCount READ totalDataCount NOTIFY dataCountChanged)
    Q_PROPERTY(int visibleDataCount READ visibleDataCount NOTIFY dataCountChanged)
    Q_PROPERTY(int pointDefinitionCount READ pointDefinitionCount NOTIFY dataCountChanged)
    Q_PROPERTY(QAbstractItemModel *realTimeDataModel READ realTimeDataModel CONSTANT)
    Q_PROPERTY(QString serverAddress READ serverAddress NOTIFY configurationChanged)
    Q_PROPERTY(int serverPort READ serverPort NOTIFY configurationChanged)
    Q_PROPERTY(QString localAddress READ localAddress NOTIFY configurationChanged)
    Q_PROPERTY(int commonAddress READ commonAddress NOTIFY configurationChanged)
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText
                   NOTIFY filterTextChanged)
    Q_PROPERTY(QString typeFilter READ typeFilter WRITE setTypeFilter
                   NOTIFY typeFilterChanged)

public:
    bool importing() const { return m_importer.loading(); }
    QString importMessage() const { return m_importMessage; }
    Q_INVOKABLE bool importPointTable(const QUrl &url, bool useHeaderStart = true,
                                     const QString &encoding = QStringLiteral("UTF-8"));
    explicit Iec104ClientController(QObject *parent = nullptr);

    CommunicationLogController *logController() { return &m_log; }
    bool connected() const;
    bool connecting() const;
    bool retryPending() const { return m_retryPending; }
    QString stateText() const;
    QString statusDetail() const;
    QString errorText() const;
    QString onlineTimeText() const;
    quint32 receiveCount() const;
    quint32 sendCount() const;
    QString dataRateText() const;
    int totalDataCount() const;
    int visibleDataCount() const;
    int pointDefinitionCount() const;
    QAbstractItemModel *realTimeDataModel();

    QString serverAddress() const;
    int serverPort() const;
    QString localAddress() const;
    int commonAddress() const;

    QString filterText() const;
    void setFilterText(const QString &text);
    QString typeFilter() const;
    void setTypeFilter(const QString &type);
    Q_INVOKABLE void setDataColumnFilter(int column, const QString &text);

    Q_INVOKABLE bool connectToServer(const QString &serverAddress, int serverPort,
                                     const QString &localAddress,
                                     int commonAddress);
    Q_INVOKABLE void disconnectFromServer();
    Q_INVOKABLE bool saveConfiguration(const QString &serverAddress, int serverPort,
                                       const QString &localAddress,
                                       int commonAddress);
    Q_INVOKABLE void requestGeneralInterrogation();
    Q_INVOKABLE void sendTestFrame();
    Q_INVOKABLE void clearData();

signals:
    void importChanged();
    void connectionStateChanged();
    void statusDetailChanged();
    void errorTextChanged();
    void statisticsChanged();
    void dataCountChanged();
    void configurationChanged();
    void filterTextChanged();
    void typeFilterChanged();
    void dataArrived();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    Iec104PointImporter m_importer;
    QString m_importMessage;
    bool applyConfiguration(const QString &serverAddress, int serverPort,
                            const QString &localAddress, int commonAddress,
                            QString *error);
    void setErrorText(const QString &error, bool sessionScoped = true);
    void setRetryPending(bool pending);
    void loadConfiguration();
    void logEvent(const QString &summary, const QString &severity,
                  const QString &categoryKey, const QString &categoryLabel,
                  bool sessionScoped = true);
    void logFrame(const QByteArray &frame, bool sent);
    void updateStatusDetail(const QString &detail);
    static QString formatDuration(qint64 seconds);

    PowerComm::Iec104::Iec104Client m_client;
    Iec104DataModel m_dataModel;
    Iec104DataFilterModel m_filterModel;
    QTimer m_statisticsTimer;
    CommunicationLogController m_log;
    quint64 m_logSession = 0;
    QString m_logRemoteEndpoint;
    QString m_logLocalEndpoint;
    QString m_statusDetail;
    QString m_errorText;
    QString m_serverAddress = QStringLiteral("192.168.1.100");
    int m_serverPort = 2404;
    QString m_localAddress;
    int m_commonAddress = 1;
    QString m_filterText;
    QString m_typeFilter;
    bool m_manualDisconnectRequested = false;
    bool m_retryPending = false;
    quint64 m_bytesSinceLastTick = 0;
    quint64 m_bitsPerSecond = 0;
};
