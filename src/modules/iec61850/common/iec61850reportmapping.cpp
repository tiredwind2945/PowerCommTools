#include "iec61850reportmapping.h"

#include "iec61850modelmapping.h"
#include "iec61850pointmodels.h"

#include <QCoreApplication>
#include <QStringList>

namespace PowerCommTools::Iec61850 {

using PowerComm::Iec61850::Quality;
using PowerComm::Iec61850::ReportElement;
using PowerComm::Iec61850::ReportItem;
using PowerComm::Iec61850::UtcTime;

namespace {

/// MMS Data tag 与 SCL 基本类型的对应关系。未知类型不做限制，其余必须一致，
/// 否则视为 SCL 与装置模型不一致，整条成员不落地。
bool tagMatchesBasicType(const QString &basicType, const ReportElement &element)
{
    const QString type = basicType.trimmed().toUpper();
    if (type.isEmpty())
        return true;
    if (type == QLatin1String("BOOLEAN"))
        return element.tag == 0x83;
    if (type == QLatin1String("FLOAT32") || type == QLatin1String("FLOAT64"))
        return element.tag == 0x87;
    if (type.endsWith(QLatin1Char('U')))
        return element.tag == 0x86;
    if (type.startsWith(QLatin1String("INT")) || type == QLatin1String("ENUM")
        || type == QLatin1String("CODEDENUM")) {
        return element.tag == 0x85;
    }
    if (type.startsWith(QLatin1String("VISSTRING")) || type == QLatin1String("UNICODE255")
        || type == QLatin1String("OCTET64")) {
        return element.tag == 0x8A;
    }
    if (type == QLatin1String("DBPOS") || type == QLatin1String("QUALITY")
        || type == QLatin1String("CHECK") || type == QLatin1String("TCMD")) {
        return element.tag == 0x84;
    }
    if (type == QLatin1String("TIMESTAMP") || type == QLatin1String("ENTRYTIME"))
        return element.tag == 0x91;
    return true;
}

QString joinWirePath(const QStringList &parts)
{
    return parts.join(QLatin1Char('$'));
}

} // namespace

ReportMemberResolver::ReportMemberResolver(const PowerComm::Data::SclModel &model,
                                           QVector<QString> references)
    : m_model(model)
    , m_references(std::move(references))
{
    m_rowsByReference.reserve(m_references.size());
    for (int row = 0; row < m_references.size(); ++row)
        m_rowsByReference.insert(m_references.at(row), row);
}

QVector<int> ReportMemberResolver::rowsUnderObject(const QString &objectPrefix) const
{
    QVector<int> rows;
    const QString prefix = objectPrefix + QLatin1Char('$');
    for (int row = 0; row < m_references.size(); ++row) {
        if (m_references.at(row).startsWith(prefix))
            rows.append(row);
    }
    return rows;
}

ReportMemberResolver::ObjectRef ReportMemberResolver::findObject(
    const QString &domain, const QString &lnName, const QVector<QString> &rest) const
{
    if (rest.isEmpty())
        return {};
    for (const auto &ied : m_model.ieds) {
        for (const auto &accessPoint : ied.accessPoints) {
            for (const auto &logicalDevice : accessPoint.logicalDevices) {
                if (logicalDeviceDomain(ied, logicalDevice) != domain)
                    continue;
                for (const auto &logicalNode : logicalDevice.logicalNodes) {
                    if (logicalNodeName(logicalNode) != lnName)
                        continue;
                    for (const auto &object : logicalNode.dataObjects) {
                        // 只支持顶层数据对象 + SDO 路径：doName 在 SCL 里用点分表示嵌套。
                        if (object.name.compare(rest.first(), Qt::CaseInsensitive) != 0)
                            continue;
                        ObjectRef ref;
                        ref.object = &object;
                        ref.prefix = rest.mid(1).join(QLatin1Char('.'));
                        return ref;
                    }
                }
            }
        }
    }
    return {};
}

ReportMemberPlan ReportMemberResolver::resolve(const QString &domain, const QString &item) const
{
    const QString key = domain + QLatin1Char('/') + item;
    const auto cached = m_cache.constFind(key);
    if (cached != m_cache.cend())
        return *cached;
    ReportMemberPlan plan = resolveUncached(domain, item);
    m_cache.insert(key, plan);
    return plan;
}

ReportMemberPlan ReportMemberResolver::resolveUncached(const QString &domain,
                                                       const QString &item) const
{
    ReportMemberPlan plan;
    const QStringList parts = item.split(QLatin1Char('$'), Qt::SkipEmptyParts);
    if (parts.size() < 3) {
        plan.reason = QCoreApplication::translate("Iec61850ReportMapping", "成员引用缺少 LN/FC/DO 结构");
        return plan;
    }
    const QString lnName = parts.at(0);
    const QString fc = parts.at(1).toUpper();
    const QStringList rest = parts.mid(2);

    // 1. 精确命中点表（DA 级成员或单个属性）。
    const QString reference = domain + QLatin1Char('/') + item;
    if (const auto it = m_rowsByReference.constFind(reference); it != m_rowsByReference.cend()) {
        plan.kind = ReportMemberPlan::Kind::Value;
        plan.pointRow = *it;
        return plan;
    }

    // 2. q/t 成员：更新所属数据对象下所有点，而不是要求点表里存在 q/t 行。
    const QString leaf = rest.last().toLower();
    if ((leaf == QLatin1String("q") || leaf == QLatin1String("t")) && rest.size() >= 1) {
        const QString objectPath = joinWirePath(rest.mid(0, rest.size() - 1));
        const QString objectPrefix = domain + QLatin1Char('/') + lnName + QLatin1Char('$')
            + fc + QLatin1Char('$') + objectPath;
        const QVector<int> rows = rowsUnderObject(objectPrefix);
        if (rows.isEmpty()) {
            plan.reason = QCoreApplication::translate("Iec61850ReportMapping", "品质/时标成员找不到所属数据对象的点");
            return plan;
        }
        plan.kind = ReportMemberPlan::Kind::Metadata;
        plan.metadataRows = rows;
        return plan;
    }

    // 3. DO 级结构成员：按 SCL 属性声明顺序对齐报文元素。
    const ObjectRef object = findObject(domain, lnName, rest);
    if (!object.object) {
        plan.reason = QCoreApplication::translate("Iec61850ReportMapping", "SCL 中找不到该成员（可能是 SCD 版本与装置不一致）");
        return plan;
    }
    // 成员的完整对象路径（DO + SDO），点表引用用 '$' 分隔。
    const QString objectWire = joinWirePath(rest);
    QVector<ReportMemberPlan::Leaf> leaves;
    for (const auto &attribute : object.object->attributes) {
        if (attribute.fc.compare(fc, Qt::CaseInsensitive) != 0)
            continue;
        if (attribute.basicType.compare(QLatin1String("Struct"), Qt::CaseInsensitive) == 0)
            continue; // 结构体本身不占报文位置，它的子属性会各自出现。
        QString attributePath = attribute.path;
        if (!object.prefix.isEmpty()) {
            const QString sdoPrefix = object.prefix + QLatin1Char('.');
            if (!attributePath.startsWith(sdoPrefix))
                continue;
            attributePath = attributePath.mid(sdoPrefix.size());
        }
        const QString wirePath = objectWire + QLatin1Char('$')
            + pathWithSeparator(attributePath, QLatin1Char('$'));
        const QString leafReference = domain + QLatin1Char('/') + lnName + QLatin1Char('$')
            + fc + QLatin1Char('$') + wirePath;

        ReportMemberPlan::Leaf entry;
        entry.basicType = attribute.basicType;
        const QString attributeLeaf = attributePath.section(QLatin1Char('.'), -1).toLower();
        if (const auto it = m_rowsByReference.constFind(leafReference);
            it != m_rowsByReference.cend()) {
            entry.target = ReportMemberPlan::Leaf::Target::PointValue;
            entry.pointRow = *it;
        } else if (attributeLeaf == QLatin1String("q")) {
            entry.target = ReportMemberPlan::Leaf::Target::Quality;
        } else if (attributeLeaf == QLatin1String("t")) {
            entry.target = ReportMemberPlan::Leaf::Target::Time;
        } else {
            // 其它属性（db、units、d 等）没有对应点，但要占一个位置参与对齐。
            entry.target = ReportMemberPlan::Leaf::Target::Ignore;
        }
        leaves.append(entry);
    }
    if (leaves.isEmpty()) {
        plan.reason = QCoreApplication::translate("Iec61850ReportMapping", "SCL 中找不到可对齐的成员属性");
        return plan;
    }
    plan.kind = ReportMemberPlan::Kind::Structure;
    plan.leaves = leaves;
    plan.metadataRows = rowsUnderObject(domain + QLatin1Char('/') + lnName + QLatin1Char('$')
        + fc + QLatin1Char('$') + objectWire);
    return plan;
}

ReportMemberUpdate mapReportMember(const ReportMemberPlan &plan, const ReportItem &item)
{
    ReportMemberUpdate update;
    switch (plan.kind) {
    case ReportMemberPlan::Kind::Unsupported:
        update.unsupportedReason = plan.reason.isEmpty()
            ? QCoreApplication::translate("Iec61850ReportMapping", "无法在 SCL 中对齐该成员") : plan.reason;
        return update;
    case ReportMemberPlan::Kind::Value:
        update.values.append({plan.pointRow, item.value});
        return update;
    case ReportMemberPlan::Kind::Metadata:
        if (!item.quality && !item.utcTime) {
            update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "装置未提供可解码的品质或时标");
            return update;
        }
        update.quality = item.quality;
        update.utcTime = item.utcTime;
        update.metadataRows = plan.metadataRows;
        return update;
    case ReportMemberPlan::Kind::Structure:
        break;
    }

