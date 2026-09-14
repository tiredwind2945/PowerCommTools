#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

struct Iec61850NetworkAdapterRow
{
    int interfaceIndex = 0;
    QString systemName;
    QString displayName;
    QStringList ipv4Addresses;
    QString primaryAddress;
    QString netmask;
    bool up = false;
};

class Iec61850NetworkAdapterModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        InterfaceIndexRole = Qt::UserRole + 1,
        SystemNameRole,
        DisplayNameRole,
        PrimaryAddressRole,
        NetmaskRole,
        StateTextRole,
        UpRole
    };

    explicit Iec61850NetworkAdapterModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRows(QVector<Iec61850NetworkAdapterRow> rows);
    const Iec61850NetworkAdapterRow *row(int index) const;
    void refreshTranslations();

private:
    QVector<Iec61850NetworkAdapterRow> m_rows;
};

struct Iec61850ServiceAddressRow
{
    QString iedName;
    QString accessPoint;
    QString ipA;
    QString ipB;
    bool selected = true;
};

class Iec61850ServiceAddressModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        IedNameRole = Qt::UserRole + 1,
        AccessPointRole,
        AddressRole,
        SelectedRole,
        AvailableRole,
        StatusTextRole
    };

    explicit Iec61850ServiceAddressModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRows(QVector<Iec61850ServiceAddressRow> rows);
    void setUseBNetwork(bool useBNetwork);
    bool setSelected(int row, bool selected);
    void selectAll(bool selected);
    QStringList selectedIedNames() const;
    QStringList selectedAddresses() const;
    QVector<Iec61850ServiceAddressRow> selectedRows() const;
    int selectedCount() const;
    int availableCount() const;
    void refreshTranslations();

private:
    QString address(const Iec61850ServiceAddressRow &row) const;

    QVector<Iec61850ServiceAddressRow> m_rows;
    bool m_useBNetwork = false;
};
