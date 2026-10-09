#include "iec61850clientcontroller.h"

#include <QFile>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class Iec61850ClientPageTest : public QObject
{
    Q_OBJECT

private slots:
    void refreshesPreviewWhenCategoryAndModelChange();
};

void Iec61850ClientPageTest::refreshesPreviewWhenCategoryAndModelChange()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Pos" type="D"/></LNodeType><DOType id="D" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    const auto load = [&](const QByteArray &contents) {
        QFile file(directory.filePath(QStringLiteral("model.scd")));
        if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size())
            return false;
        file.close();
        controller->openModel(QUrl::fromLocalFile(file.fileName()));
        return true;
    };
    const auto pageMap = [&](const char *property) {
        const QVariant value = page->property(property);
        return value.metaType().id() == qMetaTypeId<QJSValue>()
            ? value.value<QJSValue>().toVariant().toMap() : value.toMap();
    };
    QVERIFY(load(model));
    QTRY_VERIFY(!controller->loading());
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_VERIFY(pageMap("controlPreview").value(QStringLiteral("valid")).toBool());
    QCOMPARE(pageMap("controlPreview").value(QStringLiteral("domain")).toString(),
             QStringLiteral("IED1LD0"));

    // 点值通知刷新详情，但不能让持续更新的值使遥控确认失效。
    const QVariantMap previewBeforeValue = pageMap("controlPreview");
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller->pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    const auto *point = points->row(proxy->mapToSource(proxy->index(0, 0)).row());
    QVERIFY(point);
    points->setValue(point->accessPoint, point->domain, point->reference, true,
                     QDateTime::currentDateTimeUtc());
    QCOMPARE(controller->pointDetails(0).value(QStringLiteral("value")).toString(),
             QStringLiteral("true"));
    controller->pointsChanged();
    QTRY_COMPARE(pageMap("selectedPointDetails").value(QStringLiteral("value")).toString(),
                 QStringLiteral("true"));
    QCOMPARE(pageMap("controlPreview"), previewBeforeValue);

    QVERIFY(load(QByteArray(model).replace("IED1", "IED2")));
    QTRY_VERIFY(!controller->loading());
    QTRY_COMPARE(pageMap("controlPreview").value(QStringLiteral("domain")).toString(),
                 QStringLiteral("IED2LD0"));
    controller->setCategory(Iec61850PointRow::Telemetry);
    QTRY_VERIFY(!pageMap("controlPreview").value(QStringLiteral("valid")).toBool());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Iec61850ClientPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec61850clientpage.moc"