    const QVector<ReportElement> &elements = item.elements;
    if (elements.isEmpty()) {
        update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "结构未展开（包含数组或嵌套超出限制）");
        return update;
    }
    if (elements.size() != plan.leaves.size()) {
        update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "结构与 SCL 不一致：期望 %1 项，收到 %2 项")
            .arg(plan.leaves.size()).arg(elements.size());
        return update;
    }
    for (int index = 0; index < plan.leaves.size(); ++index) {
        const auto &leaf = plan.leaves.at(index);
        const ReportElement &element = elements.at(index);
        if (!tagMatchesBasicType(leaf.basicType, element)) {
            update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "第 %1 项类型与 SCL 不一致（%2）")
                .arg(index + 1).arg(leaf.basicType);
            update.values.clear();
            return update;
        }
        switch (leaf.target) {
        case ReportMemberPlan::Leaf::Target::PointValue:
            if (!element.value.isValid()) {
                update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "第 %1 项值解码失败").arg(index + 1);
                update.values.clear();
                return update;
            }
            update.values.append({leaf.pointRow, element.value});
            break;
        case ReportMemberPlan::Leaf::Target::Quality:
            if (!element.quality) {
                update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "第 %1 项不是 13 位品质").arg(index + 1);
                update.values.clear();
                return update;
            }
            update.quality = element.quality;
            break;
        case ReportMemberPlan::Leaf::Target::Time:
            if (!element.utcTime) {
                update.unsupportedReason = QCoreApplication::translate("Iec61850ReportMapping", "第 %1 项不是 UTC 时标").arg(index + 1);
                update.values.clear();
                return update;
            }
            update.utcTime = element.utcTime;
            break;
        case ReportMemberPlan::Leaf::Target::Ignore:
            break;
        }
    }
    update.metadataRows = plan.metadataRows;
    return update;
}

QString reportMemberValueText(const ReportMemberPlan &plan, const ReportMemberUpdate &update,
                              const ReportItem &item)
{
    if (!update.unsupportedReason.isEmpty())
        return QCoreApplication::translate("Iec61850ReportMapping", "未落地：%1").arg(update.unsupportedReason);
    switch (plan.kind) {
    case ReportMemberPlan::Kind::Structure: {
        QStringList values;
        for (const auto &value : update.values)
            values.append(Iec61850PointModel::valueText(value.value));
        const QString summary = values.isEmpty() ? QStringLiteral("—")
                                                 : values.join(QStringLiteral(" / "));
        return QCoreApplication::translate("Iec61850ReportMapping", "%1（结构体 %2 项）").arg(summary).arg(plan.leaves.size());
    }
    case ReportMemberPlan::Kind::Metadata:
        return QCoreApplication::translate("Iec61850ReportMapping", "品质/时标");
    default:
        return Iec61850PointModel::valueText(item.value);
    }
}

} // namespace PowerCommTools::Iec61850
