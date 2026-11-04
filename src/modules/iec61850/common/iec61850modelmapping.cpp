#include "iec61850modelmapping.h"

#include "iec61850pointmodels.h"

namespace PowerCommTools::Iec61850 {

QString logicalNodeName(const PowerComm::Data::SclLogicalNodeInfo &node)
{
    return node.prefix + node.lnClass + node.inst;
}

QString pathWithSeparator(QString value, QChar separator)
{
    value.replace(QLatin1Char('.'), separator);
    return value;
}

QString logicalDeviceDomain(const PowerComm::Data::SclIedModel &ied,
                            const PowerComm::Data::SclLogicalDeviceInfo &logicalDevice)
{
    return logicalDevice.name.isEmpty() ? ied.name + logicalDevice.inst
                                        : logicalDevice.name;
}

QString logicalDeviceDomainForInst(const PowerComm::Data::SclIedModel &ied,
                                   const QString &ldInst)
{
    for (const auto &accessPoint : ied.accessPoints) {
        for (const auto &logicalDevice : accessPoint.logicalDevices) {
            if (logicalDevice.inst == ldInst)
                return logicalDeviceDomain(ied, logicalDevice);
        }
    }
    return ied.name + ldInst;
}

int categoryOf(const QString &fc, const QString &cdc)
{
    const QString upperFc = fc.toUpper();
    const QString upperCdc = cdc.toUpper();
    if (upperFc == QLatin1String("ST"))
        return Iec61850PointRow::TeleSignal;
    if (upperFc == QLatin1String("MX"))
        return Iec61850PointRow::Telemetry;
    if (upperFc == QLatin1String("SP") || upperFc == QLatin1String("SG")
        || upperCdc == QLatin1String("APC")) {
        return Iec61850PointRow::TeleAdjust;
    }
    if (upperFc == QLatin1String("CO"))
        return Iec61850PointRow::TeleControl;
    return -1;
}

bool ignoredAttribute(const PowerComm::Data::SclDataAttributeInfo &attribute)
{
    const QString type = attribute.basicType.toUpper();
    const QString leaf = attribute.path.section(QLatin1Char('.'), -1).toLower();
    return type == QLatin1String("STRUCT") || type == QLatin1String("QUALITY")
        || type == QLatin1String("TIMESTAMP") || type == QLatin1String("ENTRYTIME")
        || leaf == QLatin1String("q") || leaf == QLatin1String("t");
}

bool isPrimaryPointAttribute(int category,
                             const PowerComm::Data::SclDataAttributeInfo &attribute)
{
    if (ignoredAttribute(attribute))
        return false;
    const QString path = attribute.path.toLower();
    if (category == Iec61850PointRow::TeleSignal)
        return path.endsWith(QLatin1String("stval"))
            || path.endsWith(QLatin1String("general"));
    if (category == Iec61850PointRow::TeleControl)
        return path.endsWith(QLatin1String("ctlval"));
    if (category == Iec61850PointRow::TeleAdjust) {
        // setVal / ctlVal 可能出现在三层位置：
        //   1) DO 下直接声明（path == "setVal"）；
        //   2) Oper/SBOw 等结构里（path == "Oper.ctlVal"）；
        //   3) 自身是 AnalogueValue 结构，此时父项被 ignoredAttribute 丢弃，
        //      真正可写的是子项（path == "setVal.f" 或 "setVal.i"）。
        // 只判断 endsWith("setval") 会漏掉第 3 种；只判断 startsWith 会漏掉第 2 种。
        const auto matches = [&path](const QString &name) {
            const QString nested = QStringLiteral(".") + name;
            return path == name || path.endsWith(nested)
                || path.startsWith(name + QLatin1Char('.'));
        };
        return matches(QStringLiteral("setval")) || matches(QStringLiteral("ctlval"));
    }
    return true;
}

} // namespace PowerCommTools::Iec61850
