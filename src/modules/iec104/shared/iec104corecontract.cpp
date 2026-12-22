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
    case PointType::Counter: return QCoreApplication::translate("Iec104Shared", "遥脉");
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
    case PointType::Counter: break;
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
    case PointType::Counter: break;
    }
    return 0;
}

QString typeIdName(int typeId)
{
    // 名称来自 IEC 60870-5-101/104 的类型标识定义，属于协议术语，不做本地化。
    switch (typeId) {
    case 1: return QStringLiteral("M_SP_NA_1");
    case 2: return QStringLiteral("M_SP_TA_1");
    case 3: return QStringLiteral("M_DP_NA_1");
    case 4: return QStringLiteral("M_DP_TA_1");
    case 5: return QStringLiteral("M_ST_NA_1");
    case 6: return QStringLiteral("M_ST_TA_1");
    case 7: return QStringLiteral("M_BO_NA_1");
    case 8: return QStringLiteral("M_BO_TA_1");
    case 9: return QStringLiteral("M_ME_NA_1");
    case 10: return QStringLiteral("M_ME_TA_1");
    case 11: return QStringLiteral("M_ME_NB_1");
    case 12: return QStringLiteral("M_ME_TB_1");
    case 13: return QStringLiteral("M_ME_NC_1");
    case 14: return QStringLiteral("M_ME_TC_1");
    case 15: return QStringLiteral("M_IT_NA_1");
    case 16: return QStringLiteral("M_IT_TA_1");
    case 20: return QStringLiteral("M_PS_NA_1");
    case 21: return QStringLiteral("M_ME_ND_1");
    case 30: return QStringLiteral("M_SP_TB_1");
    case 31: return QStringLiteral("M_DP_TB_1");
    case 32: return QStringLiteral("M_ST_TB_1");
    case 33: return QStringLiteral("M_BO_TB_1");
    case 34: return QStringLiteral("M_ME_TD_1");
    case 35: return QStringLiteral("M_ME_TE_1");
    case 36: return QStringLiteral("M_ME_TF_1");
    case 37: return QStringLiteral("M_IT_TB_1");
    case 45: return QStringLiteral("C_SC_NA_1");
    case 46: return QStringLiteral("C_DC_NA_1");
    case 47: return QStringLiteral("C_RC_NA_1");
    case 48: return QStringLiteral("C_SE_NA_1");
    case 49: return QStringLiteral("C_SE_NB_1");
    case 50: return QStringLiteral("C_SE_NC_1");
    case 51: return QStringLiteral("C_BO_NA_1");
    case 58: return QStringLiteral("C_SC_TA_1");
    case 59: return QStringLiteral("C_DC_TA_1");
    case 60: return QStringLiteral("C_RC_TA_1");
    case 61: return QStringLiteral("C_SE_TA_1");
    case 62: return QStringLiteral("C_SE_TB_1");
    case 63: return QStringLiteral("C_SE_TC_1");
    case 64: return QStringLiteral("C_BO_TA_1");
    case 100: return QStringLiteral("C_IC_NA_1");
    case 101: return QStringLiteral("C_CI_NA_1");
    case 102: return QStringLiteral("C_RD_NA_1");
    case 103: return QStringLiteral("C_CS_NA_1");
    case 104: return QStringLiteral("C_TS_NA_1");
    case 105: return QStringLiteral("C_RP_NA_1");
    case 107: return QStringLiteral("C_TS_TA_1");
    default: return {};
    }
}

bool isStatusTypeId(int typeId)
{
    return typeId == 1 || typeId == 2 || typeId == 3 || typeId == 4
        || typeId == 30 || typeId == 31;
}

bool isDoublePointTypeId(int typeId)
{
    return typeId == 3 || typeId == 4 || typeId == 31;
}

QString causeOfTransmissionText(int cause)
{
    // 与 pointTypeText 一致：文案走共享上下文，客户端与日志导出使用同一份翻译。
    switch (cause) {
    case 1: return QCoreApplication::translate("Iec104Shared", "周期");
    case 2: return QCoreApplication::translate("Iec104Shared", "背景扫描");
    case 3: return QCoreApplication::translate("Iec104Shared", "自发");
    case 4: return QCoreApplication::translate("Iec104Shared", "初始化");
    case 5: return QCoreApplication::translate("Iec104Shared", "请求");
    case 6: return QCoreApplication::translate("Iec104Shared", "激活");
    case 7: return QCoreApplication::translate("Iec104Shared", "激活确认");
    case 8: return QCoreApplication::translate("Iec104Shared", "停止激活");
    case 9: return QCoreApplication::translate("Iec104Shared", "停止激活确认");
    case 10: return QCoreApplication::translate("Iec104Shared", "激活终止");
    case 11: return QCoreApplication::translate("Iec104Shared", "远方命令引起的返送");
    case 12: return QCoreApplication::translate("Iec104Shared", "当地命令引起的返送");
    case 13: return QCoreApplication::translate("Iec104Shared", "文件传输");
    case 20: return QCoreApplication::translate("Iec104Shared", "响应站召唤");
    case 37: return QCoreApplication::translate("Iec104Shared", "响应电能量总召唤");
    default: break;
    }
    if (cause >= 21 && cause <= 36) {
        return QCoreApplication::translate("Iec104Shared", "响应第 %1 组召唤")
            .arg(cause - 20);
    }
    return QString::number(cause);
}

QDateTime sampleTimestamp(const PowerComm::Iec104::Timestamp &timestamp)
{
    using PowerComm::Iec104::TimestampKind;
    if (timestamp.kind == TimestampKind::None || timestamp.invalid)
        return {};
    // CP24 只含分/秒/毫秒：沿用既有哨兵日期与 0 时，界面据此显示“无日期/小时”。
    const bool cp24 = timestamp.kind == TimestampKind::Cp24Time2a;
    const QDate date = cp24
        ? QDate(Cp24SentinelYear, Cp24SentinelMonth, Cp24SentinelDay)
        : timestamp.date;
    const QDateTime value(date, timestamp.time);
    return date.isValid() && timestamp.time.isValid() ? value : QDateTime();
}

QString doublePointText(int value)
{
    switch (value) {
    case 0: return QCoreApplication::translate("Iec104Shared", "中间态");
    case 1: return QCoreApplication::translate("Iec104Shared", "分");
    case 2: return QCoreApplication::translate("Iec104Shared", "合");
    case 3: return QCoreApplication::translate("Iec104Shared", "不确定");
    default: return {};
    }
}

}
