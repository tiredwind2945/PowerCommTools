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
    if (category == Iec61850PointRow::TeleAdjust)
        return path.endsWith(QLatin1String("setval"))
            || path.endsWith(QLatin1String("ctlval"));
    return true;
}

} // namespace PowerCommTools::Iec61850
