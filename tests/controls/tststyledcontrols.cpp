#include <QtTest>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>

class StyledControlsTest : public QObject
{
    Q_OBJECT
private slots:
    void appIconsCanBeCreated();
    void styledControlsPreserveInteraction();
    void compactComboMenuPreservesSelection();
    void remainingControlsPreserveInteraction();
};

void StyledControlsTest::appIconsCanBeCreated()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import PowerComm.Controls
        Item {
            AppIcon { objectName: "knownIcon"; name: "home"; iconSize: 24 }
            AppIcon { objectName: "unknownIcon"; name: "unknown"; iconSize: 18 }
            AppButton { objectName: "button"; iconName: "home" }
        }
    )", QUrl());
    QScopedPointer<QObject> owner(component.create());
    QVERIFY2(owner, qPrintable(component.errorString()));
    for (const QString &name : {QStringLiteral("knownIcon"), QStringLiteral("unknownIcon")}) {
        auto *icon = owner->findChild<QQuickItem *>(name);
        QVERIFY(icon);
        QVERIFY(icon->implicitWidth() > 0);
        QVERIFY(icon->implicitHeight() > 0);
    }
    QVERIFY(owner->findChild<QObject *>(QStringLiteral("button")));
}

void StyledControlsTest::styledControlsPreserveInteraction()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import QtQuick.Controls
        import PowerComm.Controls
        Rectangle {
            width: 520; height: 260; color: "#f3f8ff"
            AppCheckBox { objectName: "check"; x: 24; y: 24; text: "Auto response" }
            AppSwitch { objectName: "switch"; x: 24; y: 72; text: "Auto scroll" }
            AppComboBox {
                objectName: "combo"; x: 24; y: 120; width: 240
                model: [{label: "All data", key: "all"}, {label: "Status", key: "status"}]
                textRole: "label"; valueRole: "key"
            }
        }
    )", QUrl());
    QScopedPointer<QObject> owner(component.create());
    QVERIFY2(owner, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(owner.get());
    QQuickWindow window;
    window.resize(520, 260);
    item->setParentItem(window.contentItem());
    window.show();
    QTest::qWait(100);
    for (const QString &name : {QStringLiteral("check"), QStringLiteral("switch")}) {
        auto *control = owner->findChild<QQuickItem *>(name);
        QVERIFY(control);
        const QPoint point = control->mapToItem(item, QPointF(12, 16)).toPoint();
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(control->property("checked").toBool(), true);
        control->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(&window, Qt::Key_Space);
        QCOMPARE(control->property("checked").toBool(), false);
        control->setEnabled(false);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(control->property("checked").toBool(), false);
        control->setEnabled(true);
    }
    auto *check = owner->findChild<QQuickItem *>(QStringLiteral("check"));
    check->setProperty("tristate", true);
    check->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(&window, Qt::Key_Space);
    QCOMPARE(check->property("checkState").toInt(), int(Qt::PartiallyChecked));
    auto *combo = owner->findChild<QQuickItem *>(QStringLiteral("combo"));
    QVERIFY(combo);
    QCOMPARE(combo->property("currentValue").toString(), QStringLiteral("all"));
    combo->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(&window, Qt::Key_Down);
    QCOMPARE(combo->property("currentValue").toString(), QStringLiteral("status"));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(240, 136));
    QObject *popup = combo->property("popup").value<QObject *>();
    QVERIFY(popup);
    QTRY_VERIFY(popup->property("visible").toBool());
    check->setProperty("checkState", int(Qt::Checked));
    owner->findChild<QObject *>(QStringLiteral("switch"))->setProperty("checked", true);
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("styledcontrols.png")));
    QTest::keyClick(&window, Qt::Key_Escape);
    QTRY_VERIFY(!popup->property("visible").toBool());
    QCOMPARE(combo->property("currentValue").toString(), QStringLiteral("status"));
    combo->setProperty("model", QStringList());
    QCOMPARE(combo->property("count").toInt(), 0);
    QCOMPARE(combo->property("currentIndex").toInt(), -1);
    combo->setProperty("editable", true);
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 136));
    for (const char letter : QByteArray("test"))
        QTest::keyClick(&window, Qt::Key(letter - 'a' + Qt::Key_A));
    QCOMPARE(combo->property("editText").toString(), QStringLiteral("test"));
}

