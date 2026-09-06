#include "filebrowsercontroller.h"

#include <QFileInfo>
#include <QSet>
#include <QtConcurrentRun>

#include <powercomm/data/parser/cimeparser.h>
#include <powercomm/data/parser/rcdparser.h>
#include <powercomm/data/parser/xlsxparser.h>
#include <powercomm/data/validation/cimevalidator.h>
#include <powercomm/data/validation/rcdvalidator.h>

using namespace PowerComm::Data;
using namespace PowerComm::Validation;

namespace {

QVariantMap column(const QString &key, const QString &title, int width)
{
    return {{QStringLiteral("key"), key}, {QStringLiteral("title"), title},
            {QStringLiteral("width"), width}};
}

QVariantMap item(const QString &label, const QVariant &value)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
}

QVariantMap navigationItem(const QString &id, const QString &label, int count,
                           int level, const QString &icon)
{
    return {{QStringLiteral("id"), id}, {QStringLiteral("label"), label},
            {QStringLiteral("count"), count}, {QStringLiteral("level"), level},
            {QStringLiteral("icon"), icon}};
}

QString fileSizeText(qint64 bytes)
{
    if (bytes < 1024)
        return QObject::tr("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QObject::tr("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QObject::tr("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
}

QString boolText(bool value)
{
    return value ? QObject::tr("是") : QObject::tr("否");
}

QString severityText(ValidationSeverity severity)
{
    switch (severity) {
    case ValidationSeverity::Error: return QStringLiteral("error");
    case ValidationSeverity::Warning: return QStringLiteral("warning");
    case ValidationSeverity::Info: return QStringLiteral("info");
    case ValidationSeverity::Pass: return QStringLiteral("success");
    }
    return QStringLiteral("info");
}

QVariantList diagnosticRows(const ValidateResult &validation)
{
    QVariantList rows;
    for (const ValidateItem &entry : validation.items) {
        if (entry.severity == ValidationSeverity::Pass)
            continue;
        rows.append(QVariantMap{{QStringLiteral("code"), entry.code},
                                {QStringLiteral("title"), entry.title},
                                {QStringLiteral("description"), entry.description},
                                {QStringLiteral("object"), entry.objectName},
                                {QStringLiteral("severity"), severityText(entry.severity)}});
    }
    return rows;
}

QVariantList commonPointColumns()
{
    return {column(QStringLiteral("number"), QObject::tr("点号"), 72),
            column(QStringLiteral("category"), QObject::tr("类别"), 64),
            column(QStringLiteral("description"), QObject::tr("描述"), 150),
            column(QStringLiteral("reference"), QStringLiteral("Reference"), 225),
            column(QStringLiteral("type"), QObject::tr("类型"), 100),
            column(QStringLiteral("alias"), QObject::tr("别名 / 模式"), 105),
            column(QStringLiteral("parameter"), QObject::tr("参数"), 125),
            column(QStringLiteral("status"), QObject::tr("状态"), 72)};
}

QVariantMap rcdRow(int sequence, int pointNumber, const QString &category,
                   const QString &description, const QString &reference,
                   const QString &type, const QString &alias,
                   const QString &parameter, const QVariantList &extra)
{
    QVariantList details{item(QObject::tr("序号"), sequence),
                         item(QObject::tr("点号"), pointNumber),
                         item(QObject::tr("类别"), category),
                         item(QObject::tr("描述"), description),
                         item(QStringLiteral("Reference"), reference),
                         item(QObject::tr("类型"), type),
                         item(QObject::tr("别名 / 模式"), alias),
                         item(QObject::tr("参数"), parameter)};
    for (const QVariant &entry : extra)
        details.append(entry);
    return {{QStringLiteral("number"), pointNumber},
            {QStringLiteral("category"), category},
            {QStringLiteral("description"), description},
            {QStringLiteral("reference"), reference},
            {QStringLiteral("type"), type},
            {QStringLiteral("alias"), alias},
            {QStringLiteral("parameter"), parameter},
            {QStringLiteral("status"), QObject::tr("正常")},
            {QStringLiteral("_details"), details},
            {QStringLiteral("_source"), QVariantList{
                 item(QObject::tr("RCD 区段"), category + QObject::tr("转发信息")),
                 item(QStringLiteral("Reference"), reference),
                 item(QObject::tr("内部序号"), sequence)}}};
}

FileBrowserController::BrowserDocument buildRcd(const QString &path, QString *error)
{
    FileBrowserController::BrowserDocument document;
    document.viewerKind = QStringLiteral("rcd");
    document.fileType = QStringLiteral("RCD");
    document.title = QObject::tr("RCD 转发点表");
    document.defaultSection = QStringLiteral("all");

    RcdParser parser;
    const auto status = parser.parse(path);
    if (!status) {
        *error = status.error().message;
        return document;
    }

    RcdValidator validator(parser);
    ValidateResult validation;
    validator.validate(validation);
    document.diagnostics = diagnosticRows(validation);

    QVariantList allRows, yxRows, ycRows, ykRows, ytRows, mergedRows;
    for (const YXInfo &point : parser.yxList()) {
        QVariantList extra{item(QObject::tr("极性"), point.negative),
                           item(QObject::tr("带时标"), boolText(point.timeTag)),
                           item(QObject::tr("合并参与量"), point.mergedReferences.size())};
        QVariantMap row = rcdRow(point.sn, point.yxNo, QObject::tr("遥信"), point.des,
                                 point.reference, point.type, point.alias,
                                 point.negative, extra);
        yxRows.append(row);
        allRows.append(row);
    }
    for (const YCInfo &point : parser.ycList()) {
        const QString parameter = QObject::tr("系数 %1 / 死区 %2")
            .arg(point.factor).arg(point.threshold);
        QVariantList extra{item(QObject::tr("系数"), point.factor),
                           item(QObject::tr("偏移"), point.offset),
                           item(QObject::tr("死区"), point.threshold),
                           item(QObject::tr("带时标"), boolText(point.timeTag)),
                           item(QObject::tr("合并参与量"), point.mergedReferences.size())};
        QVariantMap row = rcdRow(point.sn, point.ycNo, QObject::tr("遥测"), point.des,
                                 point.reference, point.type, point.alias, parameter, extra);
        ycRows.append(row);
        allRows.append(row);
    }
    for (const YKInfo &point : parser.ykList()) {
        QVariantList extra{item(QObject::tr("控制模式"), point.controlMode),
                           item(QObject::tr("超时"), QObject::tr("%1 ms").arg(point.overtime)),
                           item(QObject::tr("闭锁点"), point.associatedLockPoint),
                           item(QObject::tr("闭锁状态"), point.associatedLockState)};
        QVariantMap row = rcdRow(point.sn, point.ykNo, QObject::tr("遥控"), point.des,
                                 point.reference, point.type, point.controlMode,
                                 QObject::tr("%1 ms").arg(point.overtime), extra);
        ykRows.append(row);
        allRows.append(row);
    }
    for (const YTInfo &point : parser.ytList()) {
        QVariantList extra{item(QObject::tr("控制模式"), point.controlMode),
                           item(QObject::tr("系数"), point.factor),
                           item(QObject::tr("偏移"), point.offset),
                           item(QObject::tr("关联遥测"), point.associatedPoint)};
        QVariantMap row = rcdRow(point.sn, point.ytNo, QObject::tr("遥调"), point.des,
                                 point.reference, point.type, point.controlMode,
                                 QObject::tr("系数 %1").arg(point.factor), extra);
        ytRows.append(row);
        allRows.append(row);
    }
    const auto expressions = parser.mergedExpressions();
    for (auto iterator = expressions.cbegin(); iterator != expressions.cend(); ++iterator) {
        const QStringList errors = parser.mergedErrors(iterator.key());
        const QString rowStatus = errors.isEmpty() ? QObject::tr("正常") : QObject::tr("异常");
        QVariantMap row{{QStringLiteral("number"), QStringLiteral("-")},
                        {QStringLiteral("category"), QObject::tr("合并量")},
                        {QStringLiteral("description"), iterator.key()},
                        {QStringLiteral("reference"), iterator.key()},
                        {QStringLiteral("type"), QObject::tr("公式")},
                        {QStringLiteral("alias"), iterator.key()},
                        {QStringLiteral("parameter"), iterator.value()},
                        {QStringLiteral("status"), rowStatus},
                        {QStringLiteral("_details"), QVariantList{
                             item(QObject::tr("生成量"), iterator.key()),
                             item(QObject::tr("表达式"), iterator.value()),
                             item(QObject::tr("诊断"), errors.join(QStringLiteral("；"))) }},
                        {QStringLiteral("_source"), QVariantList{
                             item(QObject::tr("RCD 区段"), QObject::tr("合并计算生成量")),
                             item(QObject::tr("标识"), iterator.key()),
                             item(QObject::tr("表达式"), iterator.value())}}};
        mergedRows.append(row);
        allRows.append(row);
    }

    document.navigationItems = {
        navigationItem(QStringLiteral("all"), QObject::tr("全部点"), allRows.size(), 0,
                       QStringLiteral("document")),
        navigationItem(QStringLiteral("yx"), QObject::tr("遥信"), yxRows.size(), 0,
                       QStringLiteral("pulse")),
        navigationItem(QStringLiteral("yc"), QObject::tr("遥测"), ycRows.size(), 0,
                       QStringLiteral("report")),
        navigationItem(QStringLiteral("yk"), QObject::tr("遥控"), ykRows.size(), 0,
                       QStringLiteral("settings")),
        navigationItem(QStringLiteral("yt"), QObject::tr("遥调"), ytRows.size(), 0,
                       QStringLiteral("settings")),
        navigationItem(QStringLiteral("merged"), QObject::tr("合并量"), mergedRows.size(), 0,
                       QStringLiteral("link"))};
    document.rowsBySection = {{QStringLiteral("all"), allRows}, {QStringLiteral("yx"), yxRows},
                              {QStringLiteral("yc"), ycRows}, {QStringLiteral("yk"), ykRows},
                              {QStringLiteral("yt"), ytRows},
                              {QStringLiteral("merged"), mergedRows}};
    for (const QString &id : {QStringLiteral("all"), QStringLiteral("yx"), QStringLiteral("yc"),
                              QStringLiteral("yk"), QStringLiteral("yt"), QStringLiteral("merged")})
        document.columnsBySection.insert(id, commonPointColumns());
    document.sectionTitles = {{QStringLiteral("all"), QObject::tr("全部转发点")},
                              {QStringLiteral("yx"), QObject::tr("遥信转发点")},
                              {QStringLiteral("yc"), QObject::tr("遥测转发点")},
                              {QStringLiteral("yk"), QObject::tr("遥控转发点")},
                              {QStringLiteral("yt"), QObject::tr("遥调转发点")},
                              {QStringLiteral("merged"), QObject::tr("合并计算量")}};
    document.summary = {{QStringLiteral("rowCount"), allRows.size()},
                        {QStringLiteral("primaryCount"), parser.yxList().size()},
                        {QStringLiteral("secondaryCount"), parser.ycList().size()},
                        {QStringLiteral("warningCount"), validation.warningCount},
                        {QStringLiteral("errorCount"), validation.errorCount}};
    return document;
}

QVariantList pointTableColumns()
{
    return {column(QStringLiteral("id"), QObject::tr("点号"), 70),
            column(QStringLiteral("signal"), QObject::tr("点名称"), 175),
            column(QStringLiteral("category"), QObject::tr("类别"), 65),
            column(QStringLiteral("startIoa"), QObject::tr("起始 IOA"), 85),
            column(QStringLiteral("bay"), QObject::tr("间隔"), 120),
            column(QStringLiteral("device"), QObject::tr("设备"), 105),
            column(QStringLiteral("ratio"), QObject::tr("变比"), 75),
            column(QStringLiteral("sheet"), QObject::tr("工作表"), 90),
            column(QStringLiteral("status"), QObject::tr("状态"), 70)};
}

QVariantMap xlsxRow(const XlsxPoint &point, const XlsxSheetImportInfo &info,
                    const QString &category)
{
    const QVariantList details{item(QObject::tr("点号"), point.id),
                               item(QObject::tr("点名称"), point.signalName),
                               item(QObject::tr("类别"), category),
                               item(QObject::tr("间隔"), point.bayName),
                               item(QObject::tr("设备"), point.device),
                               item(QObject::tr("变比"), point.ratio),
                               item(QObject::tr("起始 IOA"), point.startIoa),
                               item(QObject::tr("工作表"), info.sheetName)};
    return {{QStringLiteral("id"), point.id}, {QStringLiteral("signal"), point.signalName},
            {QStringLiteral("category"), category}, {QStringLiteral("startIoa"), point.startIoa},
            {QStringLiteral("bay"), point.bayName}, {QStringLiteral("device"), point.device},
            {QStringLiteral("ratio"), point.ratio}, {QStringLiteral("sheet"), info.sheetName},
            {QStringLiteral("status"), QObject::tr("已识别")},
            {QStringLiteral("_details"), details},
            {QStringLiteral("_source"), QVariantList{
                 item(QObject::tr("来源工作表"), info.sheetName),
                 item(QObject::tr("表头行"), info.headerRow),
                 item(info.pointHeader, point.id), item(info.signalHeader, point.signalName)}}};
}

QVariantList sheetDiagnostics(const XlsxSheetImportInfo &info)
{
    QVariantList rows;
    if (!info.hasSheet())
        return rows;
    if (info.invalidPointNoRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX001")},
                                {QStringLiteral("title"), QObject::tr("存在无效点号")},
                                {QStringLiteral("description"), QObject::tr("%1 行未导入").arg(info.invalidPointNoRowCount)},
                                {QStringLiteral("severity"), QStringLiteral("warning")}});
    if (info.emptySignalRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX002")},
                                {QStringLiteral("title"), QObject::tr("存在空点名称")},
                                {QStringLiteral("description"), QObject::tr("%1 行未导入").arg(info.emptySignalRowCount)},
                                {QStringLiteral("severity"), QStringLiteral("warning")}});
    if (info.duplicatePointNoRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX003")},
                                {QStringLiteral("title"), QObject::tr("点号重复")},
                                {QStringLiteral("description"), QObject::tr("%1 行重复").arg(info.duplicatePointNoRowCount)},
                                {QStringLiteral("severity"), QStringLiteral("error")}});
    return rows;
}

