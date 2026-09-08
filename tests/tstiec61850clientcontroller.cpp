#include "iec61850clientcontroller.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

namespace {

QByteArray tlv(quint8 tag, const QByteArray &content)
{
    QByteArray output;
    output.append(char(tag));
    if (content.size() < 128) {
        output.append(char(content.size()));
    } else {
        output.append(char(0x82));
        output.append(char(content.size() >> 8));
        output.append(char(content.size()));
    }
    output.append(content);
    return output;
}

QByteArray packet(const QByteArray &payload)
{
    QByteArray frame = QByteArray::fromHex("0300000002f080") + payload;
    frame[2] = char(frame.size() >> 8);
    frame[3] = char(frame.size());
    return frame;
}

QByteArray associationFrames()
{
    return QByteArray::fromHex("0300000b06d00001000200")
        + packet(QByteArray::fromHex("0e750506130100160102c16b3169a003800101a262a512300780010081025101300780010081025101614c304a020101a0456143a10706052b0a030001a203020100a305a103020100be2c282a020103a025a923800300fa00810105820105a4168001018103050000820c03fffffffffffffffffffff8"));
}

QByteArray response(int id, quint8 service, const QByteArray &data)
{
    QByteArray invoke;
    do {
        invoke.prepend(char(id & 255));
        id >>= 8;
    } while (id);
    if (quint8(invoke.at(0)) & 128)
        invoke.prepend(char(0));
    const QByteArray mms = tlv(0xA1, tlv(0x02, invoke) + tlv(service, data));
    return packet(QByteArray::fromHex("01000100")
                  + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, mms))));
}

QByteArray nameListResponse(int id, const QStringList &names)
{
    QByteArray identifiers;
    for (const QString &name : names)
        identifiers += tlv(0x1A, name.toUtf8());
    return response(id, 0xA1,
                    tlv(0xA0, identifiers) + tlv(0x81, QByteArray(1, char(0))));
}

} // namespace

class Iec61850ClientControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void rejectsInvalidEndpoint();
    void discoversAndReadsOnlinePoint();
};

void Iec61850ClientControllerTest::rejectsInvalidEndpoint()
{
    Iec61850ClientController controller;
    QVERIFY(!controller.connectToIed(QStringLiteral("invalid"), QStringLiteral("102")));
    QVERIFY(!controller.errorText().isEmpty());
    QVERIFY(!controller.connectToIed(QStringLiteral("127.0.0.1"), QStringLiteral("0")));
    QVERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::discoversAndReadsOnlinePoint()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));

    QTRY_COMPARE(controller.pointCount(), 1);
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    auto *model = controller.pointModel();
    const QModelIndex point = model->index(0, 0);
    const auto roles = model->roleNames();
    QCOMPARE(model->data(point, roles.key("pointName")).toString(), QStringLiteral("—"));
    QCOMPARE(model->data(point, roles.key("pointReference")).toString(),
             QStringLiteral("IED1LD0/GGIO1.Ind1.stVal"));
    QTRY_COMPARE(model->data(point, roles.key("pointValue")).toString(),
                 QStringLiteral("true"));
    QCOMPARE(model->data(point, roles.key("qualityText")).toString(),
             QStringLiteral("良好"));
    const QString updatedTime = model->data(point, roles.key("updatedTime")).toString();
    QVERIFY(updatedTime.size() >= 2);

    const QList<QPair<int, QString>> matchingFilters = {
        {0, QStringLiteral("—")},
        {1, QStringLiteral("GGIO1")},
        {2, QStringLiteral("st")},
        {3, QStringLiteral("—")},
        {4, QStringLiteral("true")},
        {5, QStringLiteral("良好")},
        {6, updatedTime.left(2)},
    };
    for (const auto &[column, text] : matchingFilters) {
        controller.setPointColumnFilter(column, text);
        QCOMPARE(controller.visiblePointCount(), 1);
        controller.setPointColumnFilter(column, QStringLiteral("not-present"));
        QCOMPARE(controller.visiblePointCount(), 0);
        controller.setPointColumnFilter(column, {});
        QCOMPARE(controller.visiblePointCount(), 1);
    }
    controller.setPointColumnFilter(7, QStringLiteral("ignored"));
    QCOMPARE(controller.visiblePointCount(), 1);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

QTEST_GUILESS_MAIN(Iec61850ClientControllerTest)
#include "tstiec61850clientcontroller.moc"
