#include "iec104pointimporter.h"

#include <powercomm/data/parser/pointtableparser.h>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QtConcurrentRun>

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

bool Iec104PointImporter::load(const QUrl &url, bool useHeaderStart,
                               const QString &encoding, int maximumPoints,
                               bool uniqueAcrossTypes, bool includeControls)
{
    if (m_loading) return false;
    m_loading = true;
    // Capture values only. Destroying the owner disconnects completion without
    // waiting for file I/O or leaving worker references to UI objects.
    m_watcher.setFuture(QtConcurrent::run([url, useHeaderStart, encoding, maximumPoints,
                                           uniqueAcrossTypes, includeControls] {
        if (!url.isLocalFile()) {
            Iec104PointImportResult result;
            result.error = tr("请选择本地 XLS、XLSX 或 CSV 点表。");
            return result;
        }
        return read(url.toLocalFile(), useHeaderStart, encoding, maximumPoints,
                    uniqueAcrossTypes, includeControls);
    }));
    emit loadingChanged();
    return true;
}

Iec104PointImportResult Iec104PointImporter::read(const QString &path, bool useHeaderStart,
                                                 const QString &encoding, int maximumPoints,
                                                 bool uniqueAcrossTypes, bool includeControls)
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
    output.ignoredControls = table.ykPoints.size();
    if (table.yxPoints.size() + table.ycPoints.size() > maximumPoints) {
        output.error = tr("导入点数超过上限 %1，原表未修改。").arg(maximumPoints);
        return output;
    }
    QHash<quint64, QString> seen;
    const auto append = [&](const QList<XlsxPoint> &points, const XlsxSheetImportInfo &info, int type) {
        if (info.skippedRowCount() || info.candidateSheetCount > 1) {
            output.error = tr("%1：存在 %2 行无效数据或多个同类工作表，请修正后导入；不导入不完整点表。")
                .arg(info.sheetName).arg(info.skippedRowCount());
            return false;
        }
        for (const auto &point : points) {
            const QString source = tr("%1，第 %2 行，点号 %3").arg(info.sheetName).arg(point.sourceRow).arg(point.id);
            const qint64 ioa = useHeaderStart && point.startIoa > 0
                ? qint64(point.startIoa) + point.id - 1 : qint64(point.id);
            if (ioa < 1 || ioa > 0xffffff || (useHeaderStart && point.startIoa > 0 && point.id < 1)
                || point.signalName.trimmed().isEmpty() || point.signalName.size() > 80 || point.unit.size() > 16) {
                output.error = tr("%1：IOA 必须为 1–16777215，名称为 1–80 字，单位不超过 16 字。").arg(source);
                return false;
            }
            const quint64 key = (uniqueAcrossTypes ? 0 : quint64(type) << 32) | quint64(ioa);
            if (seen.contains(key)) {
                output.error = tr("%1：IOA %2 重复，与 %3 冲突。整批未导入。").arg(source).arg(ioa).arg(seen.value(key));
                return false;
            }
            seen.insert(key, source);
            output.points.append({int(ioa), type, point.signalName.trimmed(), point.unit.trimmed(), source});
        }
        return true;
    };
    if (!append(table.yxPoints, table.yxInfo, 1) || !append(table.ycPoints, table.ycInfo, 2)) {
        output.points.clear();
        return output;
    }
    if (includeControls) {
        seen.clear();
        if (table.ykPoints.size() > maximumPoints
            || !append(table.ykPoints, table.ykInfo, 3)) {
            output.points.clear();
            output.controls.clear();
            if (output.error.isEmpty())
                output.error = tr("遥控点超过上限 %1，原表未修改。").arg(maximumPoints);
            return output;
        }
        output.controls = output.points.mid(table.yxPoints.size() + table.ycPoints.size());
        output.points.resize(table.yxPoints.size() + table.ycPoints.size());
    }
    if (output.points.isEmpty()) {
        output.controls.clear();
        output.error = includeControls
            ? tr("未找到遥信或遥测反馈点；控制映射必须关联反馈点。")
            : tr("未找到可导入的遥信或遥测点；遥控点当前不接入。");
    }
    return output;
}
