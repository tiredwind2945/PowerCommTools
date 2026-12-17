#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QVector>

struct Iec61850ClientReportRow
{
    enum class Source { Engineering, Matched, Missing, OnlineOnly };
    QString domain;
    QString reference;
    QString displayReference;
    QString kind;
    QString dataset;
    QString triggerOptions;
    QString reportId;
    Source source = Source::Engineering;
    bool controllable = false;
    bool reservationSupported = false;
    bool enabled = false;
    bool selected = false;
    bool pending = false;
    bool pendingEnable = false;
    QString failure;
    QDateTime updatedAt;
};

class Iec61850ClientReportModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        ReferenceRole = Qt::UserRole + 1,
        KindRole,
        DatasetRole,
        TriggerRole,
        StateRole,
        EnabledRole,
        UpdatedRole,
        SelectedRole,
        FailureRole,
        ControllableRole
    };

    explicit Iec61850ClientReportModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Iec61850ClientReportRow> rows);
    const Iec61850ClientReportRow *row(int index) const;
    void setEnabled(const QString &domain, const QString &reference, bool enabled);
    void setSelected(int row, bool selected);
    void setPending(const QString &domain, const QString &reference, bool enabled);
    void setFailure(const QString &domain, const QString &reference, const QString &failure);
    void clearEnabled();
    void markUpdated(const QString &reportId, const QDateTime &updatedAt);
    void refreshTranslations();

private:
    QVector<Iec61850ClientReportRow> m_rows;
};

/// 报告列表（RCB）的关键字过滤：只在展示层收敛列表，不影响订阅与 GI 的目标解析。
class Iec61850ClientReportFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec61850ClientReportFilterModel(QObject *parent = nullptr);
    void setSearchText(const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_searchText;
};

/// 一条报告条目（数据集成员的一次上送）。
struct Iec61850ReportEntryRow
{
    /// 装置报告头 EntryTime；未发送时无效，展示回落本地接收时间。
    QDateTime deviceTime;
    QDateTime receivedAt;
    QString reference;
    QString value;
    /// ReasonForInclusion 位掩码。
    quint8 reasonCode = 0;
    quint32 sequenceNumber = 0;
    bool hasSequenceNumber = false;
    bool bufferOverflow = false;
};

/// 报告条目列表：按到达顺序保留最近若干条，供现场核对 SOE 顺序与上送原因。
class Iec61850ReportEntryModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        DeviceTimeRole = Qt::UserRole + 1,
        ReceivedTimeRole,
        ReferenceRole,
        ValueRole,
        ReasonRole,
        SequenceRole,
        OverflowRole
    };
    /// 有界保留：现场长时间订阅时不能无限增长。
    static constexpr int MaxEntries = 2000;

    explicit Iec61850ReportEntryModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void append(const QVector<Iec61850ReportEntryRow> &rows);
    void clear();
    int count() const { return m_rows.size(); }
    const Iec61850ReportEntryRow *row(int index) const;
    /// ReasonForInclusion（bit0..5）→ 本地化文案；0 位返回空串。
    static QString reasonText(quint8 bits);

private:
    QVector<Iec61850ReportEntryRow> m_rows;
};
