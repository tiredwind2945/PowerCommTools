#include "iec104pointimporter.h"

#include "iec104corecontract.h"

#include <powercomm/data/parser/pointtableparser.h>
#include <powercomm/data/parser/rcdparser.h>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QtConcurrentRun>

#include <algorithm>

namespace {
// 点类型编号与 IOA 规则统一取自共享层的 Core 契约，避免导入逻辑里散落字面量。
constexpr int TypeYx = int(Iec104Shared::PointType::Yx);
constexpr int TypeYc = int(Iec104Shared::PointType::Yc);
constexpr int TypeYk = int(Iec104Shared::PointType::Yk);
constexpr int TypeYt = int(Iec104Shared::PointType::Yt);

template <typename Points, typename PointNo>
int inferredPointNoBase(const Points &points, PointNo pointNo)
{
    return std::any_of(points.cbegin(), points.cend(),
                       [pointNo](const auto &point) { return pointNo(point) == 0; })
        ? 0 : 1;
}
}

Iec104PointImporter::Iec104PointImporter(QObject *parent)
    : QObject(parent), m_watcher(this)
{
    connect(&m_watcher, &QFutureWatcher<Iec104PointImportResult>::finished, this, [this] {
        Iec104PointImportResult result;
        try { result = m_watcher.result(); }
        catch (...) { result.error = tr("点表解析异常，原表未修改。"); }
        const QPointer<Iec104PointImporter> alive(this);
        emit completed(result);
        if (!alive) return;
        m_loading = false;
        emit loadingChanged();
    });
}

bool Iec104PointImporter::load(const QUrl &url, const QString &encoding, int maximumPoints,
                               bool uniqueAcrossTypes, bool includeControls)
{
    if (m_loading) return false;
    m_loading = true;
    // Capture values only. Destroying the owner disconnects completion without
    // waiting for file I/O or leaving worker references to UI objects.
    m_watcher.setFuture(QtConcurrent::run([url, encoding, maximumPoints,
                                           uniqueAcrossTypes, includeControls] {
        if (!url.isLocalFile()) {
            Iec104PointImportResult result;
            result.error = tr("请选择本地 XLS、XLSX、CSV 或 RCD 点表。");
            return result;
        }
        return read(url.toLocalFile(), encoding, maximumPoints,
                    uniqueAcrossTypes, includeControls);
    }));
    emit loadingChanged();
    return true;
}

