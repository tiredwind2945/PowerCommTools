#include "iec104conformancematrix.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

using namespace PowerComm::Iec104;

class Iec104ConformanceMatrixTest : public QObject
{
    Q_OBJECT
private slots:
    void catalogAndUnsupportedCase();
    void monitoringSubmissionAndIncomplete();
    void commandSequenceAndIsolation();
    void interrogationAndEvidence();
    void controlledLinkFaults();
};

void Iec104ConformanceMatrixTest::catalogAndUnsupportedCase()
{
    Iec104ConformanceMatrix matrix;
    QVERIFY(!matrix.exportEvidence(QUrl::fromLocalFile(QDir::tempPath())));
    QCOMPARE(matrix.cases().size(), 47);
    QCOMPARE(matrix.caseFor(Iec104ConformanceMatrix::LinkBeforeStart)
                 .value(QStringLiteral("caseId")).toString(), QStringLiteral("LINK-01"));
    QCOMPARE(matrix.caseFor(45).value(QStringLiteral("caseId")).toString(), QStringLiteral("TI-045"));
    QVERIFY(!matrix.caseFor(45).value(QStringLiteral("precondition")).toString().isEmpty());
    QVERIFY(!matrix.caseFor(45).value(QStringLiteral("stimulus")).toString().isEmpty());
    QVERIFY(!matrix.beginCase(2, {}));
    QCOMPARE(matrix.currentCase().size(), 0);
    QVERIFY(matrix.beginCase(120, {}));
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("needs_review"));
    QVERIFY(!matrix.currentCase().value(QStringLiteral("automatic")).toBool());
}

void Iec104ConformanceMatrixTest::monitoringSubmissionAndIncomplete()
{
    Iec104ConformanceMatrix matrix;
    QVERIFY(matrix.beginCase(1, {{QStringLiteral("ioa"), 100}}));
    matrix.observeSubmission(3, 100, true, {});
    matrix.observeSubmission(1, 101, true, {});
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    matrix.observeSubmission(1, 100, true, {});
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));
    QVERIFY(matrix.beginCase(1, {{QStringLiteral("ioa"), 100}}));
    matrix.observeSubmission(1, 100, false, QStringLiteral("queue error"));
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("fail"));
    QVERIFY(matrix.beginCase(3, {{QStringLiteral("ioa"), 101}}));
    matrix.finishCase();
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("incomplete"));
}

