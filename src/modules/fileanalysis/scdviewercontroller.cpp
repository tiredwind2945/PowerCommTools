#include "scdviewercontroller.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSet>
#include <QtConcurrentRun>

#include <powercomm/data/parser/scdparser.h>
#include <powercomm/data/validation/scdvalidator.h>

using namespace PowerComm::Data;
using namespace PowerComm::Validation;

namespace {

QString present(const QString &value)
{
    return value.isEmpty() ? QStringLiteral("-") : value;
}

QVariantMap detail(const QString &label, const QVariant &value, bool link = false)
{
    return {{QStringLiteral("label"), label},
            {QStringLiteral("value"), value.toString().isEmpty() ? QStringLiteral("-") : value},
            {QStringLiteral("link"), link}};
}

QString logicalNodeName(const SclLogicalNodeInfo &node)
{
    return node.prefix + node.lnClass + node.inst;
}

QString fileSizeText(qint64 bytes)
{
    if (bytes < 1024)
        return QObject::tr("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QObject::tr("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QObject::tr("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
}

QString nodeKindText(ScdTreeModel::NodeKind kind)
{
    switch (kind) {
    case ScdTreeModel::NodeKind::Ied: return QStringLiteral("IED");
    case ScdTreeModel::NodeKind::AccessPoint: return QStringLiteral("AccessPoint");
    case ScdTreeModel::NodeKind::LogicalDevice: return QStringLiteral("LD");
    case ScdTreeModel::NodeKind::LogicalNode: return QStringLiteral("LN");
    case ScdTreeModel::NodeKind::DataObject: return QStringLiteral("DO");
    case ScdTreeModel::NodeKind::DataSet: return QStringLiteral("DataSet");
    case ScdTreeModel::NodeKind::Report: return QStringLiteral("ReportControl");
    case ScdTreeModel::NodeKind::DataSetGroup: return QStringLiteral("DataSet");
    case ScdTreeModel::NodeKind::ReportGroup: return QStringLiteral("ReportControl");
    case ScdTreeModel::NodeKind::Root: return QStringLiteral("SCL");
    }
    return {};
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

QVector<ValidationIssueModel::Issue> validationIssues(const ValidateResult &result)
{
    QVector<ValidationIssueModel::Issue> issues;
    issues.reserve(result.items.size());
    for (const ValidateItem &item : result.items) {
        if (item.severity == ValidationSeverity::Pass)
            continue;
        ValidationIssueModel::Issue issue;
        issue.severity = severityText(item.severity);
        issue.category = item.category;
        issue.code = item.code;
        issue.title = item.title;
        issue.description = item.description;
        issue.objectName = item.objectName;
        issue.suggestion = item.suggestion;
        issue.location = item.lineNumber > 0
            ? QObject::tr("第 %1 行 / 记录").arg(item.lineNumber) : item.objectName;
        issue.targetValue = item.objectName;
        issues.append(std::move(issue));
    }
    return issues;
}

} // namespace

ScdViewerController::ScdViewerController(QObject *parent)
    : QObject(parent)
    , m_loadWatcher(this)
    , m_treeModel(this)
    , m_dataObjectModel(this)
    , m_validationIssueModel(this)
{
    connect(&m_comparisonWatcher, &QFutureWatcherBase::finished, this, [this] {
        m_comparisonModel.setRows(m_comparisonWatcher.result());
        m_comparisonBusy = false;
        emit comparisonChanged();
    });

    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_loadWatcher.result());
        m_loading = false;
        emit loadingChanged();
    });
}

