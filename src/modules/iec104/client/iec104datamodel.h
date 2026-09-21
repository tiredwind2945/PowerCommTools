#pragma once

#include "iec104pointimporter.h"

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
        /// 遥信/遥控行的原始布尔值（无数据时 false），供命令面板不依赖翻译文本取默认命令值。
        ValueOnRole,
        /// 源模型内的四遥类型顺序；界面“序号”按代理模型当前行号动态生成，
        /// 本角色和全局 sequence 都不参与 IOA 计算。
        TypeSequenceRole,
        /// 原始点表点号；-1 表示来源只提供绝对 IOA 或该点由通信动态发现。
        PointNoRole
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
    Q_INVOKABLE void clear();
    void setPointDefinitions(const QVector<Iec104PointDefinition> &points);
    int pointDefinitionCount() const { return m_definitions.size(); }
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
        quint8 quality = 0;
        QDateTime timestamp;
    };

    void updatePoint(PointKind kind, quint32 ioa, const QString &value,
                     quint8 quality, const QDateTime &timestamp);
    bool hasDefinition(PointKind kind, quint32 ioa) const;
    void trimOldestRows();
    static quint64 pointKey(PointKind kind, quint32 ioa);
    static QString timestampText(const QDateTime &timestamp);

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

protected:
    bool filterAcceptsRow(int sourceRow,
                          const QModelIndex &sourceParent) const override;

private:
    QString m_typeFilter;
    QStringList m_columnFilters = QStringList(8);
};
