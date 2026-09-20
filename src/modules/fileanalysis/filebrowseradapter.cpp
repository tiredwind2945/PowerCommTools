#include "filebrowseradapter.h"

#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QSet>

#include <powercomm/data/parser/cimeparser.h>
#include <powercomm/data/parser/ccdparser.h>
#include <powercomm/data/parser/comtradeparser.h>
#include <powercomm/data/parser/graphicparser.h>
#include <powercomm/data/parser/pointtableparser.h>
#include <powercomm/data/parser/rcdparser.h>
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

QString sectionForPointType(const QString &pointType)
{
    if (pointType == QObject::tr("遥信"))
        return QStringLiteral("yx");
    if (pointType == QObject::tr("遥测"))
        return QStringLiteral("yc");
    if (pointType == QObject::tr("遥控"))
        return QStringLiteral("yk");
    if (pointType == QObject::tr("遥调"))
        return QStringLiteral("yt");
    return {};
}

QVariantList diagnosticRows(const ValidateResult &validation, const QString &viewerKind)
{
    QVariantList rows;
    for (const ValidateItem &entry : validation.items) {
        if (entry.severity == ValidationSeverity::Pass)
            continue;
        QVariantMap row{{QStringLiteral("code"), entry.code},
                        {QStringLiteral("category"), entry.category},
                        {QStringLiteral("title"), entry.title},
                        {QStringLiteral("description"), entry.description},
                        {QStringLiteral("object"), entry.objectName},
                        {QStringLiteral("suggestion"), entry.suggestion},
                        {QStringLiteral("line"), entry.lineNumber},
                        {QStringLiteral("severity"), severityText(entry.severity)}};
        if (entry.lineNumber > 0)
            row.insert(QStringLiteral("location"),
                       QObject::tr("第 %1 行 / 记录").arg(entry.lineNumber));
        else
            row.insert(QStringLiteral("location"), entry.objectName);

        if (viewerKind == QLatin1String("rcd")) {
            row.insert(QStringLiteral("targetSection"), sectionForPointType(entry.pointType));
            if (entry.code == QLatin1String("RCD001")
                || entry.code == QLatin1String("RCD002")) {
                row.insert(QStringLiteral("targetKey"), QStringLiteral("number"));
            } else if (entry.code == QLatin1String("RCD003")
                       || entry.code == QLatin1String("RCD004")) {
                row.insert(QStringLiteral("targetKey"), QStringLiteral("reference"));
                if (entry.code == QLatin1String("RCD004"))
                    row.insert(QStringLiteral("targetSection"), QStringLiteral("merged"));
            }
            row.insert(QStringLiteral("targetValue"), entry.objectName);
        } else if (viewerKind == QLatin1String("cime") && !entry.objectName.isEmpty()) {
            row.insert(QStringLiteral("targetSection"), QStringLiteral("all"));
            row.insert(QStringLiteral("targetKey"),
                       entry.code == QLatin1String("CIME002")
                           || entry.code == QLatin1String("CIME003")
                       ? QStringLiteral("path") : QStringLiteral("mrid"));
            row.insert(QStringLiteral("targetValue"), entry.objectName);
        }
        rows.append(row);
    }
    return rows;
}

