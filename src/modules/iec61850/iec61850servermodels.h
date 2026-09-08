#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QVariant>

#include <array>

struct Iec61850IedRow
{
    QString name;
    QString description;
    QString manufacturer;
};

class Iec61850IedModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { NameRole = Qt::UserRole + 1, DescriptionRole, ManufacturerRole };

    explicit Iec61850IedModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Iec61850IedRow> rows);
    const Iec61850IedRow *row(int index) const;

private:
    QVector<Iec61850IedRow> m_rows;
};

class Iec61850IedFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec61850IedFilterModel(QObject *parent = nullptr);
    void setSearchText(const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_searchText;
};

struct Iec61850PointRow
{
    enum Category { TeleSignal = 0, Telemetry = 1, TeleControl = 2, TeleAdjust = 3 };

    QString iedName;
    QString accessPoint;
    QString name;
    QString reference;
    QString displayReference;
    QString fc;
    QString basicType;
    QString cdc;
    QString unit;
    QVariant value;
    QDateTime updatedAt;
    Category category = TeleSignal;
    bool readable = false;
    bool pending = false;
};

class Iec61850PointModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        ReferenceRole,
        FcRole,
        CdcRole,
        TypeRole,
        ValueRole,
        UnitRole,
        QualityRole,
        TimeRole,
        CategoryRole,
        EditableRole,
        EditorKindRole,
        PendingRole,
        AttributeRole
    };

    explicit Iec61850PointModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Iec61850PointRow> rows);
    const Iec61850PointRow *row(int index) const;
    void setValue(const QString &accessPoint, const QString &reference,
                  const QVariant &value, const QDateTime &updatedAt);
    void setPending(const QString &accessPoint, const QString &reference, bool pending);
    int categoryCount(int category) const;

    static QString valueText(const QVariant &value);
    static QString editorKind(const QString &basicType);

private:
    QVector<Iec61850PointRow> m_rows;
};

class Iec61850PointFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    enum FilterColumn {
        NameColumn = 0,
        ReferenceColumn,
        FcColumn,
        TypeColumn,
        ValueColumn,
        QualityColumn,
        TimeColumn,
        AttributeColumn,
        CdcColumn,
        FilterColumnCount
    };

    explicit Iec61850PointFilterModel(QObject *parent = nullptr);
    void setCategory(int category);
    void setSearchText(const QString &text);
    bool setColumnFilter(int column, const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    int m_category = Iec61850PointRow::TeleSignal;
    QString m_searchText;
    std::array<QString, FilterColumnCount> m_columnFilters;
};
