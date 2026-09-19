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

bool isCp24Timestamp(const QDateTime &timestamp)
{
    if (!timestamp.isValid())
        return false;
    return timestamp.date()
               == QDate(Cp24SentinelYear, Cp24SentinelMonth, Cp24SentinelDay)
        && timestamp.time().hour() == Cp24SentinelHour;
}

}