bool ScdViewerController::loading() const { return m_loading; }
bool ScdViewerController::hasDocument() const { return !m_filePath.isEmpty(); }
QString ScdViewerController::errorMessage() const { return m_errorMessage; }
QString ScdViewerController::statusMessage() const { return m_statusMessage; }
QString ScdViewerController::fileName() const { return QFileInfo(m_filePath).fileName(); }
QString ScdViewerController::filePath() const { return m_filePath; }
QString ScdViewerController::fileType() const
{
    if (m_filePath.isEmpty())
        return {};
    return QStringLiteral("IEC 61850 %1").arg(QFileInfo(m_filePath).suffix().toUpper());
}
QString ScdViewerController::fileSize() const { return m_fileSize; }
QString ScdViewerController::modifiedTime() const { return m_modifiedTime; }
QString ScdViewerController::sclEdition() const { return m_sclEdition; }
QString ScdViewerController::selectionTitle() const { return m_selectionTitle; }
QString ScdViewerController::selectionSubtitle() const { return m_selectionSubtitle; }
QString ScdViewerController::selectionKind() const { return m_selectionKind; }
QString ScdViewerController::currentLocation() const { return m_currentLocation; }
QVariantList ScdViewerController::detailRows() const { return m_detailRows; }
QVariantMap ScdViewerController::dataSetSummary() const { return m_dataSetSummary; }
QVariantMap ScdViewerController::reportSummary() const { return m_reportSummary; }
QVariantMap ScdViewerController::communicationSummary() const
{
    return m_communicationSummary;
}
QVariantList ScdViewerController::communicationAddresses() const
{
    return m_communicationAddresses;
}
QAbstractItemModel *ScdViewerController::treeModel() { return &m_treeModel; }
QAbstractItemModel *ScdViewerController::dataObjectModel() { return &m_dataObjectModel; }
QAbstractItemModel *ScdViewerController::validationModel() { return &m_validationIssueModel; }
QVariantMap ScdViewerController::validationSummary() const
{
    return m_validationIssueModel.summary();
}

QVariantMap ScdViewerController::documentSummary() const
{
    int logicalDeviceCount = 0;
    int logicalNodeCount = 0;
    int dataObjectCount = 0;
    for (const SclIedModel &ied : m_document.ieds) {
        for (const SclAccessPointModel &accessPoint : ied.accessPoints) {
            logicalDeviceCount += accessPoint.logicalDevices.size();
            for (const SclLogicalDeviceInfo &logicalDevice : accessPoint.logicalDevices) {
                logicalNodeCount += logicalDevice.logicalNodes.size();
                for (const SclLogicalNodeInfo &logicalNode : logicalDevice.logicalNodes)
                    dataObjectCount += logicalNode.dataObjects.size();
            }
        }
    }
    return {{QStringLiteral("iedCount"), m_document.ieds.size()},
            {QStringLiteral("logicalDeviceCount"), logicalDeviceCount},
            {QStringLiteral("logicalNodeCount"), logicalNodeCount},
            {QStringLiteral("dataObjectCount"), dataObjectCount},
            {QStringLiteral("dataSetCount"), m_document.dataSets.size()},
            {QStringLiteral("reportCount"), m_document.reportControls.size()}};
}

void ScdViewerController::openFile(const QUrl &fileUrl)
{
    if (loading()) {
        m_statusMessage = tr("正在解析当前文件，请稍候。");
        emit statusMessageChanged();
        return;
    }
    if (!fileUrl.isLocalFile()) {
        m_errorMessage = tr("请选择本地 SCL 文件。");
        emit errorMessageChanged();
        return;
    }
    const QString path = QFileInfo(fileUrl.toLocalFile()).absoluteFilePath();
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (!QStringList{QStringLiteral("scd"), QStringLiteral("cid"), QStringLiteral("icd"),
                     QStringLiteral("ssd")}.contains(suffix)) {
        m_errorMessage = tr("暂不支持该文件类型，请选择 SCD、CID、ICD 或 SSD 文件。");
        emit errorMessageChanged();
        return;
    }

    // Remain busy until the GUI thread has committed the result, not just until
    // the worker finishes; another open must not overtake the queued completion.
    m_loading = true;
    m_pendingPath = path;
    m_validationIssueModel.clear();
    m_errorMessage.clear();
    m_statusMessage = tr("正在解析 %1…").arg(QFileInfo(path).fileName());
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
    m_loadWatcher.setFuture(QtConcurrent::run([path] {
        LoadResult result;
        result.path = path;
        const QFileInfo fileInfo(path);
        result.size = fileSizeText(fileInfo.size());
        result.modifiedTime = fileInfo.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        ScdParser parser;
        const auto status = parser.parse(path);
        if (!status) {
            result.error = status.error().message;
            return result;
        }
        result.model = parser.model();
        const CommunicationInfo &communication = parser.communication();
        for (const SubNetworkInfo &subNetwork : communication.subnetworks) {
            for (const ConnectedAPInfo &connected : subNetwork.connectedAPs) {
                result.communicationByIed[connected.iedName].append(QVariantMap{
                    {QStringLiteral("accessPoint"), connected.apName},
                    {QStringLiteral("subNetwork"), subNetwork.name},
                    {QStringLiteral("ip"), connected.address.ip},
                    {QStringLiteral("subnet"), connected.address.subnet},
                    {QStringLiteral("gateway"), connected.address.gateway},
                    {QStringLiteral("mac"), connected.address.mac}});
            }
        }
        ScdValidator validator(parser.getIED());
        ValidateResult validation;
        validator.validate(validation);
        result.validationIssues = validationIssues(validation);
        result.edition = parser.scdVersionInfo().edition;
        return result;
    }));
    emit loadingChanged();
}

