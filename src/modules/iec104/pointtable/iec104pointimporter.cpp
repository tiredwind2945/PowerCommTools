#include "iec104pointimporter.h"

#include "iec104corecontract.h"

#include <powercomm/data/parser/pointtableparser.h>
#include <powercomm/data/parser/rcdparser.h>
#include <powercomm/data/parser/xlsxparser.h>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QCryptographicHash>
#include <QHash>
#include <QPointer>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <QUuid>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>

namespace {
constexpr int TypeYx = int(Iec104Shared::PointType::Yx);
constexpr int TypeYc = int(Iec104Shared::PointType::Yc);
constexpr int TypeYk = int(Iec104Shared::PointType::Yk);
constexpr int TypeYt = int(Iec104Shared::PointType::Yt);
constexpr int TypeCounter = int(Iec104Shared::PointType::Counter);
constexpr int QuickCounterSegmentBase = 0x10001;
// Core 以通用 CSV 分类字段保留这个 IEC104 点表标记。
const auto CounterCategory = QStringLiteral("IEC104_COUNTER");

template <typename Points, typename PointNo>
int inferredPointNoBase(const Points &points, PointNo pointNo)
{
    return std::any_of(points.cbegin(), points.cend(),
                       [pointNo](const auto &point) { return pointNo(point) == 0; })
        ? 0 : 1;
}

QString formatBaseInfo(const Iec104PointBaseInfo &info)
{
    if (info.count == 0)
        return {};
    if (info.base < 0)
        return QCoreApplication::translate("Iec104PointImporter", "%1:绝对 IOA，%2点")
            .arg(info.typeLabel).arg(info.count);
    QString s = QCoreApplication::translate("Iec104PointImporter", "%1:%2基").arg(info.typeLabel).arg(info.base);
    if (info.hasDeclaredStartIoa)
        s += QCoreApplication::translate("Iec104PointImporter", "(表头%1)").arg(info.declaredStartIoa);
    else
        s += QCoreApplication::translate("Iec104PointImporter", "(默认分段)");
    s += QCoreApplication::translate("Iec104PointImporter", "%1点").arg(info.count);
    return s;
}
}

Iec104PointImporter::Iec104PointImporter(QObject *parent)
    : QObject(parent), m_watcher(this), m_saveWatcher(this)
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
    connect(&m_saveWatcher, &QFutureWatcher<QString>::finished, this, [this] {
        QString error;
        try { error = m_saveWatcher.result(); }
        catch (...) { error = tr("示例点表保存异常。"); }
        m_saving = false;
        emit exampleSaved(error.isEmpty(), error.isEmpty() ? tr("示例点表已保存。") : error);
    });
}

QString Iec104PointImporter::examplePath()
{
    return QStringLiteral(":/iec104/iec104example.csv");
}

QString Iec104PointImporter::exampleName()
{
    return tr("IEC104 标准示例点表");
}

bool Iec104PointImporter::loadExample(int maximumPoints, bool uniqueAcrossTypes)
{
    return loadPath(examplePath(), QStringLiteral("UTF-8"), maximumPoints, uniqueAcrossTypes, true);
}

