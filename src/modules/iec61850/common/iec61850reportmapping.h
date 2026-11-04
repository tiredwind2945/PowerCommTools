#pragma once

#include <QHash>
#include <QString>
#include <QVector>

#include <powercomm/data/model/scdmodel.h>
#include <powercomm/iec61850/iec61850client.h>

namespace PowerCommTools::Iec61850 {

/// 一个报告成员在点表上的落地方式。
///
/// 报告成员的语义只由 SCL 与点表决定：Core 只告诉调用方“结构里第 N 个元素是什么类型”，
/// 这里负责把它对齐到“哪个点、品质还是时标”。无法安全对齐时一律 Unsupported，
/// 不允许按位置猜测——把品质位当成分合位写进点表比不写危险得多。
struct ReportMemberPlan
{
    enum class Kind {
        Value,       ///< 成员就是一个值（DA 级 FCDA 或单个属性）
        Metadata,    ///< 成员是 q/t，只更新所属数据对象的品质/时标
        Structure,   ///< 成员是结构，按 leaves 顺序对齐
        Unsupported  ///< 无法安全对齐，reason 说明原因
    };

    struct Leaf {
        enum class Target { PointValue, Quality, Time, Ignore };

        Target target = Target::Ignore;
        int pointRow = -1;
        QString basicType;
    };

    Kind kind = Kind::Unsupported;
    int pointRow = -1;
    /// Metadata：q/t 作用的数据对象下的所有点行（品质是数据对象级语义）。
    QVector<int> metadataRows;
    QVector<Leaf> leaves;
    QString reason;
};

/// 按 SCL 与点表解析报告成员并缓存结果。
///
/// 生命周期约束：model 必须比解析器活得久，控制器在模型或点表变化后重建解析器。
class ReportMemberResolver
{
public:
    /// references 与点表源行一一对应（Iec61850PointRow::reference）。
    ReportMemberResolver(const PowerComm::Data::SclModel &model, QVector<QString> references);

    /// domain 为 MMS 域；item 为成员引用去掉域后的部分（LN$FC$...）。
    ReportMemberPlan resolve(const QString &domain, const QString &item) const;

private:
    struct ObjectRef {
        const PowerComm::Data::SclDataObjectInfo *object = nullptr;
        QString prefix; ///< SDO 路径（点分），空表示数据对象本身
    };

    ObjectRef findObject(const QString &domain, const QString &lnName,
                         const QVector<QString> &rest) const;
    ReportMemberPlan resolveUncached(const QString &domain, const QString &item) const;

    QVector<int> rowsUnderObject(const QString &objectPrefix) const;

    const PowerComm::Data::SclModel &m_model;
    QVector<QString> m_references;
    QHash<QString, int> m_rowsByReference;
    mutable QHash<QString, ReportMemberPlan> m_cache;
};

/// 一条报告成员需要落到点表的更新。unsupportedReason 非空表示整条成员不落地。
struct ReportMemberUpdate
{
    struct Value {
        int pointRow = -1;
        QVariant value;
    };

    QVector<Value> values;
    QVector<int> metadataRows;
    std::optional<PowerComm::Iec61850::Quality> quality;
    std::optional<PowerComm::Iec61850::UtcTime> utcTime;
    QString unsupportedReason;
};

/// 按计划把报文元素映射为点表更新；数量或类型与 SCL 不一致时整条不落地。
ReportMemberUpdate mapReportMember(const ReportMemberPlan &plan,
                                   const PowerComm::Iec61850::ReportItem &item);

/// 报告条目“值”列的可读描述：结构体不直接展示 QVariantList 的原始形态。
QString reportMemberValueText(const ReportMemberPlan &plan, const ReportMemberUpdate &update,
                              const PowerComm::Iec61850::ReportItem &item);

} // namespace PowerCommTools::Iec61850