void ScdViewerController::reload()
{
    if (!m_filePath.isEmpty())
        openFile(QUrl::fromLocalFile(m_filePath));
}

void ScdViewerController::closeFile()
{
    if (loading()) {
        m_statusMessage = tr("文件解析完成后才能关闭。");
        emit statusMessageChanged();
        return;
    }
    m_document = {};
    m_communicationByIed.clear();
    m_validationIssueModel.clear();
    m_filePath.clear();
    m_fileSize.clear();
    m_modifiedTime.clear();
    m_sclEdition.clear();
    m_errorMessage.clear();
    m_statusMessage.clear();
    m_treeModel.setDocument({});
    clearSelection();
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
}

void ScdViewerController::setSearchText(const QString &searchText)
{
    m_treeModel.setSearchText(searchText);
    selectNode(m_treeModel.defaultIndex());
}

void ScdViewerController::selectNode(const QModelIndex &index)
{
    const ScdTreeModel::Node *node = m_treeModel.nodeForIndex(index);
    if (!node) {
        clearSelection();
        return;
    }
    updateSelection(*node);
}

void ScdViewerController::validateCurrentFile()
{
    if (!hasDocument())
        return;
    const QVariantMap summary = validationSummary();
    m_statusMessage = tr("基础校验完成：%1 个错误，%2 个警告。")
        .arg(summary.value(QStringLiteral("errorCount")).toInt())
        .arg(summary.value(QStringLiteral("warningCount")).toInt());
    emit statusMessageChanged();
}

void ScdViewerController::dismissStatusMessage()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    emit statusMessageChanged();
}

void ScdViewerController::setValidationSeverityFilter(const QString &severity)
{
    m_validationIssueModel.setSeverityFilter(severity);
}

void ScdViewerController::setValidationTextFilter(const QString &text)
{
    m_validationIssueModel.setTextFilter(text);
}

bool ScdViewerController::locateValidationIssue(int row)
{
    const ValidationIssueModel::Issue *issue = m_validationIssueModel.issueAt(row);
    if (!issue || issue->targetValue.toString().isEmpty())
        return false;

    const QModelIndex target = m_treeModel.indexForIdentity(issue->targetValue.toString());
    if (!target.isValid()) {
        m_statusMessage = tr("未能在模型树中定位 %1。").arg(issue->targetValue.toString());
        emit statusMessageChanged();
        return false;
    }
    selectNode(target);
    m_statusMessage = tr("已定位校验问题：%1。").arg(issue->title);
    emit statusMessageChanged();
    return true;
}

bool ScdViewerController::compareWith(QObject *newDocument)
{
    const auto *other = qobject_cast<const ScdViewerController *>(newDocument);
    if (m_comparisonBusy || !other || other == this || loading() || other->loading()
        || !hasDocument() || !other->hasDocument())
        return false;

    // The worker owns implicitly shared snapshots, not GUI objects or transient tab pointers.
    m_comparisonBusy = true;
    m_comparisonModel.setRows({});
    emit comparisonChanged();
    m_comparisonWatcher.setFuture(QtConcurrent::run(
        [oldModel = m_document, oldAddresses = m_communicationByIed,
         newModel = other->m_document, newAddresses = other->m_communicationByIed] {
        return SclComparisonModel::compare(oldModel, oldAddresses, newModel, newAddresses);
    }));
    return true;
}

QModelIndex ScdViewerController::locateComparisonObject(const QString &category, const QString &path)
{
    if (!hasDocument() || loading() || path.isEmpty())
        return {};
    using Kind = ScdTreeModel::NodeKind;
    const auto kind = category == QLatin1String("point") ? Kind::DataObject
                    : category == QLatin1String("dataset") ? Kind::DataSet
                    : category == QLatin1String("report") ? Kind::Report
                    : category == QLatin1String("ied") || !path.contains(QLatin1Char('/')) ? Kind::Ied
                    : Kind::AccessPoint;
    auto target = m_treeModel.exactIndexForPath(kind, path);
    if (!target.isValid()) {
        m_treeModel.setSearchText({});
        target = m_treeModel.exactIndexForPath(kind, path);
    }
    if (!target.isValid())
        return {};
    selectNode(target);
    return target;
}