QVariantList sheetMappings(const XlsxSheetImportInfo &info)
{
    if (!info.hasSheet())
        return {};
    return {item(QObject::tr("点号"), QObject::tr("%1（第 %2 列）").arg(info.pointHeader).arg(info.pointColumn)),
            item(QObject::tr("点名称"), QObject::tr("%1（第 %2 列）").arg(info.signalHeader).arg(info.signalColumn)),
            item(QObject::tr("表头位置"), QObject::tr("第 %1 行").arg(info.headerRow)),
            item(QObject::tr("候选工作表"), info.candidateSheetCount),
            item(QObject::tr("有效数据行"), info.parsedRowCount),
            item(QObject::tr("跳过行"), info.skippedRowCount())};
}

FileBrowserController::BrowserDocument buildPointTable(const QString &path, QString *error)
{
    FileBrowserController::BrowserDocument document;
    document.viewerKind = QStringLiteral("pointtable");
    document.fileType = QFileInfo(path).suffix().toUpper();
    document.title = QObject::tr("主站点表浏览");
    document.defaultSection = QStringLiteral("yx");
#ifdef POWERCOMM_HAS_XLSX
    const auto result = XlsxParser::parse(path);
    if (!result) {
        *error = result.error().message;
        return document;
    }
    const XlsxPointTable table = result.value();
    QVariantList yxRows, ycRows, ykRows, allRows;
    for (const XlsxPoint &point : table.yxPoints)
        yxRows.append(xlsxRow(point, table.yxInfo, QObject::tr("遥信")));
    for (const XlsxPoint &point : table.ycPoints)
        ycRows.append(xlsxRow(point, table.ycInfo, QObject::tr("遥测")));
    for (const XlsxPoint &point : table.ykPoints)
        ykRows.append(xlsxRow(point, table.ykInfo, QObject::tr("遥控")));
    allRows = yxRows;
    for (const QVariant &row : ycRows) allRows.append(row);
    for (const QVariant &row : ykRows) allRows.append(row);
    document.navigationItems = {
        navigationItem(QStringLiteral("all"), QObject::tr("全部工作表"), allRows.size(), 0,
                       QStringLiteral("document")),
        navigationItem(QStringLiteral("yx"), table.yxInfo.sheetName.isEmpty()
                           ? QObject::tr("遥信表") : table.yxInfo.sheetName,
                       yxRows.size(), 0, QStringLiteral("report")),
        navigationItem(QStringLiteral("yc"), table.ycInfo.sheetName.isEmpty()
                           ? QObject::tr("遥测表") : table.ycInfo.sheetName,
                       ycRows.size(), 0, QStringLiteral("report")),
        navigationItem(QStringLiteral("yk"), table.ykInfo.sheetName.isEmpty()
                           ? QObject::tr("遥控表") : table.ykInfo.sheetName,
                       ykRows.size(), 0, QStringLiteral("report"))};
    document.rowsBySection = {{QStringLiteral("all"), allRows}, {QStringLiteral("yx"), yxRows},
                              {QStringLiteral("yc"), ycRows}, {QStringLiteral("yk"), ykRows}};
    for (const QString &id : {QStringLiteral("all"), QStringLiteral("yx"),
                              QStringLiteral("yc"), QStringLiteral("yk")})
        document.columnsBySection.insert(id, pointTableColumns());
    document.fieldMappingsBySection = {{QStringLiteral("yx"), sheetMappings(table.yxInfo)},
                                       {QStringLiteral("yc"), sheetMappings(table.ycInfo)},
                                       {QStringLiteral("yk"), sheetMappings(table.ykInfo)}};
    document.fieldMappingsBySection.insert(QStringLiteral("all"), sheetMappings(table.yxInfo));
    document.diagnostics = sheetDiagnostics(table.yxInfo);
    for (const QVariant &entry : sheetDiagnostics(table.ycInfo)) document.diagnostics.append(entry);
    for (const QVariant &entry : sheetDiagnostics(table.ykInfo)) document.diagnostics.append(entry);
    int warningCount = 0;
    int errorCount = 0;
    for (const QVariant &entry : document.diagnostics) {
        const QString severity = entry.toMap().value(QStringLiteral("severity")).toString();
        if (severity == QLatin1String("error"))
            ++errorCount;
        else if (severity == QLatin1String("warning"))
            ++warningCount;
    }
    document.sectionTitles = {{QStringLiteral("all"), QObject::tr("全部主站点")},
                              {QStringLiteral("yx"), QObject::tr("遥信点")},
                              {QStringLiteral("yc"), QObject::tr("遥测点")},
                              {QStringLiteral("yk"), QObject::tr("遥控点")}};
    document.summary = {{QStringLiteral("rowCount"), allRows.size()},
                        {QStringLiteral("primaryCount"), yxRows.size()},
                        {QStringLiteral("secondaryCount"), ycRows.size()},
                        {QStringLiteral("warningCount"), warningCount},
                        {QStringLiteral("errorCount"), errorCount}};
#else
    *error = QObject::tr("当前 PowerCommCore 未启用 XLS/XLSX 解析能力。");
#endif
    return document;
}