void applyDiagnosticStatus(QVariantMap &row, const QVariantList &diagnostics)
{
    int highestSeverity = 0;
    for (const QVariant &entry : diagnostics) {
        const QVariantMap diagnostic = entry.toMap();
        const QString key = diagnostic.value(QStringLiteral("targetKey")).toString();
        const QVariant value = diagnostic.value(QStringLiteral("targetValue"));
        if (key.isEmpty() || value.toString().isEmpty()
            || row.value(key).toString() != value.toString()) {
            continue;
        }
        const QString severity = diagnostic.value(QStringLiteral("severity")).toString();
        highestSeverity = qMax(highestSeverity, severity == QLatin1String("error") ? 2 : 1);
    }
    if (highestSeverity == 2)
        row.insert(QStringLiteral("status"), QObject::tr("错误"));
    else if (highestSeverity == 1)
        row.insert(QStringLiteral("status"), QObject::tr("警告"));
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

BrowserDocument buildRcd(const QString &path, QString *error)
{
    BrowserDocument document;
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
    document.diagnostics = diagnosticRows(validation, document.viewerKind);

    QVariantList allRows, yxRows, ycRows, ykRows, ytRows, mergedRows;
    for (const YXInfo &point : parser.yxList()) {
        QVariantList extra{item(QObject::tr("极性"), point.negative),
                           item(QObject::tr("带时标"), boolText(point.timeTag)),
                           item(QObject::tr("合并参与量"), point.mergedReferences.size())};
        QVariantMap row = rcdRow(point.sn, point.yxNo, QObject::tr("遥信"), point.des,
                                 point.reference, point.type, point.alias,
                                 point.negative, extra);
        applyDiagnosticStatus(row, document.diagnostics);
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
        applyDiagnosticStatus(row, document.diagnostics);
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
        applyDiagnosticStatus(row, document.diagnostics);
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
        applyDiagnosticStatus(row, document.diagnostics);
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
        applyDiagnosticStatus(row, document.diagnostics);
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
            column(QStringLiteral("unit"), QObject::tr("单位"), 75),
            column(QStringLiteral("sourceRow"), QObject::tr("来源行"), 75),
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
                               item(QObject::tr("单位"), point.unit),
                               item(QObject::tr("来源行"), point.sourceRow),
                               item(QObject::tr("起始 IOA"), point.startIoa),
                               item(QObject::tr("工作表"), info.sheetName)};
    return {{QStringLiteral("id"), point.id}, {QStringLiteral("signal"), point.signalName},
            {QStringLiteral("category"), category}, {QStringLiteral("startIoa"), point.startIoa},
            {QStringLiteral("bay"), point.bayName}, {QStringLiteral("device"), point.device},
            {QStringLiteral("ratio"), point.ratio}, {QStringLiteral("unit"), point.unit},
            {QStringLiteral("sourceRow"), point.sourceRow}, {QStringLiteral("sheet"), info.sheetName},
            {QStringLiteral("status"), QObject::tr("已识别")},
            {QStringLiteral("_details"), details},
            {QStringLiteral("_source"), QVariantList{
                 item(QObject::tr("来源工作表"), info.sheetName),
                 item(QObject::tr("表头行"), info.headerRow),
                 item(info.pointHeader, point.id), item(info.signalHeader, point.signalName)}}};
}

QVariantList sheetDiagnostics(const XlsxSheetImportInfo &info, const QString &sectionId)
{
    QVariantList rows;
    if (!info.hasSheet())
        return rows;
    if (info.invalidPointNoRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX001")},
                                {QStringLiteral("category"), QStringLiteral("PointTable")},
                                {QStringLiteral("title"), QObject::tr("存在无效点号")},
                                {QStringLiteral("description"), QObject::tr("%1 行未导入").arg(info.invalidPointNoRowCount)},
                                {QStringLiteral("object"), info.sheetName},
                                {QStringLiteral("suggestion"), QObject::tr("检查点号是否为空或包含非数字字符")},
                                {QStringLiteral("location"), info.sheetName},
                                {QStringLiteral("targetSection"), sectionId},
                                {QStringLiteral("severity"), QStringLiteral("warning")}});
    if (info.emptySignalRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX002")},
                                {QStringLiteral("category"), QStringLiteral("PointTable")},
                                {QStringLiteral("title"), QObject::tr("存在空点名称")},
                                {QStringLiteral("description"), QObject::tr("%1 行未导入").arg(info.emptySignalRowCount)},
                                {QStringLiteral("object"), info.sheetName},
                                {QStringLiteral("suggestion"), QObject::tr("补充点名称后重新加载文件")},
                                {QStringLiteral("location"), info.sheetName},
                                {QStringLiteral("targetSection"), sectionId},
                                {QStringLiteral("severity"), QStringLiteral("warning")}});
    if (info.duplicatePointNoRowCount > 0)
        rows.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("XLSX003")},
                                {QStringLiteral("category"), QStringLiteral("PointTable")},
                                {QStringLiteral("title"), QObject::tr("点号重复")},
                                {QStringLiteral("description"), QObject::tr("%1 行重复").arg(info.duplicatePointNoRowCount)},
                                {QStringLiteral("object"), info.sheetName},
                                {QStringLiteral("suggestion"), QObject::tr("确保同一工作表中的点号唯一")},
                                {QStringLiteral("location"), info.sheetName},
                                {QStringLiteral("targetSection"), sectionId},
                                {QStringLiteral("severity"), QStringLiteral("error")}});
    return rows;
}

