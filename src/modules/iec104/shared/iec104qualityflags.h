#pragma once

#include <QString>

// IEC 104 品质描述词（QDS）位定义的唯一解码入口：客户端实时数据模型、
// 服务端点表模型与客户端点详情弹窗都从这里取文本，避免位定义多处维护。
namespace Iec104Shared {

/// 命中的品质位名称，以“、”连接；quality 无已知位时返回空串。
QString qualityFlagText(quint8 quality);

/// 表格“质量”列文本：0 为“有效”，否则列出命中位；未知位回退为质量码。
QString qualityText(quint8 quality);

/// 累计量 BCR 的 SQ/CY/CA/IV 不是 QDS；序号始终显示。
QString counterQualityFlagText(quint8 bcr);
QString counterQualityText(quint8 bcr);

}