QVariantList cimeColumns()
{
    return {column(QStringLiteral("mrid"), QStringLiteral("mRID"), 190),
            column(QStringLiteral("name"), QObject::tr("名称"), 175),
            column(QStringLiteral("pointType"), QObject::tr("点类型"), 75),
            column(QStringLiteral("factor"), QObject::tr("系数"), 75),
            column(QStringLiteral("base"), QObject::tr("基准值"), 85),
            column(QStringLiteral("station"), QObject::tr("所属厂站"), 145),
            column(QStringLiteral("path"), QStringLiteral("pathName"), 180),
            column(QStringLiteral("status"), QObject::tr("状态"), 70)};
}

QVariantMap cimeRow(const FesPoint &point, const Substation &station, const QString &type)
{
    const QVariantList details{item(QStringLiteral("mRID"), point.mRID),
                               item(QObject::tr("名称"), point.name),
                               item(QObject::tr("点类型"), type),
                               item(QObject::tr("系数"), point.factor1),
                               item(QObject::tr("基准值"), point.base),
                               item(QObject::tr("所属厂站"), station.name),
                               item(QStringLiteral("pathName"), station.pathName)};
    return {{QStringLiteral("mrid"), point.mRID}, {QStringLiteral("name"), point.name},
            {QStringLiteral("pointType"), type}, {QStringLiteral("factor"), point.factor1},
            {QStringLiteral("base"), point.base}, {QStringLiteral("station"), station.name},
            {QStringLiteral("path"), station.pathName}, {QStringLiteral("status"), QObject::tr("正常")},
            {QStringLiteral("_details"), details},
            {QStringLiteral("_source"), QVariantList{
                 item(QObject::tr("CIM/E 实体"), type == QObject::tr("遥测")
                          ? QStringLiteral("FesYC::SB") : QStringLiteral("FesYX::SB")),
                 item(QStringLiteral("mRID"), point.mRID), item(QObject::tr("厂站 mRID"), station.mRID),
                 item(QObject::tr("厂站路径"), station.pathName)}}};
}

