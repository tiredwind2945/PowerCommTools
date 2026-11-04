#include "iec104qualityflags.h"

#include <QCoreApplication>
#include <QStringList>

namespace {
constexpr auto qualityContext = "Iec104QualityFlags";

struct QualityBit
{
    quint8 mask;
    const char *sourceText;
};

// 位序与 IEC 60870-5-101/104 品质描述词的显示顺序一致。
constexpr QualityBit qualityBits[] = {
    {0x80, QT_TRANSLATE_NOOP(qualityContext, "无效")},
    {0x40, QT_TRANSLATE_NOOP(qualityContext, "非当前值")},
    {0x20, QT_TRANSLATE_NOOP(qualityContext, "被替代")},
    {0x10, QT_TRANSLATE_NOOP(qualityContext, "被封锁")},
    {0x01, QT_TRANSLATE_NOOP(qualityContext, "溢出")},
};
}

namespace Iec104Shared {

QString qualityFlagText(quint8 quality)
{
    QStringList states;
    for (const auto &bit : qualityBits) {
        if (quality & bit.mask)
            states.append(QCoreApplication::translate(qualityContext, bit.sourceText));
    }
    return states.join(QStringLiteral("、"));
}

QString qualityText(quint8 quality)
{
    if (quality == 0)
        return QCoreApplication::translate(qualityContext, "有效");

    const QString flags = qualityFlagText(quality);
    if (!flags.isEmpty())
        return flags;
    return QCoreApplication::translate(qualityContext, "质量码 0x%1")
        .arg(quality, 2, 16, QLatin1Char('0'));
}

QString counterQualityFlagText(quint8 bcr)
{
    QStringList states{QCoreApplication::translate(qualityContext, "序号 %1").arg(bcr & 0x1f)};
    if (bcr & 0x20)
        states.append(QCoreApplication::translate(qualityContext, "进位"));
    if (bcr & 0x40)
        states.append(QCoreApplication::translate(qualityContext, "计数器调整"));
    if (bcr & 0x80)
        states.append(QCoreApplication::translate(qualityContext, "无效"));
    return states.join(QStringLiteral("、"));
}

QString counterQualityText(quint8 bcr)
{
    return QCoreApplication::translate(qualityContext, (bcr & 0x80) ? "无效" : "有效");
}

}