Iec104PointImportResult Iec104PointImporter::read(const QString &path,
                                                 const QString &encoding,
                                                 int maximumPoints, bool uniqueAcrossTypes,
                                                 bool includeControls)
{
    using namespace PowerComm::Data;
    Iec104PointImportResult output;
    if (maximumPoints < 1 || (encoding != QStringLiteral("UTF-8") && encoding != QStringLiteral("GB18030"))) {
        output.error = tr("导入参数无效。");
        return output;
    }
    const QFileInfo file(path);
    if (!file.isFile() || file.size() > 32 * 1024 * 1024) {
        output.error = tr("文件不存在或超过 32 MiB：%1").arg(file.fileName());
        return output;
    }
    const QString extension = file.suffix().toLower();
    const bool excelFile = extension == QStringLiteral("xls")
        || extension == QStringLiteral("xlsx");
    if (extension == QStringLiteral("rcd")) {
        RcdParser parser;
        const auto status = parser.parse(path);
        if (!status) {
            output.error = tr("%1：%2").arg(file.fileName(), status.error().message);
            return output;
        }
        QHash<quint64, int> rows;
        const auto appendRcdPoint = [&](int pointNo, int pointNoBase, int type,
                                        const QString &description,
                                        const QString &alias, const QString &reference,
                                        QVector<Iec104PointDefinition> &destination) {
            // RCD 没有独立的段起始地址字段，使用四遥默认基址。点号基准按每类
            // 数据独立判断；地址直接由原始点号计算，跳号自然保留为空洞。
            const qint64 ioa = qint64(Iec104Shared::fixedSegmentBaseForType(type))
                + pointNo - pointNoBase;
            if (pointNo < pointNoBase
                || ioa < Iec104Shared::MinimumIoa
                || ioa > Iec104Shared::fixedSegmentLimitForType(type)) {
                ++output.skippedRows;
                return;
            }
            QString name = description.trimmed();
            if (name.isEmpty()) name = alias.trimmed();
            if (name.isEmpty()) name = reference.trimmed();
            if (name.isEmpty()) name = tr("IOA %1").arg(ioa);
            if (name.size() > 80) name.truncate(80);
            Iec104PointDefinition definition{int(ioa), type, pointNo, name, {},
                tr("RCD 点号 %1").arg(pointNo)};
            const quint64 key = (uniqueAcrossTypes ? 0 : quint64(type) << 32) | quint64(ioa);
            const auto existing = rows.constFind(key);
            if (existing == rows.cend()) {
                rows.insert(key, destination.size());
                destination.append(std::move(definition));
            } else {
                destination[existing.value()] = std::move(definition);
                ++output.overwrittenRows;
            }
        };
        const int yxBase = inferredPointNoBase(parser.yxList(),
                                               [](const auto &point) { return point.yxNo; });
        const int ycBase = inferredPointNoBase(parser.ycList(),
                                               [](const auto &point) { return point.ycNo; });
        const int ykBase = inferredPointNoBase(parser.ykList(),
                                               [](const auto &point) { return point.ykNo; });
        const int ytBase = inferredPointNoBase(parser.ytList(),
                                               [](const auto &point) { return point.ytNo; });
        for (const auto &point : parser.yxList())
            appendRcdPoint(point.yxNo, yxBase, TypeYx, point.des, point.alias, point.reference,
                           output.points);
        for (const auto &point : parser.ycList())
            appendRcdPoint(point.ycNo, ycBase, TypeYc, point.des, point.alias, point.reference,
                           output.points);
        if (includeControls) {
            rows.clear();
            for (const auto &point : parser.ykList())
                appendRcdPoint(point.ykNo, ykBase, TypeYk, point.des, {}, point.reference,
                               output.controls);
            for (const auto &point : parser.ytList())
                appendRcdPoint(point.ytNo, ytBase, TypeYt, point.des, {}, point.reference,
                               output.controls);
            if (uniqueAcrossTypes && !output.controls.isEmpty()) {
                QSet<int> controlIoas;
                for (const auto &control : output.controls)
                    controlIoas.insert(control.ioa);
                QVector<Iec104PointDefinition> remainingPoints;
                remainingPoints.reserve(output.points.size());
                for (auto &point : output.points) {
                    if (controlIoas.contains(point.ioa))
                        ++output.overwrittenRows;
                    else
                        remainingPoints.append(std::move(point));
                }
                output.points = std::move(remainingPoints);
            }
        } else {
            output.ignoredControls = parser.ykList().size() + parser.ytList().size();
        }
        if (output.points.size() + output.controls.size() > maximumPoints) {
            output.points.clear();
            output.controls.clear();
            output.error = tr("导入点数超过上限 %1，原表未修改。").arg(maximumPoints);
        } else if (output.points.isEmpty() && output.controls.isEmpty()) {
            output.error = includeControls
                ? tr("未从 RCD 中找到可导入的遥信、遥测、遥控或遥调点。")
                : tr("未从 RCD 中找到可导入的遥信或遥测点。");
        }
        return output;
    }
    CsvPointTableOptions options;
    options.encoding = encoding.toLatin1();
    const auto parsed = PointTableParser::parse(path, options);
    if (!parsed) {
        const auto &error = parsed.error();
        output.error = tr("%1：%2").arg(file.fileName(), error.message);
        if (error.context.contains(QStringLiteral("position")))
            output.error += tr("（位置 / CSV 记录行 %1）").arg(error.context.value(QStringLiteral("position")).toLongLong());
        return output;
    }
    const auto &table = parsed.value();
    output.ignoredControls = includeControls ? 0 : table.ykPoints.size() + table.ytPoints.size();
    QHash<quint64, int> seenRows;
    QHash<quint64, QString> seenSources;
    const auto append = [&](const QList<XlsxPoint> &points, const XlsxSheetImportInfo &info,
                            int type, QVector<Iec104PointDefinition> &destination) {
        output.skippedRows += info.skippedRowCount();
        if (!excelFile && !points.isEmpty()
            && info.pointHeader.trimmed().compare(QStringLiteral("IOA"),
                                                  Qt::CaseInsensitive) != 0) {
            output.error = tr("CSV 地址列必须命名为 IOA，不能把“%1”作为绝对地址导入。")
                .arg(info.pointHeader.trimmed());
            return false;
        }
        const int pointNoBase = inferredPointNoBase(
            points, [](const XlsxPoint &point) { return point.id; });
        for (const auto &point : points) {
            const QString source = tr("%1，第 %2 行，点号 %3").arg(info.sheetName).arg(point.sourceRow).arg(point.id);
            qint64 ioa = point.id;
            if (excelFile) {
                // 表头明确声明的 104 起始地址优先；否则使用四遥默认分段基址。
                // 同一类型只要包含点号 0 就按 0 基计算，否则按 1 基计算。
                const bool hasDeclaredBase = point.startIoa > 0;
                const int baseIoa = hasDeclaredBase ? point.startIoa
                    : Iec104Shared::fixedSegmentBaseForType(type);
                ioa = qint64(baseIoa) + point.id - pointNoBase;
                const int maximumIoa = hasDeclaredBase ? Iec104Shared::MaximumIoa
                    : Iec104Shared::fixedSegmentLimitForType(type);
                if (point.id < pointNoBase || ioa > maximumIoa) {
                    ++output.skippedRows;
                    continue;
                }
            }
            if (ioa < Iec104Shared::MinimumIoa || ioa > Iec104Shared::MaximumIoa
                || point.signalName.trimmed().isEmpty()
                || point.signalName.size() > 80 || point.unit.size() > 16) {
                output.error = tr("%1：IOA 必须为 1–16777215，名称为 1–80 字，单位不超过 16 字。").arg(source);
                return false;
            }
            const quint64 key = (uniqueAcrossTypes ? 0 : quint64(type) << 32) | quint64(ioa);
            Iec104PointDefinition definition{int(ioa), type,
                                              excelFile ? point.id : -1,
                                              point.signalName.trimmed(),
                                              point.unit.trimmed(), source};
            if (seenRows.contains(key)) {
                if (!excelFile) {
                    output.error = tr("%1：IOA %2 重复，与 %3 冲突。整批未导入。")
                        .arg(source).arg(ioa).arg(seenSources.value(key));
                    return false;
                }
                destination[seenRows.value(key)] = std::move(definition);
                seenSources[key] = source;
                ++output.overwrittenRows;
                continue;
            }
            seenRows.insert(key, destination.size());
            seenSources.insert(key, source);
            destination.append(std::move(definition));
        }
        return true;
    };
    if (!append(table.yxPoints, table.yxInfo, TypeYx, output.points)
        || !append(table.ycPoints, table.ycInfo, TypeYc, output.points)) {
        output.points.clear();
        return output;
    }
    if (includeControls) {
        seenRows.clear();
        seenSources.clear();
        if (!append(table.ykPoints, table.ykInfo, TypeYk, output.controls)) {
            output.points.clear();
            output.controls.clear();
            return output;
        }
        if (!append(table.ytPoints, table.ytInfo, TypeYt, output.controls)) {
            output.points.clear();
            output.controls.clear();
            return output;
        }
        if (uniqueAcrossTypes && !output.controls.isEmpty()) {
            QSet<int> controlIoas;
            for (const auto &control : output.controls)
                controlIoas.insert(control.ioa);
            QVector<Iec104PointDefinition> remainingPoints;
            remainingPoints.reserve(output.points.size());
            for (auto &point : output.points) {
                if (controlIoas.contains(point.ioa))
                    ++output.overwrittenRows;
                else
                    remainingPoints.append(std::move(point));
            }
            output.points = std::move(remainingPoints);
        }
    }
    if (output.points.size() + output.controls.size() > maximumPoints) {
        output.points.clear();
        output.controls.clear();
        output.error = tr("导入点数超过上限 %1，原表未修改。").arg(maximumPoints);
    } else if (output.points.isEmpty() && output.controls.isEmpty()) {
        output.controls.clear();
        output.error = includeControls
            ? tr("未找到可导入的遥信、遥测、遥控或遥调点。")
            : tr("未找到可导入的遥信或遥测点；遥控点当前不接入。");
    }
    return output;
}