FileBrowserController::BrowserDocument buildCime(const QString &path, QString *error)
{
    FileBrowserController::BrowserDocument document;
    document.viewerKind = QStringLiteral("cime");
    document.fileType = QStringLiteral("CIM/E");
    document.title = QObject::tr("CIM/E 模型浏览");
    CIMEParser parser;
    const auto status = parser.parseFile(path);
    if (!status) {
        *error = status.error().message;
        return document;
    }
    CimeValidator validator(parser);
    ValidateResult validation;
    validator.validate(validation);
    document.diagnostics = diagnosticRows(validation);

    QVariantList allRows;
    const auto substations = parser.substations();
    for (auto iterator = substations.cbegin(); iterator != substations.cend(); ++iterator) {
        const Substation &station = iterator.value();
        const QString stationId = QStringLiteral("station/") + station.mRID;
        QVariantList stationRows, ycRows, yxRows;
        for (const FesPoint &point : station.ycPoints) {
            QVariantMap row = cimeRow(point, station, QObject::tr("遥测"));
            ycRows.append(row); stationRows.append(row); allRows.append(row);
        }
        for (const FesPoint &point : station.yxPoints) {
            QVariantMap row = cimeRow(point, station, QObject::tr("遥信"));
            yxRows.append(row); stationRows.append(row); allRows.append(row);
        }
        document.navigationItems.append(navigationItem(stationId, station.name,
                                                        stationRows.size(), 0,
                                                        QStringLiteral("computer")));
        document.navigationItems.append(navigationItem(stationId + QStringLiteral("/yc"),
                                                        QObject::tr("遥测 FesYC"), ycRows.size(), 1,
                                                        QStringLiteral("report")));
        document.navigationItems.append(navigationItem(stationId + QStringLiteral("/yx"),
                                                        QObject::tr("遥信 FesYX"), yxRows.size(), 1,
                                                        QStringLiteral("pulse")));
        document.rowsBySection.insert(stationId, stationRows);
        document.rowsBySection.insert(stationId + QStringLiteral("/yc"), ycRows);
        document.rowsBySection.insert(stationId + QStringLiteral("/yx"), yxRows);
        document.columnsBySection.insert(stationId, cimeColumns());
        document.columnsBySection.insert(stationId + QStringLiteral("/yc"), cimeColumns());
        document.columnsBySection.insert(stationId + QStringLiteral("/yx"), cimeColumns());
        document.sectionTitles.insert(stationId, station.name);
        document.sectionTitles.insert(stationId + QStringLiteral("/yc"),
                                      QObject::tr("%1 · 遥测 FesYC").arg(station.name));
        document.sectionTitles.insert(stationId + QStringLiteral("/yx"),
                                      QObject::tr("%1 · 遥信 FesYX").arg(station.name));
        if (document.defaultSection.isEmpty())
            document.defaultSection = stationId;
    }
    document.navigationItems.prepend(navigationItem(QStringLiteral("all"), QObject::tr("全部实体"),
                                                     allRows.size(), 0, QStringLiteral("folder")));
    document.rowsBySection.insert(QStringLiteral("all"), allRows);
    document.columnsBySection.insert(QStringLiteral("all"), cimeColumns());
    document.sectionTitles.insert(QStringLiteral("all"), QObject::tr("全部遥测 / 遥信实体"));
    if (document.defaultSection.isEmpty()) document.defaultSection = QStringLiteral("all");
    document.summary = {{QStringLiteral("rowCount"), allRows.size()},
                        {QStringLiteral("primaryCount"), substations.size()},
                        {QStringLiteral("secondaryCount"), allRows.size()},
                        {QStringLiteral("warningCount"), validation.warningCount},
                        {QStringLiteral("errorCount"), validation.errorCount}};
    return document;
}

