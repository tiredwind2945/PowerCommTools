#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QVariant>

#include <powercomm/iec61850/iec61850types.h>

#include <array>
#include <optional>

struct Iec61850IedRow
{
    QString name;
    QString description;
    QString manufacturer;
    QString address;
};

class Iec61850IedModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        DescriptionRole,
        ManufacturerRole,
        AddressRole
    };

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
    enum QualityState { NotRead, Good, Stale, ReadFailed };

    QString iedName;
    /// SCL AccessPoint 名：同一 IED 多个 Server 时用于区分同名引用。
    QString accessPoint;
    /// MMS 域名（LDevice@ldName，缺省 IED 名 + inst），同时是 reference 的前缀。
    QString domain;
    QString name;
    QString reference;
    QString displayReference;
    QString fc;
    QString basicType;
    QString cdc;
    QString unit;
    /// 枚举类点的 ord → 文本表（来自 SCL EnumType）；为空表示文件未提供定义。
    QHash<int, QString> enumValues;
    QVariant value;
    /// 未启动服务时准备的值，不代表从设备读到的当前值。
    QVariant presetValue;
    QDateTime updatedAt;
    Category category = TeleSignal;
    QualityState quality = NotRead;
    bool pending = false;
    /// 本机观察到的变位统计：值发生变化才累计，首次读到值不算变位。
    int changeCount = 0;
    QDateTime lastChangeAt;
    QVariant previousValue;
    /// 从工程模型确认的同一数据对象与 FC 的 MMS 属性引用；未知时留空。
    QString qualityItem;
    QString timeItem;
    /// 装置侧品质与时标（来自带品质读取）；未读取过时为空，不能当成“良好/当前”。
    std::optional<PowerComm::Iec61850::Quality> deviceQuality;
    std::optional<PowerComm::Iec61850::UtcTime> deviceTime;
};

class Iec61850PointModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        ReferenceRole,
        AccessPointRole,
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
        AttributeRole,
        /// Iec61850PointRow::QualityState 数值：页面按状态着色，不用本地化文本判断。
        QualityStateRole,
        /// 枚举可选值：[{ "ord": int, "label": QString }]，按 ord 排序；非枚举点为空数组。
        EnumOptionsRole,
        /// 本机观察到的变位次数、最近变位时间与变位前的值。
        ChangeCountRole,
        LastChangeRole,
        PreviousValueRole,
        /// 装置侧品质文本与状态（0 未读取、1 良好、2 可疑/无效、3 试验或封锁）。
        DeviceQualityRole,
        DeviceQualityStateRole,
        /// 装置时标文本与时钟可信度（时钟失步/故障时页面要能提示）。
        DeviceTimeRole,
        DeviceTimeWarningRole,
        PresetValueRole,
        HasPresetRole
    };

    explicit Iec61850PointModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Iec61850PointRow> rows);
    const Iec61850PointRow *row(int index) const;
    void setReadStatePresentation(bool enabled) { m_readStatePresentation = enabled; }
    void setSignalBinaryPresentation(bool enabled) { m_signalBinaryPresentation = enabled; }
    /// 点的身份是“AccessPoint + 域 + 引用”三元组：同名引用可能来自同一个 IED 的多个
    /// Server。accessPoint 为空表示不区分访问点（在线侧只能看到域时的客户端场景）。
    /// quality/time 为空表示本次没有读取装置元数据（普通读取或报告回填），
    /// 此时保留上一次已知的品质与时标，不能用空值覆盖。
    void setValue(const QString &accessPoint, const QString &domain,
                  const QString &reference, const QVariant &value,
                  const QDateTime &updatedAt,
                  const std::optional<PowerComm::Iec61850::Quality> &deviceQuality = std::nullopt,
                  const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime = std::nullopt);
    /// 按源行写入值：报告回填已有行号，不必再按引用查找。
    void setValueAtRow(int row, const QVariant &value, const QDateTime &updatedAt,
                       const std::optional<PowerComm::Iec61850::Quality> &deviceQuality = std::nullopt,
                       const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime = std::nullopt);
    /// 只更新装置品质/时标（q/t 成员以及结构体里的 q/t 元素）。
    void setDeviceMetadataAtRow(int row,
                                const std::optional<PowerComm::Iec61850::Quality> &deviceQuality,
                                const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime);
    /// 健康探测可用的点：第一个遥信/遥测行（ST/MX 一定可读），没有则返回 -1。
    /// 遥控与遥调对象（ctlVal/setVal）不保证支持 Read，不能用它们探测链路。
    int firstProbeRow() const;
    /// 按引用查找点（遥控后回读状态点等场景），找不到返回 nullptr。
    const Iec61850PointRow *rowForReference(const QString &reference) const;
    void setReadFailed(const QString &accessPoint, const QString &domain,
                       const QString &reference);
    void markAllStale();
    void setPending(const QString &accessPoint, const QString &domain,
                    const QString &reference, bool pending);
    void setPresetValue(const QString &accessPoint, const QString &domain,
                        const QString &reference, const QVariant &value);
    int categoryCount(int category) const;
    void refreshTranslations();

    static QString valueText(const QVariant &value, bool signalBinary = false);
    static QString qualityText(Iec61850PointRow::QualityState quality);
    static QString editorKind(const QString &basicType);
    /// 装置品质的本地化文本与状态等级；未读取时返回空文本、等级 0。
    static QString deviceQualityText(const std::optional<PowerComm::Iec61850::Quality> &quality);
    static int deviceQualityState(const std::optional<PowerComm::Iec61850::Quality> &quality);
    /// 装置时标（本地时间，带日期）；时钟失步/故障时文本追加标记。
    static QString deviceTimeText(const std::optional<PowerComm::Iec61850::UtcTime> &time);
    static bool deviceTimeWarning(const std::optional<PowerComm::Iec61850::UtcTime> &time);

private:
    static QString readStateText(Iec61850PointRow::QualityState quality);
    bool matchesRow(const Iec61850PointRow &item, const QString &accessPoint,
                    const QString &domain, const QString &reference) const;

    QVector<Iec61850PointRow> m_rows;
    QHash<QString, QVector<int>> m_referenceRows;
    std::array<int, 4> m_categoryCounts{};
    bool m_readStatePresentation = false;
    bool m_signalBinaryPresentation = false;
};

class Iec61850PointFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    enum FilterColumn {
        NameColumn = 0,
        ReferenceColumn,
        AccessPointColumn,
        FcColumn,
        CdcColumn,
        TypeColumn,
        ValueColumn,
        QualityColumn,
        TimeColumn,
        AttributeColumn,
        /// 装置侧品质与时标：可与“本机读取结果”分别过滤（如只看“可疑”或“时钟异常”）。
        DeviceQualityColumn,
        DeviceTimeColumn,
        FilterColumnCount
    };

    explicit Iec61850PointFilterModel(QObject *parent = nullptr);
    void setCategory(int category);
    void setSearchText(const QString &text);
    bool setColumnFilter(int column, const QString &text);
    void setColumnFiltersEnabled(bool enabled);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    int m_category = Iec61850PointRow::TeleSignal;
    bool m_columnFiltersEnabled = true;
    bool m_hasColumnFilters = false;
    QString m_searchText;
    std::array<QString, FilterColumnCount> m_columnFilters;
};
