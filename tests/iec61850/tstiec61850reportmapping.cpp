#include "iec61850reportmapping.h"

#include <QTest>

using PowerComm::Data::SclAccessPointModel;
using PowerComm::Data::SclDataAttributeInfo;
using PowerComm::Data::SclDataObjectInfo;
using PowerComm::Data::SclIedModel;
using PowerComm::Data::SclLogicalDeviceInfo;
using PowerComm::Data::SclLogicalNodeInfo;
using PowerComm::Data::SclModel;
using PowerComm::Iec61850::Quality;
using PowerComm::Iec61850::QualityValidity;
using PowerComm::Iec61850::ReportElement;
using PowerComm::Iec61850::ReportItem;
using PowerComm::Iec61850::UtcTime;
using PowerCommTools::Iec61850::mapReportMember;
using PowerCommTools::Iec61850::ReportMemberPlan;
using PowerCommTools::Iec61850::ReportMemberResolver;
using PowerCommTools::Iec61850::ReportMemberUpdate;

namespace {

SclDataAttributeInfo attribute(const QString &name, const QString &path,
                               const QString &basicType, const QString &fc)
{
    SclDataAttributeInfo info;
    info.name = name;
    info.path = path;
    info.basicType = basicType;
    info.fc = fc;
    return info;
}

SclDataObjectInfo object(const QString &name, const QString &cdc,
                         QVector<SclDataAttributeInfo> attributes)
{
    SclDataObjectInfo info;
    info.name = name;
    info.cdc = cdc;
    info.attributes = std::move(attributes);
    return info;
}

/// 一个 IED：GGIO1 下 Ind1（SPS：stVal/q/t）和 A（MV：mag.f/q/t/instMag.f）。
SclModel measurementModel()
{
    SclLogicalNodeInfo ln;
    ln.prefix = QString();
    ln.lnClass = QStringLiteral("GGIO");
    ln.inst = QStringLiteral("1");
    ln.dataObjects.append(object(QStringLiteral("Ind1"), QStringLiteral("SPS"),
        {attribute(QStringLiteral("stVal"), QStringLiteral("stVal"),
                   QStringLiteral("BOOLEAN"), QStringLiteral("ST")),
         attribute(QStringLiteral("q"), QStringLiteral("q"),
                   QStringLiteral("Quality"), QStringLiteral("ST")),
         attribute(QStringLiteral("t"), QStringLiteral("t"),
                   QStringLiteral("Timestamp"), QStringLiteral("ST"))}));
    ln.dataObjects.append(object(QStringLiteral("A"), QStringLiteral("MV"),
        {attribute(QStringLiteral("mag"), QStringLiteral("mag"),
                   QStringLiteral("Struct"), QStringLiteral("MX")),
         attribute(QStringLiteral("f"), QStringLiteral("mag.f"),
                   QStringLiteral("FLOAT32"), QStringLiteral("MX")),
         attribute(QStringLiteral("q"), QStringLiteral("q"),
                   QStringLiteral("Quality"), QStringLiteral("MX")),
         attribute(QStringLiteral("t"), QStringLiteral("t"),
                   QStringLiteral("Timestamp"), QStringLiteral("MX")),
         attribute(QStringLiteral("instMag"), QStringLiteral("instMag"),
                   QStringLiteral("Struct"), QStringLiteral("MX")),
         attribute(QStringLiteral("f"), QStringLiteral("instMag.f"),
                   QStringLiteral("FLOAT32"), QStringLiteral("MX"))}));

    SclLogicalDeviceInfo logicalDevice;
    logicalDevice.inst = QStringLiteral("LD0");
    logicalDevice.logicalNodes.append(ln);

    SclAccessPointModel accessPoint;
    accessPoint.name = QStringLiteral("S1");
    accessPoint.logicalDevices.append(logicalDevice);

    SclIedModel ied;
    ied.name = QStringLiteral("IED1");
    ied.accessPoints.append(accessPoint);

    SclModel model;
    model.ieds.append(ied);
    return model;
}

QVector<QString> references()
{
    return {QStringLiteral("IED1LD0/GGIO1$ST$Ind1$stVal"),
            QStringLiteral("IED1LD0/GGIO1$MX$A$mag$f"),
            QStringLiteral("IED1LD0/GGIO1$MX$A$instMag$f")};
}

ReportElement element(quint8 tag, const QVariant &value)
{
    ReportElement item;
    item.tag = tag;
    item.value = value;
    return item;
}

ReportElement qualityElement(quint8 raw)
{
    ReportElement item;
    item.tag = 0x84;
    item.value = QStringLiteral("%1").arg(raw);
    Quality quality;
    quality.validity = QualityValidity::Questionable;
    quality.test = true;
    quality.encoded = QByteArray::fromHex("03c038");
    item.quality = quality;
    return item;
}

ReportElement timeElement()
{
    ReportElement item;
    item.tag = 0x91;
    UtcTime time;
    time.absoluteUtc = QDateTime::fromMSecsSinceEpoch(1500).toUTC();
    time.clockFailure = true;
    time.clockNotSynchronized = true;
    item.utcTime = time;
    item.value = time.absoluteUtc;
    return item;
}

} // namespace