void ScdViewerController::copyText(const QString &text)
{
    if (QGuiApplication::clipboard())
        QGuiApplication::clipboard()->setText(text);
}

const SclIedModel *ScdViewerController::iedForNode(const ScdTreeModel::Node &node) const
{
    return node.ied >= 0 && node.ied < m_document.ieds.size()
        ? &m_document.ieds.at(node.ied) : nullptr;
}

const SclAccessPointModel *ScdViewerController::accessPointForNode(
    const ScdTreeModel::Node &node) const
{
    const SclIedModel *ied = iedForNode(node);
    return ied && node.accessPoint >= 0 && node.accessPoint < ied->accessPoints.size()
        ? &ied->accessPoints.at(node.accessPoint) : nullptr;
}

const SclLogicalDeviceInfo *ScdViewerController::logicalDeviceForNode(
    const ScdTreeModel::Node &node) const
{
    const SclAccessPointModel *accessPoint = accessPointForNode(node);
    return accessPoint && node.logicalDevice >= 0
            && node.logicalDevice < accessPoint->logicalDevices.size()
        ? &accessPoint->logicalDevices.at(node.logicalDevice) : nullptr;
}

const SclLogicalNodeInfo *ScdViewerController::logicalNodeForNode(
    const ScdTreeModel::Node &node) const
{
    const SclLogicalDeviceInfo *logicalDevice = logicalDeviceForNode(node);
    return logicalDevice && node.logicalNode >= 0
            && node.logicalNode < logicalDevice->logicalNodes.size()
        ? &logicalDevice->logicalNodes.at(node.logicalNode) : nullptr;
}

const SclDataObjectInfo *ScdViewerController::dataObjectForNode(
    const ScdTreeModel::Node &node) const
{
    const SclLogicalNodeInfo *logicalNode = logicalNodeForNode(node);
    return logicalNode && node.dataObject >= 0 && node.dataObject < logicalNode->dataObjects.size()
        ? &logicalNode->dataObjects.at(node.dataObject) : nullptr;
}

void ScdViewerController::applyLoadResult(LoadResult result)
{
    if (result.path != m_pendingPath)
        return;
    if (!result.error.isEmpty()) {
        m_validationIssueModel.clear();
        m_errorMessage = result.error;
        m_statusMessage = tr("文件解析失败。");
        emit errorMessageChanged();
        emit statusMessageChanged();
        emit validationChanged();
        return;
    }
    m_document = std::move(result.model);
    m_communicationByIed = std::move(result.communicationByIed);
    m_validationIssueModel.setIssues(std::move(result.validationIssues));
    m_filePath = result.path;
    m_fileSize = result.size;
    m_modifiedTime = result.modifiedTime;
    m_sclEdition = result.edition;
    m_errorMessage.clear();
    m_statusMessage = tr("解析完成：%1 个 IED，%2 个 DataSet，%3 个 ReportControl。")
        .arg(m_document.ieds.size()).arg(m_document.dataSets.size())
        .arg(m_document.reportControls.size());
    m_treeModel.setDocument(m_document);
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
    selectNode(m_treeModel.defaultIndex());
}

void ScdViewerController::clearSelection()
{
    m_selectionTitle.clear();
    m_selectionSubtitle.clear();
    m_selectionKind.clear();
    m_currentLocation.clear();
    m_detailRows.clear();
    m_dataSetSummary.clear();
    m_reportSummary.clear();
    m_communicationSummary.clear();
    m_communicationAddresses.clear();
    m_dataObjectModel.setRows({});
    emit selectionChanged();
}

void ScdViewerController::appendObjects(const SclLogicalNodeInfo &node,
                                        const QString &path,
                                        QVector<ScdDataObjectModel::Row> &rows) const
{
    for (const SclDataObjectInfo &object : node.dataObjects) {
        QSet<QString> constraints;
        for (const SclDataAttributeInfo &attribute : object.attributes) {
            if (!attribute.fc.isEmpty())
                constraints.insert(attribute.fc);
        }
        QStringList sortedConstraints = constraints.values();
        sortedConstraints.sort();
        rows.append({path + QStringLiteral(".") + object.name,
                     object.cdc,
                     sortedConstraints.join(QStringLiteral(" / ")),
                     object.type,
                     object.desc,
                     object.dataSets.join(QStringLiteral(", ")),
                     tr("未配置")});
    }
}

