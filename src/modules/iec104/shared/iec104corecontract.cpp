#include "iec104corecontract.h"

#include <QCoreApplication>
#include <QDate>

namespace Iec104Shared {

QString pointTypeText(int type)
{
    // 四遥名称的翻译上下文固定在 Iec104Shared：客户端与服务端共用这一份映射，
    // 不再各自在模型上下文里维护同名条目。
    switch (static_cast<PointType>(type)) {
    case PointType::Yx: return QCoreApplication::translate("Iec104Shared", "遥信");
    case PointType::Yc: return QCoreApplication::translate("Iec104Shared", "遥测");
    case PointType::Yk: return QCoreApplication::translate("Iec104Shared", "遥控");
    case PointType::Yt: return QCoreApplication::translate("Iec104Shared", "遥调");
    }
    return {};
}

QString formatIoa(quint32 ioa)
{
    const QString digits = QString::number(ioa, 16)
        .rightJustified(6, QLatin1Char('0')).toUpper();
    return QStringLiteral("0x") + digits;
}

bool ioaMatchesFilter(quint32 ioa, const QString &filter)
{
    const QString text = filter.trimmed();
    return text.isEmpty()
        || formatIoa(ioa).contains(text, Qt::CaseInsensitive)
        || QString::number(ioa).contains(text, Qt::CaseInsensitive);
}

bool isCp24Timestamp(const QDateTime &timestamp)
{
    if (!timestamp.isValid())
        return false;
    return timestamp.date()
               == QDate(Cp24SentinelYear, Cp24SentinelMonth, Cp24SentinelDay)
        && timestamp.time().hour() == Cp24SentinelHour;
}

int fixedSegmentBaseForType(int pointType)
{
    switch (static_cast<PointType>(pointType)) {
    case PointType::Yx: return YxSegmentBase;
    case PointType::Yc: return YcSegmentBase;
    case PointType::Yk: return YkSegmentBase;
    case PointType::Yt: return YtSegmentBase;
    }
    return 0;
}

int fixedSegmentLimitForType(int pointType)
{
    switch (static_cast<PointType>(pointType)) {
    case PointType::Yx: return YcSegmentBase - 1;
    case PointType::Yc: return YkSegmentBase - 1;
    case PointType::Yk: return YtSegmentBase - 1;
    case PointType::Yt: return FixedSegmentTop;
    }
    return 0;
}

}
