#pragma once

#include "iec104datamodel.h"

#include <powercomm/iec104/iec104client.h>

#include <QAbstractItemModel>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class Iec104ClientController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool connected READ connected NOTIFY connectionStateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectionStateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY connectionStateChanged)
    Q_PROPERTY(QString statusDetail READ statusDetail NOTIFY statusDetailChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString onlineTimeText READ onlineTimeText NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 receiveCount READ receiveCount NOTIFY statisticsChanged)
    Q_PROPERTY(quint32 sendCount READ sendCount NOTIFY statisticsChanged)
    Q_PROPERTY(QString dataRateText READ dataRateText NOTIFY statisticsChanged)
    Q_PROPERTY(int totalDataCount READ totalDataCount NOTIFY dataCountChanged)
    Q_PROPERTY(int visibleDataCount READ visibleDataCount NOTIFY dataCountChanged)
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
    explicit Iec104ClientController(QObject *parent = nullptr);

    bool connected() const;
    bool connecting() const;
    QString stateText() const;
    QString statusDetail() const;
    QString errorText() const;
    QString onlineTimeText() const;
    quint32 receiveCount() const;
    quint32 sendCount() const;
    QString dataRateText() const;
    int totalDataCount() const;
    int visibleDataCount() const;
    QAbstractItemModel *realTimeDataModel();

    QString serverAddress() const;
    int serverPort() const;
    QString localAddress() const;
    int commonAddress() const;

    QString filterText() const;
    void setFilterText(const QString &text);
    QString typeFilter() const;
    void setTypeFilter(const QString &type);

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
    bool applyConfiguration(const QString &serverAddress, int serverPort,
                            const QString &localAddress, int commonAddress,
                            QString *error);
    void setErrorText(const QString &error);
    void loadConfiguration();
    void updateStatusDetail(const QString &detail);
    static QString formatDuration(qint64 seconds);

    PowerComm::Iec104::Iec104Client m_client;
    Iec104DataModel m_dataModel;
    Iec104DataFilterModel m_filterModel;
    QTimer m_statisticsTimer;
    QString m_statusDetail;
    QString m_errorText;
    QString m_serverAddress = QStringLiteral("192.168.1.100");
    int m_serverPort = 2404;
    QString m_localAddress;
    int m_commonAddress = 1;
    QString m_filterText;
    QString m_typeFilter;
    quint64 m_bytesSinceLastTick = 0;
    quint64 m_bitsPerSecond = 0;
};
