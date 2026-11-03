#pragma once

#include "iec104pointimporter.h"

#include <powercomm/iec104/iec104types.h>

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QVector>

#include <array>

class Iec104DataModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        SequenceRole = Qt::UserRole + 1,
        IoaRole,
        IoaTextRole,
        TypeRole,
        PointKindRole,
        NameRole,
        ValueRole,
        QualityRole,
        QualityGoodRole,
        TimestampRole,
        UnitRole,
        QualityRawRole,
        /// 遥信/遥控行的原始布尔值（无数据或双点不确定态时 false），
        /// 供命令面板不依赖翻译文本取默认命令值。
        ValueOnRole,
        /// 源模型内的四遥类型顺序；界面“序号”按代理模型当前行号动态生成，
        /// 本角色和全局 sequence 都不参与 IOA 计算。
        TypeSequenceRole,
        /// 原始点表点号；-1 表示来源只提供绝对 IOA 或该点由通信动态发现。
        PointNoRole,
        /// “类型”列的悬浮说明：TypeID 名称、时标类型、传送原因、公共地址与本机接收时间。
        /// 无协议上下文（旧接口写入的行）时为空串，界面据此不显示浮层。
        TypeDetailRole,
        /// “质量”列的悬浮说明：质量码、命中的品质位与本行最后更新时标。
        QualityDetailRole,
        /// 双点遥信的 2/3 态（不确定/故障）：值不按分/合着色。
        ValueUncertainRole
    };
    Q_ENUM(Role)

    enum class PointKind { Yx = 1, Yc = 2, Yk = 3, Yt = 4 };

    explicit Iec104DataModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void updateYx(quint32 ioa, bool value, quint8 quality,
                  const QDateTime &timestamp);
    void updateYc(quint32 ioa, float value, quint8 quality,
                  const QDateTime &timestamp);
    /// 使用 Core 的完整点位样本更新：保留 TypeID、COT、公共地址与双点原值。
    /// TEST 位置位的样本与累计量不进入实时数据表（与兼容接口的行为一致），返回 false。
    bool updateSample(const PowerComm::Iec104::PointSample &sample);

    Q_INVOKABLE void clear();
    void setPointDefinitions(const QVector<Iec104PointDefinition> &points);
    int pointDefinitionCount() const { return m_definitions.size(); }
    /// 点表定义（含四遥类型与名称），供"总召完整性"比对缺失点使用。
    const QVector<Iec104PointDefinition> &definitions() const { return m_definitions; }
    int receivedDataCount() const { return m_receivedCount; }

    /// 四遥过滤键（yx/yc/yk/yt），供页面按页签索引取值，避免界面硬编码。
    static QStringList pointKindKeys();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    static constexpr int MaximumRows = 50000;
    static constexpr int TrimRows = 5000;

    struct Row {
        int sequence = 0;
        int typeSequence = 0;
        quint32 ioa = 0;
        PointKind kind = PointKind::Yx;
        QString value;
        quint8 quality = 0x80;
        QDateTime timestamp;
        // 协议上下文：只有经过 updateSample 的行才有，旧接口写入时保持 0。
        quint8 typeId = 0;
        quint8 cause = 0;
        quint16 commonAddress = 0;
        bool hasDoublePoint = false;
        quint8 doublePoint = 0;
        QDateTime receivedAt;
    };

    void updatePoint(PointKind kind, quint32 ioa, const QString &value,
                     quint8 quality, const QDateTime &timestamp,
                     const PowerComm::Iec104::PointSample *sample = nullptr,
                     bool hasDoublePoint = false, quint8 doublePoint = 0);
    bool hasDefinition(PointKind kind, quint32 ioa) const;
    void trimOldestRows();
    static quint64 pointKey(PointKind kind, quint32 ioa);
    static QString timestampText(const QDateTime &timestamp);
    static QString timestampKindText(int typeId);
    QString typeDetailText(const Row &row) const;
    QString qualityDetailText(const Row &row) const;

    QVector<Row> m_rows;
    QVector<Iec104PointDefinition> m_definitions;
    QHash<quint64, Iec104PointDefinition> m_definitionByKey;
    QHash<quint64, int> m_rowByKey;
    int m_nextSequence = 1;
    int m_receivedCount = 0;
    /// 各四遥类型已编到的类型内序号（下标为 PointKind 值 1..4）。
    std::array<int, 5> m_typeCounters = {};
};

class Iec104DataFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit Iec104DataFilterModel(QObject *parent = nullptr);

    void setTypeFilter(const QString &type);
    void setColumnFilter(int column, const QString &text);
    QString columnFilter(int column) const;

protected:
    bool filterAcceptsRow(int sourceRow,
                          const QModelIndex &sourceParent) const override;

private:
    QString m_typeFilter;
    QStringList m_columnFilters = QStringList(8);
};
