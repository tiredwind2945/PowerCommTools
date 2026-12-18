#include "iec103mapping.h"

#include <powercomm/data/parser/pointtableparser.h>

#include <QFileInfo>
#include <QObject>
#include <QUrl>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace Iec103Mapping {
namespace {
constexpr qint64 MaximumBytes = 1024 * 1024;
constexpr int MaximumMappings = 5000;
constexpr int MaximumChannel = 127;
constexpr int MaximumName = 256;
constexpr int MaximumUnit = 64;

enum Column { Fun, Inf, Name, Channel, Scale, Unit, ColumnCount };

int recognizedColumn(const QString &label)
{
    const auto name = label.trimmed().normalized(QString::NormalizationForm_KC).toLower();
    if (name == QStringLiteral("fun")) return Fun;
    if (name == QStringLiteral("inf")) return Inf;
    if (name == QStringLiteral("名称") || name == QStringLiteral("name")) return Name;
    if (name == QStringLiteral("组内序号") || name == QStringLiteral("channel")) return Channel;
    if (name == QStringLiteral("倍率") || name == QStringLiteral("scale")) return Scale;
    if (name == QStringLiteral("单位") || name == QStringLiteral("unit")) return Unit;
    return -1;
}

bool allBlank(const QStringList &record)
{
    return std::all_of(record.cbegin(), record.cend(),
                       [](const QString &cell) { return cell.trimmed().isEmpty(); });
}

bool decimalInt(const QString &text, int minimum, int maximum, int *value)
{
    if (text.isEmpty() || !std::all_of(text.cbegin(), text.cend(), [](QChar ch) {
            return ch >= QLatin1Char('0') && ch <= QLatin1Char('9');
        }))
        return false;
    bool ok = false;
    const int parsed = text.toInt(&ok, 10);
    if (!ok || parsed < minimum || parsed > maximum)
        return false;
    *value = parsed;
    return true;
}

ReadResult failure(const QString &message, qsizetype record = 0)
{
    return {{}, record > 0
        ? QObject::tr("CSV 第 %1 条记录：%2").arg(record).arg(message)
        : message};
}
} // namespace

int key(int fun, int inf, int measurementIndex)
{
    if (fun < 0 || fun > 255 || inf < 0 || inf > 255
        || measurementIndex < -1 || measurementIndex >= MaximumChannel)
        return -1;
    return (fun << 16) | (inf << 8) | (measurementIndex + 1);
}

ReadResult read(const QUrl &url)
{
    const QString path = url.toLocalFile();
    if (!url.isLocalFile() || !url.host().isEmpty() || path.startsWith(QStringLiteral("//"))
        || path.startsWith(QStringLiteral("\\\\")))
        return failure(QObject::tr("请选择本地 CSV 点表。"));
    const QFileInfo file(path);
    if (!file.isFile() || file.suffix().compare(QStringLiteral("csv"), Qt::CaseInsensitive) != 0)
        return failure(QObject::tr("请选择现有的 CSV 文件。"));
    if (file.size() > MaximumBytes)
        return failure(QObject::tr("CSV 文件不能超过 1 MiB。"));

    const auto parsed = PowerComm::Data::CsvParser::readRows(file.filePath(), MaximumBytes);
    if (!parsed) {
        const auto &error = parsed.error();
        if (error.message == QStringLiteral("Invalid CSV encoding: UTF-8"))
            return failure(QObject::tr("CSV 不是有效的 UTF-8，请另存为 UTF-8 后重试。"));
        if (error.context.contains(QStringLiteral("position")))
            return failure(QObject::tr("CSV 引号格式错误或记录过长，请检查文件（字符位置 %1）。")
                .arg(error.context.value(QStringLiteral("position")).toLongLong() + 1));
        return failure(QObject::tr("无法读取 CSV：%1").arg(error.message));
    }

    const auto &records = parsed.value();
    qsizetype header = 0;
    while (header < records.size() && allBlank(records.at(header)))
        ++header;
    if (header == records.size())
        return failure(QObject::tr("CSV 没有表头或数据。"));

    std::array<qsizetype, ColumnCount> columns;
    columns.fill(-1);
    const auto &headers = records.at(header);
    for (qsizetype col = 0; col < headers.size(); ++col) {
        const int field = recognizedColumn(headers.at(col));
        if (field < 0)
            continue;
        if (columns[field] >= 0)
            return failure(QObject::tr("表头字段“%1”重复，请只保留一列。")
                .arg(headers.at(col).trimmed()), header + 1);
        columns[field] = col;
    }
    if (columns[Fun] < 0 || columns[Inf] < 0 || columns[Name] < 0)
        return failure(QObject::tr("必须包含 FUN、INF 和名称（或 name）列，使用逗号分隔。"), header + 1);

    QHash<int, Record> table;
    for (qsizetype i = header + 1; i < records.size(); ++i) {
        const auto &row = records.at(i);
        if (allBlank(row))
            continue;
        if (row.size() != headers.size())
            return failure(QObject::tr("列数与表头不一致。"), i + 1);
        if (table.size() >= MaximumMappings)
            return failure(QObject::tr("点表最多允许 %1 条映射。").arg(MaximumMappings), i + 1);

        const auto cell = [&](Column field) {
            return columns[field] < 0 ? QString() : row.at(columns[field]).trimmed();
        };
        int fun = 0;
        int inf = 0;
        int channel = 0;
        if (!decimalInt(cell(Fun), 0, 255, &fun))
            return failure(QObject::tr("FUN 必须是 0–255 的十进制整数。"), i + 1);
        if (!decimalInt(cell(Inf), 0, 255, &inf))
            return failure(QObject::tr("INF 必须是 0–255 的十进制整数。"), i + 1);
        const QString channelText = cell(Channel);
        if (!channelText.isEmpty() && !decimalInt(channelText, 1, MaximumChannel, &channel))
            return failure(QObject::tr("组内序号必须留空，或填 1–%1 的整数。")
                .arg(MaximumChannel), i + 1);

        Record entry{cell(Name), cell(Unit)};
        if (entry.name.isEmpty() || entry.name.size() > MaximumName || entry.name.contains(QChar::Null))
            return failure(QObject::tr("名称必填，最多 %1 字符且不能包含空字符。").arg(MaximumName), i + 1);
        if (entry.unit.size() > MaximumUnit || entry.unit.contains(QChar::Null))
            return failure(QObject::tr("单位最多 %1 字符且不能包含空字符。").arg(MaximumUnit), i + 1);
        const QString scaleText = cell(Scale);
        if (!scaleText.isEmpty()) {
            bool ok = false;
            entry.scale = scaleText.toDouble(&ok);
            if (!ok || !std::isfinite(entry.scale))
                return failure(QObject::tr("倍率必须是有限数字。"), i + 1);
        }

        const int address = key(fun, inf, channel - 1);
        if (table.contains(address)) {
            return failure(QObject::tr("FUN=%1、INF=%2、组内序号=%3 的映射重复。")
                .arg(fun).arg(inf).arg(channel == 0 ? QObject::tr("空") : QString::number(channel)), i + 1);
        }
        table.insert(address, std::move(entry));
    }
    if (table.isEmpty())
        return failure(QObject::tr("CSV 没有可导入的点位。"));
    return {std::move(table), {}};
}

} // namespace Iec103Mapping
