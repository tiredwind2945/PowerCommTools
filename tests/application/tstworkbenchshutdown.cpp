#include "applicationrunner.h"
#include "communicationlogarchivecontroller.h"
#include "communicationlogcontroller.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class WorkbenchShutdownTest final : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

    void init()
    {
        m_component.setData(R"(
            import QtQuick
            import PowerComm.AppSupport
            import PowerComm.Services
            ProtocolApplicationWindow {
                diagnosticLogControllers: [panel.logController]
                CommunicationLogPanel { id: panel; anchors.fill: parent }
            }
        )", QUrl());
        m_window.reset(qobject_cast<QQuickWindow *>(m_component.create()));
        QVERIFY2(m_window, qPrintable(m_component.errorString()));
        m_log = m_window->findChild<CommunicationLogController *>();
        QVERIFY(m_log);
        QVERIFY(m_log->enqueueEvent(eventRecord()));
        const auto id = QUuid::createUuid().toByteArray(QUuid::Id128);
        QVERIFY(m_server.listen(QString::fromLatin1(id)));
        connectToWorkbench(*qGuiApp, m_window.data(), m_server.fullServerName().toUtf8(),
                           id, nullptr, nullptr);
        QTRY_VERIFY(m_server.hasPendingConnections());
        m_peer.reset(m_server.nextPendingConnection());
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine().trimmed(), id);
    }

    void cleanup()
    {
        m_window.reset();
        m_peer.reset();
        m_server.close();
    }

    void blocksNewSnapshotsUntilCancelled()
    {
        auto *button = m_window->findChild<QObject *>("btn_communicationlog_snapshot");
        QVERIFY(button);
        QTRY_VERIFY(button->property("enabled").toBool());
        prepare(1);
        QVERIFY(!m_log->captureSnapshot());
        QVERIFY(!m_log->snapshotUnsaved());
        QTRY_VERIFY(!button->property("enabled").toBool());

        // A second window or session opened while another tool is slow must
        // continue collecting records, but must not create a new unsaved snapshot.
        CommunicationLogController later;
        QVERIFY(later.enqueueEvent(eventRecord()));
        QVERIFY(!later.captureSnapshot());
        m_peer->write("cancel 1\n");
        QTRY_VERIFY(button->property("enabled").toBool());
        QVERIFY(later.captureSnapshot());
        later.discardSnapshot();
        QVERIFY(m_log->captureSnapshot());
        m_peer->write("prepare 2\n");
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine(), QByteArray("blocked 2\n"));
        QVERIFY(m_window->isVisible());
        m_log->discardSnapshot();
        prepare(3);
        m_peer->write("cancel 1\nclose 1\nclose 3\n");
        QTRY_VERIFY(!m_window->isVisible());
    }

    void ignoresStaleCommandsAndReleasesOnDisconnect()
    {
        prepare(4);
        m_peer->write("cancel 4\nprepare 5\n");
        expectReady(5);
        m_peer->write("cancel 4\nclose 4\nprepare invalid\nprepare 4\n");
        m_peer->disconnectFromServer();
        QTRY_VERIFY(!m_log->snapshotCaptureBlocked());
        QVERIFY(m_window->isVisible());
        QVERIFY(m_log->captureSnapshot());
    }

    void checksOfflineSnapshotsBeforeReplying()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto file = QUrl::fromLocalFile(directory.filePath("snapshot.json"));
        QVERIFY(m_log->captureSnapshot());
        QVERIFY(m_log->exportSnapshot(file));
        QTRY_COMPARE(m_log->savedSnapshotUrl(), file);
        QVERIFY(!m_log->snapshotUnsaved());
        auto *dialog = m_window->findChild<QObject *>("dlg_communicationlog_archive");
        QVERIFY(dialog);
        QVERIFY(dialog->setProperty("initialFile", file));
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(dialog->findChild<CommunicationLogArchiveController *>());
        QPointer<CommunicationLogArchiveController> archive = dialog->findChild<CommunicationLogArchiveController *>();
        QTRY_COMPARE(archive->sourcePath(), file.toLocalFile());
        QVERIFY(archive->logController()->captureSnapshot());
        m_peer->write("prepare 1\n");
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine(), QByteArray("blocked 1\n"));
        QVERIFY(!m_window->close());
        QVERIFY(archive->logController()->snapshotUnsaved());
        archive->logController()->discardSnapshot();
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!archive);
        prepare(2);
    }

    void rechecksSnapshotsAfterSlowCleanup()
    {
        prepare(1);
        m_peer->write("cancel 1\n");
        QTRY_VERIFY(!m_log->snapshotCaptureBlocked());
        QVERIFY(m_log->captureSnapshot());
        QVERIFY(QMetaObject::invokeMethod(m_window.data(), "completeClose"));
        QVERIFY(m_window->isVisible());
        QVERIFY(m_log->snapshotUnsaved());
    }

    void expiresAbandonedCheck()
    {
        prepare(6);
        QTRY_VERIFY_WITH_TIMEOUT(!m_log->snapshotCaptureBlocked(), 8000);
        QVERIFY(m_log->captureSnapshot());
        m_peer->write("close 6\nprepare 7\n");
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine(), QByteArray("blocked 7\n"));
        QVERIFY(m_window->isVisible());
    }

private:
    static CommunicationEventRecord eventRecord()
    {
        CommunicationEventRecord event;
        event.protocol = QStringLiteral("IEC104");
        event.channelId = QStringLiteral("client");
        event.severity = QStringLiteral("info");
        event.categoryKey = QStringLiteral("connection");
        event.summary = QStringLiteral("connected");
        return event;
    }

    void prepare(int generation)
    {
        m_peer->write("prepare " + QByteArray::number(generation) + '\n');
        expectReady(generation);
    }

    void expectReady(int generation)
    {
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine(), QByteArray("close-guard-v1\n"));
        QTRY_VERIFY(m_peer->canReadLine());
        QCOMPARE(m_peer->readLine(), "ready " + QByteArray::number(generation) + '\n');
        QVERIFY(m_log->snapshotCaptureBlocked());
    }

    QQmlEngine m_engine;
    QQmlComponent m_component{&m_engine};
    QScopedPointer<QQuickWindow> m_window;
    CommunicationLogController *m_log = nullptr;
    QLocalServer m_server;
    QScopedPointer<QLocalSocket> m_peer;
};

QTEST_MAIN(WorkbenchShutdownTest)
#include "tstworkbenchshutdown.moc"
