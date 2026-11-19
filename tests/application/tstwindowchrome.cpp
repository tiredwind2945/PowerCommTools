#include "windowchrome.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

class WindowChromeTest : public QObject
{
    Q_OBJECT

private slots:
    void tracksMouseEventScreenCoordinates();
    void switchesWindowsSafely();
    void updatesGeometryTogether();
    void resizeUsesMouseEventScreenCoordinates();
    void togglesMaximizedState();
};

void WindowChromeTest::tracksMouseEventScreenCoordinates()
{
    QQuickWindow window;
    WindowChrome chrome;
    chrome.setWindow(&window);

    const auto sendMouseEvent = [&window](QEvent::Type type, const QPointF &local,
                                         const QPointF &global, Qt::MouseButtons buttons) {
        QMouseEvent event(type, local, global,
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          buttons, Qt::NoModifier);
        QCoreApplication::sendEvent(&window, &event);
    };

    sendMouseEvent(QEvent::MouseButtonPress, QPointF(20, 10), QPointF(420, 810),
                   Qt::LeftButton);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF(420, 810));
    QCOMPARE(chrome.pointerWindowGeometry().topLeft(), QPointF(400, 800));

    // Local positions may be based on an earlier window geometry when X11
    // processes a remote move asynchronously.
    sendMouseEvent(QEvent::MouseMove, QPointF(-180, 12), QPointF(425, 812),
                   Qt::LeftButton);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF(425, 812));

    sendMouseEvent(QEvent::MouseButtonRelease, QPointF(-180, 12), QPointF(425, 812),
                   Qt::NoButton);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF(425, 812));
}

void WindowChromeTest::switchesWindowsSafely()
{
    QQuickWindow first;
    QQuickWindow second;
    WindowChrome chrome;
    chrome.setWindow(&first);
    chrome.setWindow(&second);

    QMouseEvent oldEvent(QEvent::MouseMove, QPointF(1, 2), QPointF(100, 200),
                         Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&first, &oldEvent);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF());

    QMouseEvent currentEvent(QEvent::MouseMove, QPointF(1, 2), QPointF(-50, 300),
                             Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&second, &currentEvent);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF(-50, 300));

    chrome.setWindow(nullptr);
    chrome.setWindowGeometry(QRect(1, 2, 3, 4));
    QCoreApplication::sendEvent(&second, &oldEvent);
    QCOMPARE(chrome.pointerGlobalPosition(), QPointF(-50, 300));
}

void WindowChromeTest::updatesGeometryTogether()
{
    QQuickWindow window;
    WindowChrome chrome;
    chrome.setWindow(&window);
    chrome.setWindowGeometry(QRect(30, 40, 700, 500));
    QCOMPARE(window.geometry(), QRect(30, 40, 700, 500));
    chrome.setWindowGeometry(QRect(-20, 60, 640, 480));
    QCOMPARE(window.geometry(), QRect(-20, 60, 640, 480));
}

void WindowChromeTest::resizeUsesMouseEventScreenCoordinates()
{
    QQuickWindow window;
    window.setGeometry(50, 60, 300, 200);
    WindowChrome chrome;
    chrome.setWindow(&window);

    QQmlEngine engine;
    QQmlComponent titleComponent(&engine);
    titleComponent.setData(R"(
        import QtQuick
        Item {
            id: titleBar
            property int dragActivations: 0
            width: 300
            height: 46
            DragHandler {
                target: null
                onActiveChanged: if (active) ++titleBar.dragActivations
            }
        }
    )", QUrl());
    QScopedPointer<QObject> titleObject(titleComponent.create());
    QVERIFY2(titleObject, qPrintable(titleComponent.errorString()));
    auto *titleBar = qobject_cast<QQuickItem *>(titleObject.get());
    QVERIFY(titleBar);
    titleBar->setParentItem(window.contentItem());

    QQmlComponent component(&engine, QUrl::fromLocalFile(
        QStringLiteral(WINDOW_RESIZE_HANDLES_FILE)));
    QScopedPointer<QObject> object(component.createWithInitialProperties({
        {QStringLiteral("targetWindow"), QVariant::fromValue(&window)},
        {QStringLiteral("chrome"), QVariant::fromValue(&chrome)}
    }));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *handles = qobject_cast<QQuickItem *>(object.get());
    QVERIFY(handles);
    handles->setParentItem(window.contentItem());
    handles->setSize(QSizeF(window.size()));
    window.show();
    QTRY_VERIFY(window.isExposed());

    QMouseEvent press(QEvent::MouseButtonPress, QPointF(298, 100), QPointF(348, 160),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &press);
    QMouseEvent move(QEvent::MouseMove, QPointF(308, 100), QPointF(378, 160),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &move);
    QTRY_COMPARE(window.width(), 330);
    QCOMPARE(window.height(), 200);
    QCOMPARE(window.position(), QPoint(50, 60));
    // The final pointer position can arrive only with the release event.
    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(316, 100), QPointF(386, 160),
                        Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &release);
    QTRY_COMPARE(window.width(), 338);

    handles->setWidth(window.width());
    window.setMinimumWidth(290);
    QMouseEvent leftPress(QEvent::MouseButtonPress, QPointF(1, 100), QPointF(51, 160),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &leftPress);
    QMouseEvent leftMove(QEvent::MouseMove, QPointF(101, 100), QPointF(151, 160),
                         Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &leftMove);
    QTRY_COMPARE(window.width(), 290);
    QCOMPARE(window.x(), 98);
    QCOMPARE(window.height(), 200);
    QMouseEvent leftRelease(QEvent::MouseButtonRelease, QPointF(101, 100), QPointF(151, 160),
                            Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &leftRelease);

    handles->setWidth(window.width());
    QMouseEvent topPress(QEvent::MouseButtonPress, QPointF(100, 2), QPointF(198, 62),
                         Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &topPress);
    QMouseEvent topMove(QEvent::MouseMove, QPointF(100, 32), QPointF(198, 92),
                        Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &topMove);
    QTRY_COMPARE(window.y(), 90);
    QCOMPARE(window.height(), 170);
    QCOMPARE(titleBar->property("dragActivations").toInt(), 0);
    QMouseEvent topRelease(QEvent::MouseButtonRelease, QPointF(100, 32), QPointF(198, 92),
                           Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&window, &topRelease);
}

void WindowChromeTest::togglesMaximizedState()
{
    WindowChrome chrome;
    chrome.toggleMaximized();

    QQuickWindow window;
    window.setGeometry(30, 40, 640, 480);
    chrome.setWindow(&window);
    window.show();
    QTRY_VERIFY(window.isExposed());
    chrome.toggleMaximized();
    QTRY_COMPARE(window.windowState(), Qt::WindowMaximized);
    chrome.toggleMaximized();
    QTRY_COMPARE(window.windowState(), Qt::WindowNoState);
}

QTEST_MAIN(WindowChromeTest)
#include "tstwindowchrome.moc"
