#pragma once

#include <QDateTime>
#include <QString>

// 应用侧对 PowerCommCore 协议约定的唯一具名入口。此前这些约定散落在业务代码里用
// 魔法值表达（如 QDate(2000, 1, 1)、0x4000、整型 2/3/4），Core 调整时无法定位；
// 统一放这里便于逐条对照 Core 实现核查：
//  - 四遥类型编号（Core PointType：1 遥信 / 2 遥测 / 3 遥控 / 4 遥调）与显示文本；
//  - IOA 取值范围与工程 Excel 的遥测分段规则；
//  - CP24Time2a 时标哨兵（Core `src/iec104/README.md`：“CP24 缺失日期/小时，保留
//    占位日期 2000-01-01、小时 0 的接口约定”，实现见 `iec104codec.cpp`）。
namespace Iec104Shared {

/// 四遥类型编号，数值与 Core 的 PointType 一致，可直接与协议字段比较。
enum class PointType : int {
    Yx = 1, ///< 遥信
    Yc = 2, ///< 遥测
    Yk = 3, ///< 遥控
    Yt = 4, ///< 遥调
};

/// 类型编号转 int：点位模型等处用裸 int 保存四遥类型，比较与赋值统一经此转换，
/// 不再混用 <powercomm/common/pointtype.h> 的全局 PointType。
constexpr int toValue(PointType type) { return static_cast<int>(type); }

/// 四遥类型显示文本；未知编号返回空串。
QString pointTypeText(int type);

/// IOA 有效范围：协议为 24 位地址，0 是保留的无效值。
inline constexpr int MinimumIoa = 1;
inline constexpr int MaximumIoa = 0xFFFFFF;

/// 工程规则的遥测起始段：0x4000 之前是遥信地址段，遥测点号落在该段之前时
/// 按工程规则加上这个偏移（点表导入与点校验两处都按此约定）。
inline constexpr int AnalogSegmentStart = 0x4000;

/// 四遥固定分段基址（可选地址规则“固定分段”，现场工程惯例）：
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

/// 四遥类型在固定分段规则下的段基址；非四遥类型返回 0（无固定分段）。
int fixedSegmentBaseForType(int pointType);

/// 固定分段规则下该类型允许的最大 IOA（段上限，越段地址无效）。
int fixedSegmentLimitForType(int pointType);

}