void ScdViewerController::updateSelection(const ScdTreeModel::Node &node)
{
    m_selectionKind = nodeKindText(node.kind);
    m_selectionTitle = node.name;
    m_selectionSubtitle = node.description;
    m_currentLocation = node.path;
    m_detailRows.clear();
    QVector<ScdDataObjectModel::Row> objectRows;

    const SclIedModel *ied = iedForNode(node);
    const SclAccessPointModel *accessPoint = accessPointForNode(node);
    const SclLogicalDeviceInfo *logicalDevice = logicalDeviceForNode(node);
    const SclLogicalNodeInfo *logicalNode = logicalNodeForNode(node);
    const SclDataObjectInfo *dataObject = dataObjectForNode(node);

    if (node.kind == ScdTreeModel::NodeKind::Ied && ied) {
        int logicalDeviceCount = 0;
        int logicalNodeCount = 0;
        for (const auto &ap : ied->accessPoints) {
            logicalDeviceCount += ap.logicalDevices.size();
            for (const auto &ld : ap.logicalDevices)
                logicalNodeCount += ld.logicalNodes.size();
        }
        m_detailRows = {detail(tr("类型"), tr("IED（智能电子设备）")),
                        detail(tr("名称"), ied->name), detail(tr("描述"), ied->desc),
                        detail(tr("制造商"), ied->manufacturer), detail(tr("设备类型"), ied->type),
                        detail(tr("配置版本"), ied->configVersion),
                        detail(tr("AccessPoint"), ied->accessPoints.size()),
                        detail(tr("LD 数量"), logicalDeviceCount),
                        detail(tr("LN 数量"), logicalNodeCount)};
        for (const auto &ap : ied->accessPoints) {
            for (const auto &ld : ap.logicalDevices) {
                for (const auto &ln : ld.logicalNodes)
                    appendObjects(ln, ied->name + QStringLiteral("/") + ld.inst
                                      + QStringLiteral("/") + logicalNodeName(ln), objectRows);
            }
        }
    } else if (node.kind == ScdTreeModel::NodeKind::AccessPoint && ied && accessPoint) {
        int logicalNodeCount = 0;
        for (const auto &ld : accessPoint->logicalDevices)
            logicalNodeCount += ld.logicalNodes.size();
        m_detailRows = {detail(tr("类型"), QStringLiteral("AccessPoint")),
                        detail(tr("名称"), accessPoint->name), detail(tr("所属 IED"), ied->name, true),
                        detail(tr("LD 数量"), accessPoint->logicalDevices.size()),
                        detail(tr("LN 数量"), logicalNodeCount)};
        for (const auto &ld : accessPoint->logicalDevices) {
            for (const auto &ln : ld.logicalNodes)
                appendObjects(ln, ied->name + QStringLiteral("/") + ld.inst
                                  + QStringLiteral("/") + logicalNodeName(ln), objectRows);
        }
    } else if (node.kind == ScdTreeModel::NodeKind::LogicalDevice && ied && logicalDevice) {
        m_detailRows = {detail(tr("类型"), tr("LD（逻辑设备）")),
                        detail(tr("inst"), logicalDevice->inst), detail(tr("ldName"), logicalDevice->name),
                        detail(tr("所属 IED"), ied->name, true), detail(tr("描述"), logicalDevice->desc),
                        detail(tr("LN 数量"), logicalDevice->logicalNodes.size()),
                        detail(tr("SCL 路径"), node.path)};
        for (const auto &ln : logicalDevice->logicalNodes)
            appendObjects(ln, ied->name + QStringLiteral("/") + logicalDevice->inst
                              + QStringLiteral("/") + logicalNodeName(ln), objectRows);
    } else if (node.kind == ScdTreeModel::NodeKind::LogicalNode && ied && logicalDevice
               && logicalNode) {
        m_detailRows = {detail(tr("类型"), tr("LN（逻辑节点）")),
                        detail(tr("lnClass"), logicalNode->lnClass),
                        detail(tr("prefix"), logicalNode->prefix), detail(tr("inst"), logicalNode->inst),
                        detail(tr("lnType"), logicalNode->lnType), detail(tr("所属 IED"), ied->name, true),
                        detail(tr("所属 LD"), logicalDevice->inst, true), detail(tr("描述"), logicalNode->desc),
                        detail(tr("SCL 路径"), node.path)};
        appendObjects(*logicalNode, node.path, objectRows);
    } else if (node.kind == ScdTreeModel::NodeKind::DataObject && ied && logicalDevice
               && logicalNode && dataObject) {
        m_detailRows = {detail(tr("类型"), tr("DO（数据对象）")),
                        detail(tr("名称"), dataObject->name), detail(tr("CDC"), dataObject->cdc),
                        detail(tr("数据类型"), dataObject->type), detail(tr("描述"), dataObject->desc),
                        detail(tr("DA / BDA 数量"), dataObject->attributes.size()),
                        detail(tr("所属 LN"), logicalNodeName(*logicalNode), true),
                        detail(tr("SCL 路径"), node.path)};
        appendObjects(*logicalNode, node.path.section(QLatin1Char('.'), 0, -2), objectRows);
        if (node.dataObject >= 0 && node.dataObject < objectRows.size())
            objectRows = {objectRows.at(node.dataObject)};
    } else if (node.kind == ScdTreeModel::NodeKind::DataSet && node.dataSet >= 0
               && node.dataSet < m_document.dataSets.size()) {
        const SclDataSetInfo &dataSet = m_document.dataSets.at(node.dataSet);
        m_detailRows = {detail(tr("类型"), QStringLiteral("DataSet")),
                        detail(tr("名称"), dataSet.name), detail(tr("描述"), dataSet.desc),
                        detail(tr("所属 IED"), dataSet.iedName, true),
                        detail(tr("所属 LD"), dataSet.ldInst, true),
                        detail(tr("所属 LN"), dataSet.logicalNode, true),
                        detail(tr("成员数量"), dataSet.members.size()),
                        detail(tr("SCL 路径"), node.path)};
    } else if (node.kind == ScdTreeModel::NodeKind::Report && node.report >= 0
               && node.report < m_document.reportControls.size()) {
        const SclReportControlInfo &report = m_document.reportControls.at(node.report);
        m_detailRows = {detail(tr("类型"), report.buffered ? QStringLiteral("BRCB") : QStringLiteral("URCB")),
                        detail(tr("名称"), report.name), detail(QStringLiteral("RptID"), report.reportId),
                        detail(QStringLiteral("DatSet"), report.dataSet, true),
                        detail(QStringLiteral("TrgOps"), report.triggerOptions),
                        detail(QStringLiteral("OptFlds"), report.optionalFields),
                        detail(QStringLiteral("BufTm"), report.bufferTime),
                        detail(QStringLiteral("IntgPd"), report.integrityPeriod),
                        detail(QStringLiteral("ConfRev"), report.configRevision),
                        detail(tr("SCL 路径"), node.path)};
    } else {
        m_detailRows = {detail(tr("类型"), nodeKindText(node.kind)),
                        detail(tr("名称"), node.name)};
    }

    m_dataObjectModel.setRows(std::move(objectRows));
    updateAssociationSummaries(node);
    emit selectionChanged();
}