class Iec61850ReportMappingTest : public QObject
{
    Q_OBJECT

private slots:
    void resolvesDiameterValueMember();
    void splitsNestedSdoBySclOrder();
    void mergesQualityMemberIntoDataObject();
    void splitsStructureBySclOrder();
    void rejectsStructureSizeMismatch();
    void rejectsStructureTypeMismatch();
    void rejectsUnexpandedStructure();
    void reportsUnknownMember();
};

void Iec61850ReportMappingTest::resolvesDiameterValueMember()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$ST$Ind1$stVal"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Value);
    QCOMPARE(plan.pointRow, 0);
}

void Iec61850ReportMappingTest::splitsNestedSdoBySclOrder()
{
    // SDO 嵌套：doName 在 SCL 里用点分，报文里用 $ 分隔，叶子仍按声明顺序对齐。
    SclLogicalNodeInfo ln;
    ln.lnClass = QStringLiteral("GGIO");
    ln.inst = QStringLiteral("1");
    ln.dataObjects.append(object(QStringLiteral("Pos"), QStringLiteral("DPC"),
        {attribute(QStringLiteral("stVal"), QStringLiteral("sub.stVal"),
                   QStringLiteral("BOOLEAN"), QStringLiteral("ST")),
         attribute(QStringLiteral("q"), QStringLiteral("sub.q"),
                   QStringLiteral("Quality"), QStringLiteral("ST")),
         attribute(QStringLiteral("t"), QStringLiteral("sub.t"),
                   QStringLiteral("Timestamp"), QStringLiteral("ST"))}));
    SclLogicalDeviceInfo logicalDevice;
    logicalDevice.inst = QStringLiteral("LD0");
    logicalDevice.logicalNodes.append(ln);
    SclAccessPointModel accessPoint;
    accessPoint.name = QStringLiteral("S1");
    accessPoint.logicalDevices.append(logicalDevice);
    SclIedModel ied;
    ied.name = QStringLiteral("IED1");
    ied.accessPoints.append(accessPoint);
    SclModel model;
    model.ieds.append(ied);

    ReportMemberResolver resolver(model,
        {QStringLiteral("IED1LD0/GGIO1$ST$Pos$sub$stVal")});
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                    QStringLiteral("GGIO1$ST$Pos$sub"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Structure);
    QCOMPARE(plan.leaves.size(), 3);
    QCOMPARE(plan.leaves.at(0).pointRow, 0);
    QCOMPARE(plan.leaves.at(1).target, ReportMemberPlan::Leaf::Target::Quality);
    QCOMPARE(plan.leaves.at(2).target, ReportMemberPlan::Leaf::Target::Time);
}

void Iec61850ReportMappingTest::mergesQualityMemberIntoDataObject()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    // q 属于数据对象：A 下的 mag.f 与 instMag.f 都要更新，而不是要求点表有 $q 行。
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$MX$A$q"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Metadata);
    QCOMPARE(plan.metadataRows, QVector<int>({1, 2}));

    ReportItem item;
    item.quality = Quality{};
    item.quality->validity = QualityValidity::Good;
    const ReportMemberUpdate update = mapReportMember(plan, item);
    QVERIFY2(update.unsupportedReason.isEmpty(), qPrintable(update.unsupportedReason));
    QVERIFY(update.quality.has_value());
    QCOMPARE(update.metadataRows, QVector<int>({1, 2}));
}