BrowserDocument buildPointTable(const QString &path, QString *error)
{
    BrowserDocument document;
    document.viewerKind = QStringLiteral("pointtable");
    document.fileType = QFileInfo(path).suffix().toUpper();
    document.title = QObject::tr("主站点表浏览");
    const auto result = PointTableParser::parse(path);
    if (!result) {
        *error = result.error().message;
        return document;
    }
    const XlsxPointTable table = result.value();
    const bool csv = document.fileType == QLatin1String("CSV");
    QVariantList yxRows, ycRows, ykRows, ytRows, allRows;
    for (const XlsxPoint &point : table.yxPoints)
        yxRows.append(xlsxRow(point, table.yxInfo, QObject::tr("遥信")));
    for (const XlsxPoint &point : table.ycPoints)
        ycRows.append(xlsxRow(point, table.ycInfo, QObject::tr("遥测")));
    for (const XlsxPoint &point : table.ykPoints)
        ykRows.append(xlsxRow(point, table.ykInfo, QObject::tr("遥控")));
    for (const XlsxPoint &point : table.ytPoints)
        ytRows.append(xlsxRow(point, table.ytInfo, QObject::tr("遥调")));
    allRows = yxRows;
    for (const QVariant &row : ycRows) allRows.append(row);
    for (const QVariant &row : ykRows) allRows.append(row);
    for (const QVariant &row : ytRows) allRows.append(row);
    document.defaultSection = !yxRows.isEmpty() ? QStringLiteral("yx")
                              : !ycRows.isEmpty() ? QStringLiteral("yc")
                              : !ykRows.isEmpty() ? QStringLiteral("yk")
                              : !ytRows.isEmpty() ? QStringLiteral("yt")
                                                  : QStringLiteral("all");
    document.navigationItems = {
        navigationItem(QStringLiteral("all"), csv ? QObject::tr("全部点") : QObject::tr("全部工作表"),
                       allRows.size(), 0,
                       QStringLiteral("document")),
        navigationItem(QStringLiteral("yx"), csv ? QObject::tr("遥信点")
                           : table.yxInfo.sheetName.isEmpty()
                           ? QObject::tr("遥信表") : table.yxInfo.sheetName,
                       yxRows.size(), 0, QStringLiteral("report")),
        navigationItem(QStringLiteral("yc"), csv ? QObject::tr("遥测点")
                           : table.ycInfo.sheetName.isEmpty()
                           ? QObject::tr("遥测表") : table.ycInfo.sheetName,
                       ycRows.size(), 0, QStringLiteral("report")),
        navigationItem(QStringLiteral("yk"), csv ? QObject::tr("遥控点")
                           : table.ykInfo.sheetName.isEmpty()
                           ? QObject::tr("遥控表") : table.ykInfo.sheetName,
                       ykRows.size(), 0, QStringLiteral("report")),
        navigationItem(QStringLiteral("yt"), csv ? QObject::tr("遥调点")
                           : table.ytInfo.sheetName.isEmpty()
                           ? QObject::tr("遥调表") : table.ytInfo.sheetName,
                       ytRows.size(), 0, QStringLiteral("report"))};
    document.rowsBySection = {{QStringLiteral("all"), allRows}, {QStringLiteral("yx"), yxRows},
                              {QStringLiteral("yc"), ycRows}, {QStringLiteral("yk"), ykRows},
                              {QStringLiteral("yt"), ytRows}};
    for (const QString &id : {QStringLiteral("all"), QStringLiteral("yx"),
                              QStringLiteral("yc"), QStringLiteral("yk"),
                              QStringLiteral("yt")})
        document.columnsBySection.insert(id, pointTableColumns());
    document.diagnostics = sheetDiagnostics(table.yxInfo, QStringLiteral("yx"));
    for (const QVariant &entry : sheetDiagnostics(table.ycInfo, QStringLiteral("yc")))
        document.diagnostics.append(entry);
    for (const QVariant &entry : sheetDiagnostics(table.ykInfo, QStringLiteral("yk")))
        document.diagnostics.append(entry);
    for (const QVariant &entry : sheetDiagnostics(table.ytInfo, QStringLiteral("yt")))
        document.diagnostics.append(entry);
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
                              {QStringLiteral("yk"), QObject::tr("遥控点")},
                              {QStringLiteral("yt"), QObject::tr("遥调点")}};
    document.summary = {{QStringLiteral("rowCount"), allRows.size()},
                        {QStringLiteral("primaryCount"), yxRows.size()},
                        {QStringLiteral("secondaryCount"), ycRows.size()},
                        {QStringLiteral("warningCount"), warningCount},
                        {QStringLiteral("errorCount"), errorCount}};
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

