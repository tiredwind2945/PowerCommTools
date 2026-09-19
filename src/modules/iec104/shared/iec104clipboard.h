#pragma once

#include <QString>

namespace Iec104Shared {

/// 写入系统剪贴板；无可用剪贴板时静默忽略。
void copyTextToClipboard(const QString &text);

}