QString requestedKind(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("rcd")) return QStringLiteral("rcd");
    if (suffix == QLatin1String("xls") || suffix == QLatin1String("xlsx"))
        return QStringLiteral("pointtable");
    if (suffix == QLatin1String("e") || suffix == QLatin1String("cime"))
        return QStringLiteral("cime");
    return {};
}

} // namespace

BrowserTableModel::BrowserTableModel(QObject *parent) : QAbstractTableModel(parent) {}

int BrowserTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int BrowserTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_keys.size();
}

QVariant BrowserTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()
        || index.column() < 0 || index.column() >= m_keys.size())
        return {};
    const QVariantMap &row = m_rows.at(index.row());
    if (role == Qt::DisplayRole)
        return row.value(m_keys.at(index.column()));
    if (role == RowDataRole)
        return row;
    if (role == StatusRole)
        return row.value(QStringLiteral("status"));
    return {};
}

QHash<int, QByteArray> BrowserTableModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"}, {RowDataRole, "rowData"},
            {StatusRole, "status"}};
}

void BrowserTableModel::setContent(const QVariantList &columns, const QVariantList &rows)
{
    beginResetModel();
    m_keys.clear();
    for (const QVariant &entry : columns)
        m_keys.append(entry.toMap().value(QStringLiteral("key")).toString());
    m_rows.clear();
    m_rows.reserve(rows.size());
    for (const QVariant &entry : rows)
        m_rows.append(entry.toMap());
    endResetModel();
}

