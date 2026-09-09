#pragma once

#include <QAbstractTableModel>
#include <QVariantList>
#include <QVariantMap>

class BrowserTableModel final : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Role {
        RowDataRole = Qt::UserRole + 1,
        StatusRole
    };

    explicit BrowserTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setContent(const QVariantList &columns, const QVariantList &rows);
    const QVariantMap *rowAt(int row) const;

private:
    QStringList m_keys;
    QVector<QVariantMap> m_rows;
};