BrowserDocument buildCime(const QString &path, QString *error)
{
    BrowserDocument document;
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
    document.diagnostics = diagnosticRows(validation, document.viewerKind);

    QVariantList allRows;
    const auto substations = parser.substations();
    for (auto iterator = substations.cbegin(); iterator != substations.cend(); ++iterator) {
        const Substation &station = iterator.value();
        const QString stationId = QStringLiteral("station/") + station.mRID;
        QVariantList stationRows, ycRows, yxRows;
        for (const FesPoint &point : station.ycPoints) {
            QVariantMap row = cimeRow(point, station, QObject::tr("遥测"));
            applyDiagnosticStatus(row, document.diagnostics);
            ycRows.append(row); stationRows.append(row); allRows.append(row);
        }
        for (const FesPoint &point : station.yxPoints) {
            QVariantMap row = cimeRow(point, station, QObject::tr("遥信"));
            applyDiagnosticStatus(row, document.diagnostics);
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

void addSection(BrowserDocument &document, const QString &id, const QString &title,
                const QVariantList &columns, const QVariantList &rows)
{
    document.navigationItems.append(navigationItem(id, title, rows.size(), 0, QStringLiteral("document")));
    document.rowsBySection.insert(id, rows);
    document.columnsBySection.insert(id, columns);
    document.sectionTitles.insert(id, title);
    if (document.defaultSection.isEmpty() && !rows.isEmpty())
        document.defaultSection = id;
}

QVariantList xmlRows(const XmlDocument &document, const QVector<int> &roots)
{
    QVariantList rows;
    QVector<QPair<int, int>> pending;
    for (auto iterator = roots.crbegin(); iterator != roots.crend(); ++iterator)
        pending.append({*iterator, 0});
    while (!pending.isEmpty()) {
        const auto [index, depth] = pending.takeLast();
        if (index < 0 || index >= document.nodes.size())
            continue;
        const XmlNode &node = document.nodes.at(index);
        QVariantList attributes;
        QStringList attributeText;
        for (auto iterator = node.attributes.cbegin(); iterator != node.attributes.cend(); ++iterator) {
            attributes.append(item(iterator.key(), iterator.value()));
            attributeText.append(iterator.key() + QLatin1Char('=') + iterator.value());
        }
        const QString element = node.name.isEmpty() ? QStringLiteral("#text") : node.qualifiedName;
        rows.append(QVariantMap{{QStringLiteral("index"), index},
            {QStringLiteral("depth"), depth}, {QStringLiteral("element"), element},
            {QStringLiteral("name"), node.attributes.value(QStringLiteral("name"))},
            {QStringLiteral("reference"), node.attributes.value(QStringLiteral("iedName"),
                 node.attributes.value(QStringLiteral("ref")))},
            {QStringLiteral("text"), node.text.trimmed()},
            {QStringLiteral("attributes"), attributeText.join(QStringLiteral("; "))},
            {QStringLiteral("_details"), QVariantList{
                 item(QObject::tr("节点索引"), index), item(QObject::tr("层级"), depth),
                 item(QObject::tr("父节点索引"), node.parent),
                 item(QObject::tr("命名空间"), node.namespaceUri), item(QObject::tr("文本"), node.text)}},
            {QStringLiteral("_source"), attributes}});
        for (auto iterator = node.children.crbegin(); iterator != node.children.crend(); ++iterator)
            pending.append({*iterator, depth + 1});
    }
    return rows;
}

BrowserDocument buildCcd(const QString &path, QString *error)
{
    BrowserDocument document;
    document.viewerKind = QStringLiteral("ccd");
    document.fileType = QStringLiteral("CCD");
    document.title = QObject::tr("CCD 装置配置浏览");
    const auto parsed = CcdParser::parse(path);
    if (!parsed) {
        *error = parsed.error().message;
        return document;
    }
    const CcdDocument &ccd = parsed.value();
    const QVariantList columns{
        column(QStringLiteral("index"), QObject::tr("节点"), 70),
        column(QStringLiteral("depth"), QObject::tr("层级"), 60),
        column(QStringLiteral("element"), QObject::tr("元素"), 150),
        column(QStringLiteral("name"), QObject::tr("名称"), 180),
        column(QStringLiteral("reference"), QObject::tr("关联"), 180),
        column(QStringLiteral("text"), QObject::tr("文本"), 160),
        column(QStringLiteral("attributes"), QObject::tr("属性"), 420)};
    struct Section {
        QString id;
        QString title;
        QVector<int> roots;
    };
    const QVector<Section> sections{
        {QStringLiteral("goosepub"), QObject::tr("GOOSE 发布"), ccd.goosePublications},
        {QStringLiteral("goosesub"), QObject::tr("GOOSE 订阅"), ccd.gooseSubscriptions},
        {QStringLiteral("svpub"), QObject::tr("SV 发布"), ccd.svPublications},
        {QStringLiteral("svsub"), QObject::tr("SV 订阅"), ccd.svSubscriptions},
        {QStringLiteral("crc"), QObject::tr("CRC"), ccd.checksums},
        {QStringLiteral("extensions"), QObject::tr("扩展配置"), ccd.extensions}};
    int rowCount = 0;
    int populatedSections = 0;
    for (const Section &section : sections) {
        const QVariantList rows = xmlRows(ccd.document, section.roots);
        if (!section.roots.isEmpty())
            ++populatedSections;
        rowCount += rows.size();
        addSection(document, section.id, section.title, columns, rows);
    }
    if (document.defaultSection.isEmpty())
        document.defaultSection = QStringLiteral("goosepub");
    document.summary = {{QStringLiteral("rowCount"), rowCount},
                        {QStringLiteral("primaryCount"), populatedSections},
                        {QStringLiteral("secondaryCount"), ccd.document.nodes.size()},
                        {QStringLiteral("iedName"), ccd.iedName},
                        {QStringLiteral("validationAvailable"), false}};
    return document;
}

// Pairing belongs to the file-open use case; decoding remains in Core.
QString companionPath(const QString &path, const QString &extension, QString *error)
{
    const QFileInfo selected(path);
    QStringList matches;
    const auto files = selected.dir().entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &file : files) {
        if (file.completeBaseName() == selected.completeBaseName()
            && file.suffix().compare(extension, Qt::CaseInsensitive) == 0)
            matches.append(file.absoluteFilePath());
    }
    if (matches.size() != 1) {
        *error = matches.isEmpty()
            ? QObject::tr("缺少配对文件：%1.%2（应与所选文件位于同一目录）。")
                  .arg(selected.completeBaseName(), extension)
            : QObject::tr("发现多个同名 %1 配对文件，请保留唯一配对文件。").arg(extension);
        return {};
    }
    return matches.first();
}

BrowserDocument buildComtrade(const QString &path, QString *error)
{
    BrowserDocument document;
    document.viewerKind = QStringLiteral("comtrade");
    document.fileType = QStringLiteral("CFG/DAT");
    document.title = QObject::tr("COMTRADE 录波浏览");
    const bool isDat = QFileInfo(path).suffix().compare(QLatin1String("dat"), Qt::CaseInsensitive) == 0;
    const QString companion = companionPath(path, isDat ? QStringLiteral("cfg") : QStringLiteral("dat"), error);
    if (companion.isEmpty()) return document;
    const auto parsed = ComtradeParser::parse(isDat ? companion : path, isDat ? path : companion);
    if (!parsed) {
        *error = parsed.error().message;
        return document;
    }
    const auto &record = parsed.value();
    document.waveformChannels.reserve(record.analogChannels.size() + record.digitalChannels.size());
    for (const auto &channel : record.analogChannels)
        document.waveformChannels.append(
            {QStringLiteral("A%1 · %2").arg(channel.number).arg(channel.name),
             channel.unit, false, {}});
    for (const auto &channel : record.digitalChannels)
        document.waveformChannels.append(
            {QStringLiteral("D%1 · %2").arg(channel.number).arg(channel.name),
             QString(), true, {}});
    QVariantList metadata;
    const QVariantList fields = {
        item(QObject::tr("厂站"), record.station), item(QObject::tr("装置"), record.device),
        item(QObject::tr("版本"), record.revision), item(QObject::tr("DAT 编码"), record.dataFormat),
        item(QObject::tr("频率 / Hz"), record.frequency), item(QObject::tr("开始时间"), record.startTime),
        item(QObject::tr("触发时间"), record.triggerTime), item(QObject::tr("采样数"), record.samples.size()),
        item(QObject::tr("CFG 文件"), isDat ? companion : path),
        item(QObject::tr("DAT 文件"), isDat ? path : companion)};
    for (const QVariant &field : fields) metadata.append(field);
    addSection(document, QStringLiteral("metadata"), QObject::tr("录波信息"),
               {column("label", QObject::tr("项目"), 180), column("value", QObject::tr("值"), 400)}, metadata);
    QVariantList channels;
    for (const auto &channel : record.analogChannels) {
        channels.append(QVariantMap{{"number", channel.number}, {"name", channel.name},
            {"type", QObject::tr("模拟量")}, {"unit", channel.unit}, {"phase", channel.phase},
            {"_details", QVariantList{item("a", channel.multiplier), item("b", channel.offset),
                item(QObject::tr("回路"), channel.circuit), item(QObject::tr("一次值"), channel.primary),
                item(QObject::tr("二次值"), channel.secondary), item("P/S", channel.primarySecondary),
                item(QObject::tr("偏移 / μs"), channel.skewMicroseconds)}}});
    }
    for (const auto &channel : record.digitalChannels) {
        channels.append(QVariantMap{{"number", channel.number}, {"name", channel.name},
            {"type", QObject::tr("状态量")}, {"phase", channel.phase},
            {"_details", QVariantList{item(QObject::tr("回路"), channel.circuit),
                item(QObject::tr("正常状态"), channel.normalState ? 1 : 0)}}});
    }
    addSection(document, "channels", QObject::tr("通道"),
        {column("number", QObject::tr("通道号"), 90), column("type", QObject::tr("类型"), 100),
         column("name", QObject::tr("名称"), 220), column("phase", QObject::tr("相别"), 90),
         column("unit", QObject::tr("单位"), 90)}, channels);
    QVariantList rates;
    for (const auto &rate : record.sampleRates)
        rates.append(QVariantMap{{"rate", rate.samplesPerSecond}, {"end", rate.endSample}});
    addSection(document, "rates", QObject::tr("采样率"),
        {column("rate", QObject::tr("采样率 / Hz"), 180), column("end", QObject::tr("结束采样号"), 180)}, rates);
    QVariantList sampleColumns{column("number", QObject::tr("采样号"), 90),
                               column("time", QObject::tr("相对时间 / s"), 170)};
    for (int i = 0; i < record.analogChannels.size(); ++i)
        sampleColumns.append(column(QStringLiteral("a%1").arg(i),
            QStringLiteral("A%1 %2 [%3]").arg(record.analogChannels[i].number)
                .arg(record.analogChannels[i].name, record.analogChannels[i].unit), 170));
    for (int i = 0; i < record.digitalChannels.size(); ++i)
        sampleColumns.append(column(QStringLiteral("d%1").arg(i),
            QStringLiteral("D%1 %2").arg(record.digitalChannels[i].number).arg(record.digitalChannels[i].name), 150));
    QVariantList samples;
    samples.reserve(record.samples.size());
    for (const auto &sample : record.samples) {
        QVariantMap row{{"number", sample.number}, {"time", sample.timeSeconds}};
        for (int i = 0; i < sample.analog.size(); ++i)
        {
            row.insert(QStringLiteral("a%1").arg(i), sample.analog[i]);
            document.waveformChannels[i].samples.append({sample.timeSeconds, sample.analog[i]});
        }
        for (int i = 0; i < sample.digital.size(); ++i)
        {
            row.insert(QStringLiteral("d%1").arg(i), sample.digital[i] ? 1 : 0);
            document.waveformChannels[record.analogChannels.size() + i].samples.append(
                {sample.timeSeconds, sample.digital[i] ? 1.0 : 0.0});
        }
        samples.append(row);
    }
    addSection(document, "samples", QObject::tr("采样数据（a × 原始值 + b）"), sampleColumns, samples);
    document.summary = {{"rowCount", samples.size()}, {"primaryCount", channels.size()},
                        {"secondaryCount", rates.size()}, {"validationAvailable", false}};
    return document;
}

BrowserDocument buildSvg(const QString &path, QString *error)
{
    BrowserDocument document;
    document.viewerKind = QStringLiteral("svg");
    document.fileType = QStringLiteral("SVG");
    document.title = QObject::tr("SVG 结构浏览");
    const auto parsed = SvgParser::parse(path);
    if (!parsed) {
        *error = parsed.error().message;
        return document;
    }
    const auto &graphic = parsed.value();
    QVariantList rows, layers;
    for (int index = 0; index < graphic.document.nodes.size(); ++index) {
        const auto &node = graphic.document.nodes[index];
        QVariantList attributes;
        QStringList attributeText;
        for (auto it = node.attributes.cbegin(); it != node.attributes.cend(); ++it) {
            attributes.append(item(it.key(), it.value()));
            attributeText.append(it.key() + "=" + it.value());
        }
        QVariantMap row{{"index", index}, {"parent", node.parent},
            {"name", node.name.isEmpty() ? QStringLiteral("#text") : node.qualifiedName},
            {"id", node.attributes.value("id")}, {"text", node.text},
            {"attributes", attributeText.join("; ")},
            {"_details", QVariantList{item(QObject::tr("节点索引"), index),
                item(QObject::tr("父节点索引"), node.parent), item(QObject::tr("命名空间"), node.namespaceUri),
                item(QObject::tr("文本"), node.text)}}, {"_source", attributes}};
        rows.append(row);
        if (node.name == QLatin1String("g")) layers.append(row);
    }
    const QVariantList columns{column("index", QObject::tr("节点"), 70), column("parent", QObject::tr("父节点"), 80),
        column("name", QObject::tr("元素"), 140), column("id", "ID", 160),
        column("text", QObject::tr("文本"), 200), column("attributes", QObject::tr("属性"), 400)};
    addSection(document, "elements", QObject::tr("全部节点（文档顺序）"), columns, rows);
    addSection(document, "layers", QObject::tr("分组"), columns, layers);
    document.summary = {{"rowCount", rows.size()}, {"primaryCount", layers.size()},
                        {"secondaryCount", graphic.elementsById.size()}, {"validationAvailable", false}};
    return document;
}

BrowserDocument buildDwg(const QString &path, QString *error)
{
    BrowserDocument document;
    document.viewerKind = QStringLiteral("dwg");
    document.fileType = QStringLiteral("DWG");
    document.title = QObject::tr("DWG 图纸浏览");

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QObject::tr("无法读取 DWG 文件。");
        return document;
    }
    const QByteArray signature = file.read(6);
    if (signature.size() != 6 || !signature.startsWith("AC10")) {
        *error = QObject::tr("文件不是有效的 DWG 图纸。");
        return document;
    }
    document.summary = {{QStringLiteral("rowCount"), 0},
                        {QStringLiteral("validationAvailable"), false},
                        {QStringLiteral("dwgVersion"), QString::fromLatin1(signature)}};
    return document;
}

} // namespace