const QVariantMap *BrowserTableModel::rowAt(int row) const
{
    return row >= 0 && row < m_rows.size() ? &m_rows.at(row) : nullptr;
}

FileBrowserController::FileBrowserController(QObject *parent)
    : QObject(parent), m_loadWatcher(this), m_tableModel(this)
{
    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_loadWatcher.result());
        emit loadingChanged();
    });
}

bool FileBrowserController::loading() const { return m_loadWatcher.isRunning(); }
bool FileBrowserController::hasDocument() const { return !m_filePath.isEmpty(); }
QString FileBrowserController::viewerKind() const
{
    return m_document.viewerKind.isEmpty() ? m_requestedKind : m_document.viewerKind;
}
QString FileBrowserController::errorMessage() const { return m_errorMessage; }
QString FileBrowserController::statusMessage() const { return m_statusMessage; }
QString FileBrowserController::fileName() const { return QFileInfo(m_filePath.isEmpty() ? m_pendingPath : m_filePath).fileName(); }
QString FileBrowserController::filePath() const { return m_filePath; }
QString FileBrowserController::fileType() const { return m_document.fileType; }
QString FileBrowserController::fileSize() const { return m_fileSize; }
QString FileBrowserController::modifiedTime() const { return m_modifiedTime; }
QString FileBrowserController::documentTitle() const { return m_document.title; }
QString FileBrowserController::currentSectionTitle() const
{
    return m_document.sectionTitles.value(m_selectedSection);
}
QString FileBrowserController::selectedSection() const { return m_selectedSection; }
QString FileBrowserController::searchText() const { return m_searchText; }
QString FileBrowserController::statusFilter() const { return m_statusFilter; }
int FileBrowserController::selectedRow() const { return m_selectedRow; }
int FileBrowserController::rowCount() const { return m_tableModel.rowCount(); }
QVariantList FileBrowserController::navigationItems() const { return m_document.navigationItems; }
QVariantList FileBrowserController::columns() const { return m_columns; }
QVariantList FileBrowserController::detailRows() const { return m_detailRows; }
QVariantList FileBrowserController::sourceRows() const { return m_sourceRows; }
QVariantList FileBrowserController::fieldMappings() const { return m_fieldMappings; }
QVariantList FileBrowserController::diagnostics() const { return m_document.diagnostics; }
QVariantMap FileBrowserController::summary() const { return m_document.summary; }
QAbstractItemModel *FileBrowserController::tableModel() { return &m_tableModel; }