void ScdViewerController::updateAssociationSummaries(const ScdTreeModel::Node &node)
{
    QString iedName;
    QString ldInst;
    QString lnName;
    QStringList dataSetNames;
    QStringList reportNames;
    const SclIedModel *ied = iedForNode(node);
    const SclLogicalDeviceInfo *logicalDevice = logicalDeviceForNode(node);
    const SclLogicalNodeInfo *logicalNode = logicalNodeForNode(node);
    const SclDataObjectInfo *object = dataObjectForNode(node);
    if (ied)
        iedName = ied->name;
    if (logicalDevice)
        ldInst = logicalDevice->inst;
    if (logicalNode)
        lnName = logicalNodeName(*logicalNode);
    if (object) {
        for (const QString &dataSet : object->dataSets)
            dataSetNames.append(dataSet.section(QLatin1Char('.'), -1));
        for (const QString &report : object->reportControls)
            reportNames.append(report.section(QLatin1Char('.'), -1));
    } else if (logicalNode) {
        for (const SclDataObjectInfo &dataObject : logicalNode->dataObjects) {
            for (const QString &dataSet : dataObject.dataSets)
                dataSetNames.append(dataSet.section(QLatin1Char('.'), -1));
            for (const QString &report : dataObject.reportControls)
                reportNames.append(report.section(QLatin1Char('.'), -1));
        }
        dataSetNames.removeDuplicates();
        reportNames.removeDuplicates();
    } else {
        for (const SclDataSetInfo &dataSet : m_document.dataSets) {
            if ((!iedName.isEmpty() && dataSet.iedName != iedName)
                || (!ldInst.isEmpty() && dataSet.ldInst != ldInst)
                || (!lnName.isEmpty() && dataSet.logicalNode != lnName)) {
                continue;
            }
            dataSetNames.append(dataSet.name);
        }
        for (const SclReportControlInfo &report : m_document.reportControls) {
            if ((!iedName.isEmpty() && report.iedName != iedName)
                || (!ldInst.isEmpty() && report.ldInst != ldInst)
                || (!lnName.isEmpty() && report.logicalNode != lnName)) {
                continue;
            }
            reportNames.append(report.name);
        }
    }
    if (node.kind == ScdTreeModel::NodeKind::DataSet && node.dataSet >= 0) {
        const SclDataSetInfo &dataSet = m_document.dataSets.at(node.dataSet);
        dataSetNames = {dataSet.name};
        iedName = dataSet.iedName;
    }
    if (node.kind == ScdTreeModel::NodeKind::Report && node.report >= 0) {
        const SclReportControlInfo &report = m_document.reportControls.at(node.report);
        reportNames = {report.name};
        dataSetNames = {report.dataSet};
        iedName = report.iedName;
    }

    QString dataSetName = dataSetNames.isEmpty() ? QStringLiteral("-") : dataSetNames.first();
    int memberCount = 0;
    for (const SclDataSetInfo &dataSet : m_document.dataSets) {
        if (dataSet.name == dataSetName) {
            memberCount = dataSet.members.size();
            break;
        }
    }
    m_dataSetSummary = {{QStringLiteral("name"), dataSetName},
                        {QStringLiteral("count"), dataSetNames.size()},
                        {QStringLiteral("memberCount"), memberCount}};

    QVariantMap reportSummary{{QStringLiteral("name"), reportNames.isEmpty()
                                   ? QStringLiteral("-") : reportNames.first()},
                              {QStringLiteral("count"), reportNames.size()},
                              {QStringLiteral("type"), QStringLiteral("-")},
                              {QStringLiteral("triggerOptions"), QStringLiteral("-")}};
    for (const SclReportControlInfo &report : m_document.reportControls) {
        if (!reportNames.contains(report.name))
            continue;
        reportSummary[QStringLiteral("type")] = report.buffered ? QStringLiteral("BRCB")
                                                                : QStringLiteral("URCB");
        reportSummary[QStringLiteral("triggerOptions")] = present(report.triggerOptions);
        break;
    }
    m_reportSummary = reportSummary;

    QVariantMap communication{{QStringLiteral("ied"), present(iedName)},
                              {QStringLiteral("accessPoint"), QStringLiteral("-")},
                              {QStringLiteral("ip"), QStringLiteral("-")},
                              {QStringLiteral("subNetwork"), QStringLiteral("-")},
                              {QStringLiteral("mac"), QStringLiteral("-")},
                              {QStringLiteral("count"), 0}};
    m_communicationAddresses.clear();
    const SclAccessPointModel *accessPoint = accessPointForNode(node);
    if (!iedName.isEmpty()) {
        const QVariantList addresses = m_communicationByIed.value(iedName);
        if (!accessPoint) {
            m_communicationAddresses = addresses;
        } else {
            for (const QVariant &entry : addresses) {
                if (entry.toMap().value(QStringLiteral("accessPoint")).toString() == accessPoint->name)
                    m_communicationAddresses.append(entry);
            }
        }
    }
    if (!m_communicationAddresses.isEmpty()) {
        const QVariantMap first = m_communicationAddresses.first().toMap();
        for (const QString &key : {QStringLiteral("accessPoint"), QStringLiteral("ip"),
                                   QStringLiteral("subNetwork"), QStringLiteral("mac")})
            communication[key] = present(first.value(key).toString());
    }
    communication[QStringLiteral("count")] = m_communicationAddresses.size();
    m_communicationSummary = communication;
}