void StyledControlsTest::compactComboMenuPreservesSelection()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import PowerComm.Controls
        AppComboBox {
            x: 40; y: 16; width: 72; height: 28
            model: [{label: "9600", key: 9600}, {label: "19200", key: 19200},
                    {label: "115200", key: 115200}]
            textRole: "label"; valueRole: "key"
        }
    )", QUrl());
    QScopedPointer<QObject> owner(component.create());
    QVERIFY2(owner, qPrintable(component.errorString()));
    auto *combo = qobject_cast<QQuickItem *>(owner.get());
    QVERIFY(combo);
    QQuickWindow window;
    window.resize(340, 280);
    combo->setParentItem(window.contentItem());
    window.show();
    QSignalSpy activated(combo, SIGNAL(activated(int)));
    QVERIFY(activated.isValid());
    auto *popup = combo->property("popup").value<QObject *>();
    QVERIFY(popup);
    const QPoint trigger(99, 29);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, trigger);
    QTRY_VERIFY(popup->property("visible").toBool());
    QCOMPARE(combo->height(), 28.);
    QVERIFY(popup->property("width").toDouble() > combo->width());
    auto *list = popup->property("contentItem").value<QQuickItem *>();
    QVERIFY(list);
    auto *rows = list->property("contentItem").value<QQuickItem *>();
    QVERIFY(rows);
    QQuickItem *lastRow = nullptr;
    const auto rowMatches = [&] {
        for (auto *row : rows->childItems()) {
            if (row->property("text").toString() == QStringLiteral("115200"))
                return row;
        }
        return static_cast<QQuickItem *>(nullptr);
    };
    QTRY_VERIFY(lastRow = rowMatches());
    QCOMPARE(lastRow->height(), 32.);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
        lastRow->mapToScene(QPointF(20, lastRow->height() / 2)).toPoint());
    QTRY_VERIFY(!popup->property("visible").toBool());
    QCOMPARE(combo->property("currentValue").toInt(), 115200);
    QCOMPARE(activated.size(), 1);

    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, trigger);
    QTRY_VERIFY(popup->property("visible").toBool());
    QTest::keyClick(&window, Qt::Key_Up);
    QTest::keyClick(&window, Qt::Key_Return);
    QTRY_VERIFY(!popup->property("visible").toBool());
    QCOMPARE(combo->property("currentValue").toInt(), 19200);
    QCOMPARE(activated.size(), 2);
}

void StyledControlsTest::remainingControlsPreserveInteraction()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import QtQuick.Controls
        import PowerComm.Controls
        Rectangle {
            width: 600; height: 360; color: "#f3f8ff"
            AppTextField { objectName: "input"; x: 20; y: 20; width: 220; placeholderText: "Search" }
            AppToolButton { objectName: "tool"; x: 260; y: 20; text: "Action"; checkable: true }
            AppScrollBar { objectName: "scroll"; x: 570; y: 20; height: 180; orientation: Qt.Vertical; size: 0.2 }
            AppMenu {
                objectName: "menu"
                AppMenuItem { objectName: "menuitem"; text: "Copy" }
                AppMenuItem { text: "Unavailable"; enabled: false }
            }
            AppDialog {
                objectName: "dialog"; x: 40; y: 80; width: 360
                title: "Confirm action"
                standardButtons: Dialog.Ok | Dialog.Cancel
                Label { text: "Review the settings before continuing." }
            }
        }
    )", QUrl());
    QScopedPointer<QObject> owner(component.create());
    QVERIFY2(owner, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(owner.get());
    QQuickWindow window;
    window.resize(600, 360);
    item->setParentItem(window.contentItem());
    window.show();
    QTest::qWait(100);
    auto *input = owner->findChild<QQuickItem *>(QStringLiteral("input"));
    QVERIFY(input);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(50, 36));
    QTest::keyClick(&window, Qt::Key_A);
    QCOMPARE(input->property("text").toString(), QStringLiteral("a"));
    input->setProperty("readOnly", true);
    QTest::keyClick(&window, Qt::Key_B);
    QCOMPARE(input->property("text").toString(), QStringLiteral("a"));
    auto *tool = owner->findChild<QQuickItem *>(QStringLiteral("tool"));
    QVERIFY(tool);
    tool->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(&window, Qt::Key_Space);
    QVERIFY(tool->property("checked").toBool());
    tool->setEnabled(false);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(275, 35));
    QVERIFY(tool->property("checked").toBool());
    auto *scroll = owner->findChild<QQuickItem *>(QStringLiteral("scroll"));
    QVERIFY(scroll);
    QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, QPoint(575, 32));
    QTest::mouseMove(&window, QPoint(575, 130), 30);
    QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, QPoint(575, 130));
    QVERIFY(scroll->property("position").toReal() > 0);
    QVERIFY(scroll->property("position").toReal() <= 0.8);
    auto *menu = owner->findChild<QObject *>(QStringLiteral("menu"));
    auto *menuItem = owner->findChild<QObject *>(QStringLiteral("menuitem"));
    QVERIFY(menu && menuItem);
    QSignalSpy triggered(menuItem, SIGNAL(triggered()));
    QVERIFY(QMetaObject::invokeMethod(menu, "open"));
    QTRY_VERIFY(menu->property("visible").toBool());
    QTest::keyClick(&window, Qt::Key_Down);
    QTest::keyClick(&window, Qt::Key_Return);
    QTRY_COMPARE(triggered.count(), 1);
    auto *dialog = owner->findChild<QObject *>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QSignalSpy accepted(dialog, SIGNAL(accepted()));
    QSignalSpy rejected(dialog, SIGNAL(rejected()));
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("remainingcontrols.png")));
    QObject *footer = dialog->property("footer").value<QObject *>();
    QVERIFY(footer);
    QQuickItem *acceptButton = nullptr;
    QList<QQuickItem *> pending = qobject_cast<QQuickItem *>(footer)->childItems();
    while (!pending.isEmpty()) {
        auto *child = pending.takeLast();
        pending.append(child->childItems());
        if (child->property("text").toString() == QStringLiteral("OK"))
            acceptButton = child;
    }
    QVERIFY(acceptButton);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
        acceptButton->mapToItem(item, QPointF(acceptButton->width()/2, acceptButton->height()/2)).toPoint());
    QTRY_COMPARE(accepted.count(), 1);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QTest::keyClick(&window, Qt::Key_Escape);
    QTRY_COMPARE(rejected.count(), 1);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    const QString fonts = qEnvironmentVariable("WINDIR") + QStringLiteral("/Fonts/");
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("msyh.ttc"));
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("StyledControls"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    StyledControlsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tststyledcontrols.moc"