void Iec104ConformanceMatrixTest::commandSequenceAndIsolation()
{
    Iec104ConformanceMatrix matrix;
    const QVariantMap setup{{QStringLiteral("ioa"), 10},
                            {QStringLiteral("feedbackIoa"), 20},
                            {QStringLiteral("requireSelect"), true}};
    QVERIFY(matrix.beginCase(45, setup));
    ServerCommandResult result;
    result.sessionId = 5;
    result.feedbackTypeId = 1;
    result.typeId = 46;
    result.ioa = 10;
    result.stage = CommandStage::Execute;
    result.accepted = true;
    matrix.observeCommandCompleted(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    result.typeId = 45;
    matrix.observeCommandCompleted(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    ServerCommand command;
    command.sessionId = 5;
    command.typeId = 45;
    command.ioa = 10;
    command.stage = CommandStage::Execute;
    matrix.observeCommandReceived(command);
    matrix.observeCommandCompleted(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("fail"));

    QVERIFY(matrix.beginCase(45, setup));
    command.stage = CommandStage::Select;
    matrix.observeCommandReceived(command);
    result.stage = CommandStage::Select;
    matrix.observeCommandCompleted(result);
    command.stage = CommandStage::Execute;
    matrix.observeCommandReceived(command);
    result.stage = CommandStage::Execute;
    matrix.observeCommandCompleted(result);
    result.feedbackIoa = 21;
    result.feedbackValue = true;
    matrix.observeCommandApplied(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("fail"));

    QVERIFY(matrix.beginCase(45, setup));
    command.stage = CommandStage::Select;
    matrix.observeCommandReceived(command);
    result.stage = CommandStage::Select;
    matrix.observeCommandCompleted(result);
    command.stage = CommandStage::Execute;
    matrix.observeCommandReceived(command);
    result.stage = CommandStage::Execute;
    matrix.observeCommandCompleted(result);
    result.sessionId = 6;
    result.feedbackIoa = 20;
    matrix.observeCommandApplied(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    result.sessionId = 5;
    matrix.observeCommandApplied(result);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));
}

void Iec104ConformanceMatrixTest::interrogationAndEvidence()
{
    Iec104ConformanceMatrix matrix;
    QVERIFY(matrix.beginCase(100, {{QStringLiteral("commonAddress"), 1}}));
    ServerInterrogationEvent event;
    event.sessionId = 7;
    event.commonAddress = 2;
    event.qoi = 20;
    event.stage = InterrogationStage::Submitted;
    event.plannedAsdus = 2;
    event.submittedAsdus = 2;
    matrix.observeInterrogation(event);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    event.commonAddress = 1;
    event.requestId = 10;
    matrix.observeInterrogation(event);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    event.stage = InterrogationStage::Received;
    matrix.observeInterrogation(event);
    event.stage = InterrogationStage::Submitted;
    matrix.observeInterrogation(event);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));
    const QByteArray apdu = QByteArray::fromHex("680407000000");
    matrix.observeFrame(7, QStringLiteral("127.0.0.1:40000"), apdu, true);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(matrix.exportEvidence(QUrl::fromLocalFile(directory.path())));
    const QStringList folders = QDir(directory.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    QCOMPARE(folders.size(), 1);
    const QDir output(directory.filePath(folders.first()));
    QFile manifestFile(output.filePath(QStringLiteral("manifest.json")));
    QFile framesFile(output.filePath(QStringLiteral("frames.json")));
    QFile matrixFile(output.filePath(QStringLiteral("matrix.json")));
    QVERIFY(manifestFile.open(QIODevice::ReadOnly));
    QVERIFY(framesFile.open(QIODevice::ReadOnly));
    QVERIFY(matrixFile.open(QIODevice::ReadOnly));
    const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
    const QByteArray frames = framesFile.readAll();
    QCOMPARE(manifest.value(QStringLiteral("frameCount")).toInt(), 1);
    QCOMPARE(manifest.value(QStringLiteral("files")).toObject()
                 .value(QStringLiteral("frames.json")).toString(),
             QString::fromLatin1(QCryptographicHash::hash(frames, QCryptographicHash::Sha256).toHex()));
    QCOMPARE(QJsonDocument::fromJson(frames).array().at(0).toObject()
                 .value(QStringLiteral("rawApduHex")).toString(), QStringLiteral("680407000000"));
    QCOMPARE(QJsonDocument::fromJson(matrixFile.readAll()).array().size(), 47);
}

void Iec104ConformanceMatrixTest::controlledLinkFaults()
{
    Iec104ConformanceMatrix matrix;
    const QVariantMap setup{{QStringLiteral("sessionId"), QStringLiteral("7")}};
    QVERIFY(matrix.beginCase(Iec104ConformanceMatrix::LinkBeforeStart, setup));
    QVERIFY(!matrix.markLinkFaultRequested(8, 100));
    matrix.observeSessionClosed(7, true);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    QVERIFY(matrix.markLinkFaultRequested(7, 100));
    matrix.observeSession(7, false);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    matrix.observeSessionClosed(7, true);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));

    QVERIFY(matrix.beginCase(Iec104ConformanceMatrix::LinkReconnect, setup));
    QVERIFY(matrix.markLinkFaultRequested(7, 100));
    matrix.observeSession(8, true);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    matrix.observeSessionClosed(7, true);
    matrix.observeSession(7, true);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("running"));
    matrix.observeSession(8, true);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));

    QVERIFY(matrix.beginCase(Iec104ConformanceMatrix::LinkReconnect, setup));
    QVERIFY(matrix.markLinkFaultRequested(7, 30));
    matrix.observeSessionClosed(7, true);
    QTRY_COMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("fail"));
    QVERIFY(matrix.currentCase().value(QStringLiteral("reason")).toString().contains(QStringLiteral("未在时限内")));

    QVERIFY(matrix.beginCase(Iec104ConformanceMatrix::LinkBeforeStart, setup));
    QVERIFY(matrix.markLinkFaultRequested(7, 100));
    matrix.observeSessionClosed(7, false);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("fail"));

    QVERIFY(matrix.beginCase(Iec104ConformanceMatrix::LinkReconnect, setup));
    QVERIFY(matrix.markLinkFaultRequested(7, 100));
    matrix.finishCase();
    matrix.observeSessionClosed(7, false);
    QCOMPARE(matrix.currentCase().value(QStringLiteral("status")).toString(), QStringLiteral("incomplete"));
}

QTEST_GUILESS_MAIN(Iec104ConformanceMatrixTest)
#include "tstiec104conformancematrix.moc"