void Iec61850ReportMappingTest::splitsStructureBySclOrder()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$MX$A"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Structure);
    QCOMPARE(plan.leaves.size(), 4);
    QCOMPARE(plan.leaves.at(0).target, ReportMemberPlan::Leaf::Target::PointValue);
    QCOMPARE(plan.leaves.at(0).pointRow, 1);
    QCOMPARE(plan.leaves.at(1).target, ReportMemberPlan::Leaf::Target::Quality);
    QCOMPARE(plan.leaves.at(2).target, ReportMemberPlan::Leaf::Target::Time);
    QCOMPARE(plan.leaves.at(3).target, ReportMemberPlan::Leaf::Target::PointValue);
    QCOMPARE(plan.leaves.at(3).pointRow, 2);
    QCOMPARE(plan.metadataRows, QVector<int>({1, 2}));

    ReportItem item;
    item.elements = {element(0x87, 1.5), qualityElement(0xc0), timeElement(),
                     element(0x87, 2.5)};
    const ReportMemberUpdate update = mapReportMember(plan, item);
    QVERIFY2(update.unsupportedReason.isEmpty(), qPrintable(update.unsupportedReason));
    QCOMPARE(update.values.size(), 2);
    QCOMPARE(update.values.at(0).pointRow, 1);
    QCOMPARE(update.values.at(0).value.toDouble(), 1.5);
    QCOMPARE(update.values.at(1).pointRow, 2);
    QVERIFY(update.quality.has_value());
    QVERIFY(update.quality->test);
    QVERIFY(update.utcTime.has_value());
    QVERIFY(update.utcTime->clockFailure);
    QCOMPARE(update.metadataRows, QVector<int>({1, 2}));
}

void Iec61850ReportMappingTest::rejectsStructureSizeMismatch()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$ST$Ind1"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Structure);
    ReportItem item;
    item.elements = {element(0x83, true), qualityElement(0xc0)};
    const ReportMemberUpdate update = mapReportMember(plan, item);
    QVERIFY(update.values.isEmpty());
    QVERIFY2(update.unsupportedReason.contains(QStringLiteral("期望 3 项")),
             qPrintable(update.unsupportedReason));
}

void Iec61850ReportMappingTest::rejectsStructureTypeMismatch()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$ST$Ind1"));
    ReportItem item;
    // stVal 声明为 BOOLEAN，实际是浮点：SCL 与装置模型不一致，不得按位置硬写。
    item.elements = {element(0x87, 1.0), qualityElement(0xc0), timeElement()};
    const ReportMemberUpdate update = mapReportMember(plan, item);
    QVERIFY(update.values.isEmpty());
    QVERIFY2(update.unsupportedReason.contains(QStringLiteral("类型")),
             qPrintable(update.unsupportedReason));
}

void Iec61850ReportMappingTest::rejectsUnexpandedStructure()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO1$ST$Ind1"));
    // 含数组时 Core 不展开元素：值仍是 QVariantList，但无法确定位置含义。
    ReportItem item;
    item.value = QVariantList{true, QStringLiteral("03c038")};
    const ReportMemberUpdate update = mapReportMember(plan, item);
    QVERIFY(update.values.isEmpty());
    QVERIFY2(update.unsupportedReason.contains(QStringLiteral("结构未展开")),
             qPrintable(update.unsupportedReason));
}

void Iec61850ReportMappingTest::reportsUnknownMember()
{
    const SclModel model = measurementModel();
    ReportMemberResolver resolver(model, references());
    const ReportMemberPlan plan = resolver.resolve(QStringLiteral("IED1LD0"),
                                                   QStringLiteral("GGIO9$ST$Nope"));
    QCOMPARE(plan.kind, ReportMemberPlan::Kind::Unsupported);
    QVERIFY(!plan.reason.isEmpty());
}

QTEST_GUILESS_MAIN(Iec61850ReportMappingTest)
#include "tstiec61850reportmapping.moc"