bool Iec104PointImporter::saveExample(const QUrl &url)
{
    if (m_saving) return false;
    m_saving = true;
    m_saveWatcher.setFuture(QtConcurrent::run([path = url.toLocalFile()] {
        if (!path.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
            return tr("请选择本地 CSV 文件。");
        QFile source(examplePath());
        if (!source.open(QIODevice::ReadOnly))
            return tr("无法读取内置示例点表。");
        const QByteArray csv = source.readAll();
        if (csv.isEmpty() || csv.size() != source.size())
            return tr("示例点表读取不完整。");
        QSaveFile target(path);
        if (!target.open(QIODevice::WriteOnly) || target.write(csv) != csv.size() || !target.commit())
            return tr("无法保存示例点表 %1：%2")
                .arg(QDir::toNativeSeparators(path), target.errorString());
        return QString{};
    }));
    return true;
}

bool Iec104PointImporter::load(const QUrl &url, const QString &encoding, int maximumPoints,
                               bool uniqueAcrossTypes, bool includeControls)
{
    return loadPath(url.toLocalFile(), encoding, maximumPoints, uniqueAcrossTypes, includeControls);
}

bool Iec104PointImporter::loadPath(const QString &path, const QString &encoding, int maximumPoints,
                                  bool uniqueAcrossTypes, bool includeControls)
{
    if (m_loading) return false;
    m_loading = true;
    m_watcher.setFuture(QtConcurrent::run([path, encoding, maximumPoints,
                                           uniqueAcrossTypes, includeControls] {
        if (path.isEmpty()) {
            Iec104PointImportResult result;
            result.error = tr("请选择本地 XLS、XLSX、CSV 或 RCD 点表。");
            return result;
        }
        return read(path, encoding, maximumPoints, uniqueAcrossTypes, includeControls);
    }));
    emit loadingChanged();
    return true;
}

bool Iec104PointImporter::generate(int statusCount, int analogCount, int counterCount)
{
    if (m_loading) return false;
    m_loading = true;
    m_watcher.setFuture(QtConcurrent::run([statusCount, analogCount, counterCount] {
        Iec104PointImportResult result;
        const qint64 count = qint64(statusCount) + analogCount + counterCount;
        if (statusCount < 0 || analogCount < 0 || counterCount < 0 || count < 1 || count > QuickPointLimit) {
            result.error = tr("点数必须为非负整数，且总数须在 1 到 %1 点之间。").arg(QuickPointLimit);
            return result;
        }

        const QString userData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        if (userData.isEmpty()) {
            result.error = tr("无法定位用户数据目录。");
            return result;
        }
        const QString directory = QDir(userData).filePath(QStringLiteral("pointtables"));
        if (!QDir().mkpath(directory)) {
            result.error = tr("无法创建点表目录：%1").arg(QDir::toNativeSeparators(directory));
            return result;
        }

        const QString fileName = QStringLiteral("quick-%1-%2.csv")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")),
                 QUuid::createUuid().toString(QUuid::WithoutBraces));
        const QString path = QDir(directory).filePath(fileName);
        QSaveFile file(path);
        if (file.open(QIODevice::WriteOnly)) {
            QTextStream stream(&file);
            stream << "IOA,name,type,unit,category\n";
            const auto writeGroup = [&stream](int base, int size, const QString &nameCode,
                                              const QString &csvType, const QString &category) {
                for (int i = 0; i < size; ++i)
                    stream << base + i << ',' << nameCode << ' ' << i + 1 << ','
                           << csvType << ",," << category << '\n';
            };
            writeGroup(Iec104Shared::YxSegmentBase, statusCount, QStringLiteral("YX"), QStringLiteral("YX"), {});
            writeGroup(Iec104Shared::YcSegmentBase, analogCount, QStringLiteral("YC"), QStringLiteral("YC"), {});
            writeGroup(QuickCounterSegmentBase, counterCount, QStringLiteral("YM"), QStringLiteral("YC"), CounterCategory);
            stream.flush();
            if (stream.status() == QTextStream::Ok && file.commit()) {
                result = read(path, QStringLiteral("UTF-8"), QuickPointLimit, true);
                if (result.error.isEmpty())
                    result.generatedPath = path;
                else
                    QFile::remove(path);
                return result;
            }
        }
        result.error = tr("无法写入生成的点表 %1：%2")
            .arg(QDir::toNativeSeparators(path), file.errorString());
        return result;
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
    output.yxBase.typeLabel = QStringLiteral("YX");
    output.ycBase.typeLabel = QStringLiteral("YC");
    output.ykBase.typeLabel = QStringLiteral("YK");
    output.ytBase.typeLabel = QStringLiteral("YT");

    if (maximumPoints < 1 || (encoding != QStringLiteral("UTF-8") && encoding != QStringLiteral("GB18030"))) {
        output.error = tr("导入参数无效。");
        return output;
    }
    const QFileInfo file(path);
    if (!file.isFile() || file.size() > 32 * 1024 * 1024) {
        output.sourceMissing = !file.exists();
        output.error = tr("文件不存在或超过 32 MiB：%1").arg(file.fileName());
        return output;
    }
    QFile source(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!source.open(QIODevice::ReadOnly) || !hash.addData(&source)) {
        output.error = tr("无法读取点表：%1").arg(file.fileName());
        return output;
    }
    output.fileDigest = hash.result().toHex();
    source.close();
    const auto verifySourceUnchanged = [&] {
        QFile current(path);
        QCryptographicHash currentHash(QCryptographicHash::Sha256);
        if (current.open(QIODevice::ReadOnly) && currentHash.addData(&current)
            && currentHash.result().toHex() == output.fileDigest) return;
        output.points.clear();
        output.controls.clear();
        output.error = tr("点表在导入期间发生变化或无法读取，请重新导入。");
    };
    const QString extension = file.suffix().toLower();
    const bool excelFile = extension == QStringLiteral("xls")
        || extension == QStringLiteral("xlsx");
    const bool csvFile = extension == QStringLiteral("csv");
    output.isCsvAbsolute = csvFile;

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
                                        QVector<Iec104PointDefinition> &destination,
                                        Iec104PointBaseInfo &baseInfo) {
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
                baseInfo.count++;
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
        output.yxBase.base = parser.yxList().isEmpty() ? -1 : yxBase;
        output.ycBase.base = parser.ycList().isEmpty() ? -1 : ycBase;
        output.ykBase.base = parser.ykList().isEmpty() ? -1 : ykBase;
        output.ytBase.base = parser.ytList().isEmpty() ? -1 : ytBase;

        for (const auto &point : parser.yxList())
            appendRcdPoint(point.yxNo, yxBase, TypeYx, point.des, point.alias, point.reference,
                           output.points, output.yxBase);
        for (const auto &point : parser.ycList())
            appendRcdPoint(point.ycNo, ycBase, TypeYc, point.des, point.alias, point.reference,
                           output.points, output.ycBase);
        if (includeControls) {
            rows.clear();
            for (const auto &point : parser.ykList())
                appendRcdPoint(point.ykNo, ykBase, TypeYk, point.des, {}, point.reference,
                               output.controls, output.ykBase);
            for (const auto &point : parser.ytList())
                appendRcdPoint(point.ytNo, ytBase, TypeYt, point.des, {}, point.reference,
                               output.controls, output.ytBase);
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
        // 汇总基址信息
        QStringList summaries;
        for (auto *info : {&output.yxBase, &output.ycBase, &output.ykBase, &output.ytBase}) {
            auto s = formatBaseInfo(*info);
            if (!s.isEmpty()) summaries << s;
        }
        output.baseSummary = summaries.join(QStringLiteral(" | "));
        if (!output.baseSummary.isEmpty())
            output.baseSummary = tr("RCD 基址判定：") + output.baseSummary;

        if (output.points.size() + output.controls.size() > maximumPoints) {
            output.points.clear();
            output.controls.clear();
            output.error = tr("导入点数超过上限 %1，原表未修改。").arg(maximumPoints);
        } else if (output.points.isEmpty() && output.controls.isEmpty()) {
            output.error = includeControls
                ? tr("未从 RCD 中找到可导入的遥信、遥测、遥控或遥调点。")
                : tr("未从 RCD 中找到可导入的遥信或遥测点。");
        }
        if (output.error.isEmpty()) verifySourceUnchanged();
        return output;
    }
    CsvPointTableOptions options;
    options.encoding = encoding.toLatin1();
    XlsxDeviceListInfo deviceList;
    const auto parsed = excelFile ? XlsxParser::parseWithDeviceList(path, deviceList)
                                  : PointTableParser::parse(path, options);
    if (!parsed) {
        const auto &error = parsed.error();
        // Core currently exposes CSV decoding failures through this diagnostic,
        // without a dedicated encoding error code. Keep that adaptation here.
        if (csvFile && encoding == QStringLiteral("UTF-8")
            && error.message == QStringLiteral("Invalid CSV encoding: UTF-8")) {
            output.encodingWarning = tr("该 CSV 文件不是有效的 UTF-8 编码，按 UTF-8 读取可能出现乱码。请将文件另存为 UTF-8 后重新导入。");
            output.error = tr("%1：%2").arg(file.fileName(), output.encodingWarning);
            return output;
        }
        output.error = tr("%1：%2").arg(file.fileName(), error.message);
        if (error.context.contains(QStringLiteral("position")))
            output.error += tr("（位置 / CSV 记录行 %1）").arg(error.context.value(QStringLiteral("position")).toLongLong());
        return output;
    }
    const auto &table = parsed.value();
    const bool generatedAddresses = !deviceList.sheetName.isEmpty();
    output.skippedRows = deviceList.invalidTypeRowCount;
    output.ignoredControls = includeControls ? 0 : table.ykPoints.size() + table.ytPoints.size();
    QHash<quint64, int> seenRows;
    QHash<quint64, QString> seenSources;

    const auto append = [&](const QList<XlsxPoint> &points, const XlsxSheetImportInfo &info,
                            int type, Iec104PointBaseInfo &baseInfo,
                            QVector<Iec104PointDefinition> &destination) {
        output.skippedRows += info.skippedRowCount();
        if (!excelFile && !points.isEmpty()
            && info.pointHeader.trimmed().compare(QStringLiteral("IOA"),
                                                  Qt::CaseInsensitive) != 0) {
            output.error = tr("CSV 地址列必须命名为 IOA，不能把“%1”作为绝对地址导入。")
                .arg(info.pointHeader.trimmed());
            return false;
        }
        const bool absoluteIoa = csvFile || XlsxParser::isAbsoluteIoaHeader(info.pointHeader);
        if (!absoluteIoa && !points.isEmpty()) {
            baseInfo.base = inferredPointNoBase(points, [](const XlsxPoint &point) { return point.id; });
            if (points.first().startIoa > 0) {
                baseInfo.hasDeclaredStartIoa = true;
                baseInfo.declaredStartIoa = points.first().startIoa;
            }
        }

        for (const auto &point : points) {
            QString name = point.signalName.trimmed();
            QString source;
            if (generatedAddresses) {
                // 设备清单经常只有“报警”“温度”等短名称，用设备和安装位置区分同名点。
                QStringList parts{point.device, point.bayName, name};
                parts.removeAll(QString());
                name = tr("[模拟地址] %1").arg(parts.join(QLatin1Char('/')));
                source = tr("%1，第 %2 行，模拟地址").arg(info.sheetName).arg(point.sourceRow);
            } else if (absoluteIoa) {
                source = tr("%1，第 %2 行，IOA %3").arg(info.sheetName).arg(point.sourceRow).arg(point.id);
            } else {
                source = tr("%1，第 %2 行，点号 %3").arg(info.sheetName).arg(point.sourceRow).arg(point.id);
            }
            qint64 ioa = point.id;
            if (!absoluteIoa) {
                const bool hasDeclaredBase = point.startIoa > 0;
                const int baseIoa = hasDeclaredBase ? point.startIoa
                    : Iec104Shared::fixedSegmentBaseForType(type);
                ioa = qint64(baseIoa) + point.id - baseInfo.base;
                const int maximumIoa = hasDeclaredBase ? Iec104Shared::MaximumIoa
                    : Iec104Shared::fixedSegmentLimitForType(type);
                if (point.id < baseInfo.base || ioa > maximumIoa) {
                    ++output.skippedRows;
                    continue;
                }
            }
            if (ioa < Iec104Shared::MinimumIoa || ioa > Iec104Shared::MaximumIoa
                || name.isEmpty() || name.size() > 80 || point.unit.size() > 16) {
                output.error = tr("%1：IOA 必须为 1–16777215，名称为 1–80 字，单位不超过 16 字。").arg(source);
                return false;
            }
            const int pointType = csvFile && type == TypeYc && point.category == CounterCategory
                ? TypeCounter : type;
            const quint64 key = (uniqueAcrossTypes ? 0 : quint64(pointType) << 32) | quint64(ioa);
            Iec104PointDefinition definition{int(ioa), pointType,
                                              absoluteIoa || generatedAddresses ? -1 : point.id,
                                              name,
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
    if (!append(table.yxPoints, table.yxInfo, TypeYx, output.yxBase, output.points)
        || !append(table.ycPoints, table.ycInfo, TypeYc, output.ycBase, output.points)) {
        output.points.clear();
        return output;
    }
    if (includeControls) {
        seenRows.clear();
        seenSources.clear();
        if (!append(table.ykPoints, table.ykInfo, TypeYk, output.ykBase, output.controls)) {
            output.points.clear();
            output.controls.clear();
            return output;
        }
        if (!append(table.ytPoints, table.ytInfo, TypeYt, output.ytBase, output.controls)) {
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
    // 汇总基址
    if (excelFile) {
        // 按最终保留的点统计，避免跨类型 IOA 冲突时仍计入被覆盖的点。
        for (const auto &point : std::as_const(output.points))
            ++(point.type == TypeYx ? output.yxBase : output.ycBase).count;
        for (const auto &control : std::as_const(output.controls))
            ++(control.type == TypeYk ? output.ykBase : output.ytBase).count;
        QStringList summaries;
        for (auto *info : {&output.yxBase, &output.ycBase, &output.ykBase, &output.ytBase}) {
            auto s = formatBaseInfo(*info);
            if (!s.isEmpty()) summaries << s;
        }
        if (!summaries.isEmpty()) {
            output.baseSummary = generatedAddresses
                ? tr("设备清单无点号，已按各类型行序生成模拟 IOA，请核对后使用。")
                : tr("Excel 基址判定：");
            output.baseSummary += summaries.join(QStringLiteral(" | "));
        }
    } else if (csvFile) {
        output.baseSummary = tr("CSV 使用绝对 IOA，无基址转换，共 %1 点").arg(output.points.size() + output.controls.size());
    }

    if (output.points.size() + output.controls.size() > maximumPoints) {
        output.points.clear();
        output.controls.clear();
        output.error = tr("导入点数超过上限 %1，原表未修改。").arg(maximumPoints);
    } else if (output.points.isEmpty() && output.controls.isEmpty()) {
        output.controls.clear();
        if (csvFile) {
            output.error = includeControls
                ? tr("未找到可导入的遥信、遥测、遥脉、遥控或遥调点。")
                : tr("未找到可导入的遥信、遥测或遥脉点；遥控点当前不接入。");
        } else {
            output.error = includeControls
                ? tr("未找到可导入的遥信、遥测、遥控或遥调点。")
                : tr("未找到可导入的遥信或遥测点；遥控点当前不接入。");
        }
    }
    if (output.error.isEmpty()) verifySourceUnchanged();
    return output;
}
