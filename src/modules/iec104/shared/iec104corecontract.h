#pragma once

#include <QDateTime>
#include <QString>

#include <powercomm/iec104/iec104types.h>

// 应用侧对 PowerCommCore 协议约定的唯一具名入口。此前这些约定散落在业务代码里用
// 魔法值表达（如 QDate(2000, 1, 1)、0x4000、整型 2/3/4），Core 调整时无法定位；
// 统一放这里便于逐条对照 Core 实现核查：
//  - 四遥类型编号（Core PointType：1 遥信 / 2 遥测 / 3 遥控 / 4 遥调）与显示文本；
//  - IOA 取值范围与工程 Excel 的遥测分段规则；
//  - CP24Time2a 时标哨兵（Core `src/iec104/README.md`：“CP24 缺失日期/小时，保留
//    占位日期 2000-01-01、小时 0 的接口约定”，实现见 `iec104codec.cpp`）。
namespace Iec104Shared {

/// 产品点表类型编号。四遥取值与 Core 的 PointType 一致。
enum class PointType : int {
    Yx = 1, ///< 遥信
    Yc = 2, ///< 遥测
    Yk = 3, ///< 遥控
    Yt = 4, ///< 遥调
    Counter = 5, ///< 遥脉（产品点表类型，使用 Core 的累计量 TypeID）
};

/// 类型编号转 int：点位模型等处用裸 int 保存四遥类型，比较与赋值统一经此转换，
/// 不再混用 <powercomm/common/pointtype.h> 的全局 PointType。
constexpr int toValue(PointType type) { return static_cast<int>(type); }

/// 点表类型显示文本；未知编号返回空串。
QString pointTypeText(int type);

/// IEC 104 IOA 的统一界面格式：24 位、6 位大写十六进制，例如 0x006001。
QString formatIoa(quint32 ioa);

/// IOA 列筛选同时匹配统一十六进制文本和十进制文本。
bool ioaMatchesFilter(quint32 ioa, const QString &filter);

/// IOA 有效范围：协议为 24 位地址，0 是保留的无效值。
inline constexpr int MinimumIoa = 1;
inline constexpr int MaximumIoa = 0xFFFFFF;

/// 遥测默认分段的历史边界常量；新点表导入统一使用
/// YcSegmentBase 参与 BaseIOA + rawPointNo 计算。
inline constexpr int AnalogSegmentStart = 0x4000;

/// Excel 未声明起始地址以及 RCD 导入时使用的四遥默认分段基址：
/// IOA = 段基址 + 点号（0 基点号）或 段基址 + 点号 - 1（1 基点号）。
/// 段区间固定为：遥信 [0x0001,0x4000]、遥测 [0x4001,0x6000]、
/// 遥控 [0x6001,0x6200]（512 点）、遥调 [0x6201,0xFFFF]；越段的点视为无效。
inline constexpr int YxSegmentBase = 0x0001;
inline constexpr int YcSegmentBase = 0x4001;
inline constexpr int YkSegmentBase = 0x6001;
inline constexpr int YtSegmentBase = 0x6201;
inline constexpr int FixedSegmentTop = 0xFFFF;

/// CP24Time2a 哨兵：Core 用该日期与 0 时表示“时标不含日期与小时”。
inline constexpr int Cp24SentinelYear = 2000;
inline constexpr int Cp24SentinelMonth = 1;
inline constexpr int Cp24SentinelDay = 1;
inline constexpr int Cp24SentinelHour = 0;

/// 判断时标是否为 Core 保留的 CP24 占位值（哨兵日期且 0 时）。
/// 界面不得把哨兵日期与小时当作装置上送的真实时间展示。
bool isCp24Timestamp(const QDateTime &timestamp);

/// 四遥类型的默认段基址；非四遥类型返回 0。
int fixedSegmentBaseForType(int pointType);

/// 使用默认分段时该类型允许的最大 IOA。
int fixedSegmentLimitForType(int pointType);

// ---------------------------------------------------------------------------
// 报文类型与数据点上下文（只用于显示，不参与协议编解码）
// ---------------------------------------------------------------------------

/// TypeID 的标准类型标识文本，例如 30 → M_SP_TB_1；未知返回空串。
QString typeIdName(int typeId);

/// TypeID 是否属于遥信（1/2/3/4/30/31）；双点类型单独判断，供四态显示使用。
bool isStatusTypeId(int typeId);
bool isDoublePointTypeId(int typeId);

/// 传送原因基础码文本，例如 3 → 自发、20 → 响应站召唤；未知码返回原始编号。
QString causeOfTransmissionText(int cause);

/// PointSample 的结构化时标转 QDateTime。
/// CP24 使用既有哨兵日期与 0 时（见 Cp24Sentinel*）；IV 置位或无时标时返回无效值，
/// 与 Core 为无时标类型给出的 QDateTime 语义一致。
QDateTime sampleTimestamp(const PowerComm::Iec104::Timestamp &timestamp);

/// 双点遥信原值文本：0 中间态、1 分、2 合、3 不确定；越界返回空串。
QString doublePointText(int value);

}
