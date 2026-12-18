#pragma once

#include <QString>

#include <cmath>
#include <cstring>

namespace ModbusShared {

// This is a display convention, not a protocol address heuristic.
inline int addressOffset(const QString &text, const QString &functionCode, bool reference)
{
    bool ok = false;
    const int value = text.trimmed().toInt(&ok, 10);
    const int base = !reference ? 0
        : functionCode == QStringLiteral("04") ? 30001
        : functionCode == QStringLiteral("02") ? 10001
        : functionCode == QStringLiteral("01") || functionCode == QStringLiteral("05")
              || functionCode == QStringLiteral("0F") ? 1 : 40001;
    return ok && value >= base && value - base <= 65535 ? value - base : -1;
}

inline int registerCount(const QString &type)
{
    if (type == QStringLiteral("UInt16") || type == QStringLiteral("Int16"))
        return 1;
    if (type == QStringLiteral("UInt32") || type == QStringLiteral("Int32")
        || type == QStringLiteral("Float32"))
        return 2;
    return 0;
}

inline QString decodeRegisters(quint16 first, quint16 second, const QString &type,
                               const QString &order, double scale)
{
    const int count = registerCount(type);
    if (!count || !std::isfinite(scale)
        || (order != QStringLiteral("ABCD") && order != QStringLiteral("CDAB")
            && order != QStringLiteral("BADC") && order != QStringLiteral("DCBA")))
        return QStringLiteral("—");
    if (order == QStringLiteral("BADC") || order == QStringLiteral("DCBA")) {
        first = quint16(first >> 8 | first << 8);
        second = quint16(second >> 8 | second << 8);
    }
    if (count == 2 && (order == QStringLiteral("CDAB") || order == QStringLiteral("DCBA"))) {
        const auto temp = first;
        first = second;
        second = temp;
    }

    const quint32 bits = (quint32(first) << 16) | second;
    double value;
    if (type == QStringLiteral("UInt16"))
        value = first;
    else if (type == QStringLiteral("Int16"))
        value = first < 0x8000U ? int(first) : int(first) - 0x10000;
    else if (type == QStringLiteral("UInt32"))
        value = bits;
    else if (type == QStringLiteral("Int32"))
        value = bits < 0x80000000U ? qint64(bits) : qint64(bits) - 0x100000000LL;
    else {
        static_assert(sizeof(float) == sizeof(bits), "32-bit float required");
        float decoded;
        std::memcpy(&decoded, &bits, sizeof(decoded));
        value = decoded;
    }
    const double scaled = value * scale;
    return std::isfinite(scaled) ? QString::number(scaled, 'g', 12) : QStringLiteral("—");
}

} // namespace ModbusShared