void FileBrowserController::openFile(const QUrl &fileUrl)
{
    if (loading()) {
        m_statusMessage = tr("正在解析当前文件，请稍候。");
        emit statusMessageChanged();
        return;
    }
    if (!fileUrl.isLocalFile()) {
        m_errorMessage = tr("请选择本地文件。");
        emit errorMessageChanged();
        return;
    }
    const QString path = QFileInfo(fileUrl.toLocalFile()).absoluteFilePath();
    const QString kind = requestedKind(path);
    if (kind.isEmpty()) {
        m_errorMessage = tr("请选择 RCD、CIM/E、XLS 或 XLSX 文件。");
        emit errorMessageChanged();
        return;
    }

    m_pendingPath = path;
    m_requestedKind = kind;
    m_document = {};
    m_filePath.clear();
    m_errorMessage.clear();
    m_statusMessage = tr("正在解析 %1…").arg(QFileInfo(path).fileName());
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    m_loadWatcher.setFuture(QtConcurrent::run([path, kind] {
        LoadResult result;
        result.path = path;
        const QFileInfo fileInfo(path);
        result.size = fileSizeText(fileInfo.size());
        result.modifiedTime = fileInfo.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        if (kind == QLatin1String("rcd"))
            result.document = buildRcd(path, &result.error);
        else if (kind == QLatin1String("pointtable"))
            result.document = buildPointTable(path, &result.error);
        else
            result.document = buildCime(path, &result.error);
        return result;
    }));
    emit loadingChanged();
}

void FileBrowserController::reload()
{
    if (!m_filePath.isEmpty())
        openFile(QUrl::fromLocalFile(m_filePath));
}

