#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QSortFilterProxyModel>
#include <QVector>

class Iec104DataModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        SequenceRole = Qt::UserRole + 1,
        IoaRole,
        TypeRole,
        PointKindRole,
        NameRole,
        ValueRole,
        QualityRole,
        QualityGoodRole,
        TimestampRole
    };
    Q_ENUM(Role)

    enum class PointKind { Yx, Yc };

    explicit Iec104DataModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void updateYx(quint32 ioa, bool value, quint8 quality,
                  const QDateTime &timestamp);
    void updateYc(quint32 ioa, float value, quint8 quality,
                  const QDateTime &timestamp);
    Q_INVOKABLE void clear();

private:
    static constexpr int MaximumRows = 50000;
    static constexpr int TrimRows = 5000;

    struct Row {
        int sequence = 0;
        quint32 ioa = 0;
        PointKind kind = PointKind::Yx;
        QString value;
        quint8 quality = 0;
        QDateTime timestamp;
    };

    void updatePoint(PointKind kind, quint32 ioa, const QString &value,
                     quint8 quality, const QDateTime &timestamp);
    void trimOldestRows();
    static quint64 pointKey(PointKind kind, quint32 ioa);
    static QString qualityText(quint8 quality);

    QVector<Row> m_rows;
    QHash<quint64, int> m_rowByKey;
    int m_nextSequence = 1;
};

class Iec104DataFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit Iec104DataFilterModel(QObject *parent = nullptr);

    void setSearchText(const QString &text);
    void setTypeFilter(const QString &type);

protected:
    bool filterAcceptsRow(int sourceRow,
                          const QModelIndex &sourceParent) const override;

private:
    QString m_searchText;
    QString m_typeFilter;
};