namespace FileBrowserAdapter {

QString viewerKind(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("dwg")) return QStringLiteral("dwg");
    if (suffix == QLatin1String("svg")) return QStringLiteral("svg");
    if (suffix == QLatin1String("ccd")) return QStringLiteral("ccd");
    if (suffix == QLatin1String("cfg") || suffix == QLatin1String("dat"))
        return QStringLiteral("comtrade");
    if (suffix == QLatin1String("rcd")) return QStringLiteral("rcd");
    if (suffix == QLatin1String("xls") || suffix == QLatin1String("xlsx")
        || suffix == QLatin1String("csv"))
        return QStringLiteral("pointtable");
    if (suffix == QLatin1String("e") || suffix == QLatin1String("cime"))
        return QStringLiteral("cime");
    return {};
}

BrowserDocument load(const QString &path, const QString &kind, QString *error)
{
    if (kind == QLatin1String("dwg")) return buildDwg(path, error);
    if (kind == QLatin1String("comtrade")) return buildComtrade(path, error);
    if (kind == QLatin1String("ccd")) return buildCcd(path, error);
    if (kind == QLatin1String("svg")) return buildSvg(path, error);
    if (kind == QLatin1String("rcd"))
        return buildRcd(path, error);
    if (kind == QLatin1String("pointtable"))
        return buildPointTable(path, error);
    if (kind == QLatin1String("cime"))
        return buildCime(path, error);
    *error = QObject::tr("不支持的文件类型。");
    return {};
}

} // namespace FileBrowserAdapter