void FileBrowserController::closeFile()
{
    if (loading()) {
        m_statusMessage = tr("文件解析完成后才能关闭。");
        emit statusMessageChanged();
        return;
    }
    m_document = {};
    m_requestedKind.clear();
    m_pendingPath.clear();
    m_filePath.clear();
    m_fileSize.clear();
    m_modifiedTime.clear();
    m_errorMessage.clear();
    m_statusMessage.clear();
    m_selectedSection.clear();
    m_searchText.clear();
    m_statusFilter.clear();
    m_allRows.clear();
    m_columns.clear();
    m_fieldMappings.clear();
    m_tableModel.setContent({}, {});
    clearSelection();
    emit documentChanged();
    emit viewChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
}

void FileBrowserController::setSearchText(const QString &searchText)
{
    const QString normalized = searchText.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    refreshRows();
}

void FileBrowserController::setStatusFilter(const QString &statusFilter)
{
    const QString normalized = statusFilter == tr("全部状态") ? QString() : statusFilter.trimmed();
    if (m_statusFilter == normalized)
        return;
    m_statusFilter = normalized;
    refreshRows();
}

void FileBrowserController::resetFilters()
{
    if (m_searchText.isEmpty() && m_statusFilter.isEmpty())
        return;
    m_searchText.clear();
    m_statusFilter.clear();
    refreshRows();
}

void FileBrowserController::selectSection(const QString &sectionId)
{
    if (!m_document.rowsBySection.contains(sectionId))
        return;
    m_selectedSection = sectionId;
    m_allRows = m_document.rowsBySection.value(sectionId);
    m_columns = m_document.columnsBySection.value(sectionId);
    m_fieldMappings = m_document.fieldMappingsBySection.value(sectionId);
    refreshRows();
}

void FileBrowserController::selectRow(int row)
{
    const QVariantMap *data = m_tableModel.rowAt(row);
    if (!data) {
        clearSelection();
        return;
    }
    m_selectedRow = row;
    m_detailRows = data->value(QStringLiteral("_details")).toList();
    m_sourceRows = data->value(QStringLiteral("_source")).toList();
    emit selectionChanged();
}

void FileBrowserController::validateCurrentFile()
{
    if (!hasDocument())
        return;
    m_statusMessage = tr("校验摘要：%1 个诊断，其中 %2 个错误、%3 个警告。")
        .arg(m_document.diagnostics.size())
        .arg(m_document.summary.value(QStringLiteral("errorCount")).toInt())
        .arg(m_document.summary.value(QStringLiteral("warningCount")).toInt());
    emit statusMessageChanged();
}

void FileBrowserController::applyLoadResult(LoadResult result)
{
    if (result.path != m_pendingPath)
        return;
    if (!result.error.isEmpty()) {
        m_errorMessage = result.error;
        m_statusMessage = tr("文件解析失败。");
        emit errorMessageChanged();
        emit statusMessageChanged();
        return;
    }
    m_document = std::move(result.document);
    m_filePath = result.path;
    m_fileSize = result.size;
    m_modifiedTime = result.modifiedTime;
    m_errorMessage.clear();
    m_statusMessage = tr("解析完成：%1 条记录，%2 个诊断。")
        .arg(m_document.summary.value(QStringLiteral("rowCount")).toInt())
        .arg(m_document.diagnostics.size());
    m_searchText.clear();
    m_statusFilter.clear();
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    selectSection(m_document.defaultSection);
}

void FileBrowserController::refreshRows()
{
    QVariantList visibleRows;
    if (m_searchText.isEmpty() && m_statusFilter.isEmpty()) {
        visibleRows = m_allRows;
    } else {
        for (const QVariant &entry : m_allRows) {
            const QVariantMap row = entry.toMap();
            bool matchesSearch = m_searchText.isEmpty();
            if (!matchesSearch) {
                for (auto iterator = row.cbegin(); iterator != row.cend(); ++iterator) {
                    if (!iterator.key().startsWith(QLatin1Char('_'))
                        && iterator.value().toString().contains(m_searchText, Qt::CaseInsensitive)) {
                        matchesSearch = true;
                        break;
                    }
                }
            }
            const bool matchesStatus = m_statusFilter.isEmpty()
                || row.value(QStringLiteral("status")).toString() == m_statusFilter;
            if (matchesSearch && matchesStatus)
                visibleRows.append(row);
        }
    }
    m_tableModel.setContent(m_columns, visibleRows);
    emit viewChanged();
    if (visibleRows.isEmpty())
        clearSelection();
    else
        selectRow(0);
}

void FileBrowserController::clearSelection()
{
    m_selectedRow = -1;
    m_detailRows.clear();
    m_sourceRows.clear();
    emit selectionChanged();
}
