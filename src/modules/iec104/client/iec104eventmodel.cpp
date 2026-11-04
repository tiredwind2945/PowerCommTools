#include "iec104eventmodel.h"

#include "iec104corecontract.h"
#include "iec104languagenotifier.h"
#include "iec104qualityflags.h"

#include <QSaveFile>
#include <QStringConverter>
#include <QTextStream>

namespace {

QString csvCell(QString value)
{
    if (value.contains(QLatin1Char('"')))
        value.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    if (value.contains(QLatin1Char(',')) || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r')))
        return QLatin1Char('"') + value + QLatin1Char('"');
    return value;
}

} // namespace

Iec104EventModel::Iec104EventModel(QObject *parent)
    : QAbstractListModel(parent)
{
    if (auto *notifier = Iec104Shared::LanguageNotifier::instance()) {
        connect(notifier, &Iec104Shared::LanguageNotifier::languageChanged, this, [this] {
            if (!m_rows.isEmpty())
                emit dataChanged(index(0), index(m_rows.size() - 1),
                                 {NameRole, PreviousValueRole, ValueRole, QualityRole,
                                  CauseTextRole, DeviceTimeRole});
        });
    }
}

int Iec104EventModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec104EventModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Entry &row = m_rows.at(index.row());
    switch (role) {
    case SequenceRole: return QVariant::fromValue(row.sequence);
    case SessionRole: return QVariant::fromValue(row.session);
    case CommonAddressRole: return row.commonAddress;
    case IoaRole: return row.ioa;
    case IoaTextRole: return Iec104Shared::formatIoa(row.ioa);
    case NameRole: return row.name.isEmpty() ? tr("未命名点") : row.name;
    case PreviousValueRole: return statusText(row.previous);
    case ValueRole: return statusText(row.current);
    case QualityRole: return Iec104Shared::qualityText(row.quality);
    case TypeRole: return Iec104Shared::typeIdName(row.typeId);
    case CauseRole: return row.cause;
    case CauseTextRole: return QStringLiteral("%1 · %2")
        .arg(row.cause).arg(Iec104Shared::causeOfTransmissionText(row.cause));
    case DeviceTimeRole: return deviceTimeText(row.deviceTime);
    case ReceivedTimeRole: return row.receivedAtUtc.toLocalTime()
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    default: return {};
    }
}

QHash<int, QByteArray> Iec104EventModel::roleNames() const
{
    return {{SequenceRole, "eventSequence"}, {SessionRole, "eventSession"},
            {CommonAddressRole, "eventCommonAddress"},
            {IoaRole, "eventIoa"}, {IoaTextRole, "eventIoaText"},
            {NameRole, "eventName"}, {PreviousValueRole, "eventPreviousValue"},
            {ValueRole, "eventValue"}, {QualityRole, "eventQuality"},
            {TypeRole, "eventType"}, {CauseRole, "eventCause"},
            {CauseTextRole, "eventCauseText"}, {DeviceTimeRole, "eventDeviceTime"},
            {ReceivedTimeRole, "eventReceivedTime"}};
}

bool Iec104EventModel::appendSample(const PowerComm::Iec104::PointSample &sample,
                                    quint64 session, const QString &name,
                                    const QDateTime &receivedAtUtc)
{
    if (sample.test || sample.negative || !Iec104Shared::isStatusTypeId(sample.typeId)
        || sample.ioa > 0xffffff || !receivedAtUtc.isValid())
        return false;
    const bool doublePoint = Iec104Shared::isDoublePointTypeId(sample.typeId);
    if (doublePoint && sample.doublePoint > 3)
        return false;

    // 连接代次不同不能把旧会话值当成新会话的前值。
    if (!m_hasSession || m_session != session) {
        m_baselines.clear();
        m_baselineOrder.clear();
        m_session = session;
        m_hasSession = true;
    }
    const quint64 key = (quint64(sample.commonAddress) << 32) | sample.ioa;
    const Status previous = m_baselines.value(key);
    const Status current{true, doublePoint,
                         doublePoint ? sample.doublePoint : quint8(sample.singlePoint ? 1 : 0)};
    if (!m_baselines.contains(key)) {
        if (m_baselines.size() >= MaximumBaselines)
            m_baselines.remove(m_baselineOrder.dequeue());
        m_baselineOrder.enqueue(key);
    }
    m_baselines.insert(key, current);

    if (m_rows.size() >= MaximumRows) {
        beginRemoveRows({}, 0, TrimRows - 1);
        m_rows.remove(0, TrimRows);
        m_droppedCount += TrimRows;
        endRemoveRows();
    }
    const int row = m_rows.size();
    beginInsertRows({}, row, row);
    m_rows.append({m_nextSequence++, session, sample.commonAddress, sample.ioa, name,
                   sample.typeId, sample.causeOfTransmission, sample.quality,
                   previous, current, sample.timestamp, receivedAtUtc.toUTC()});
    endInsertRows();
    return true;
}

void Iec104EventModel::clear()
{
    beginResetModel();
    m_rows.clear();
    m_baselines.clear();
    m_baselineOrder.clear();
    m_hasSession = false;
    m_nextSequence = 1;
    m_droppedCount = 0;
    endResetModel();
}

QString Iec104EventModel::statusText(const Status &status)
{
    if (!status.valid)
        return QStringLiteral("—");
    if (status.doublePoint)
        return Iec104Shared::doublePointText(status.value);
    return status.value ? tr("合") : tr("分");
}

QString Iec104EventModel::deviceTimeText(const PowerComm::Iec104::Timestamp &timestamp)
{
    using PowerComm::Iec104::TimestampKind;
    if (timestamp.kind == TimestampKind::None)
        return QStringLiteral("—");
    if (timestamp.invalid || !timestamp.time.isValid()
        || (timestamp.kind == TimestampKind::Cp56Time2a && !timestamp.date.isValid()))
        return tr("装置时标无效");
    if (timestamp.kind == TimestampKind::Cp24Time2a)
        return tr("CP24 · %1（无日期/小时）")
            .arg(timestamp.time.toString(QStringLiteral("mm:ss.zzz")));
    return QStringLiteral("%1 %2").arg(timestamp.date.toString(Qt::ISODate),
                                       timestamp.time.toString(QStringLiteral("HH:mm:ss.zzz")));
}

QString Iec104EventModel::writeCsv(const QVector<Entry> &rows, const QString &path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return tr("无法保存事件历史：%1").arg(file.errorString());
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream.setGenerateByteOrderMark(true);
    stream << "sequence,session,common_address,ioa_hex,ioa_decimal,name,type_id,cot,"
              "previous_value,value,quality_hex,device_time_kind,device_time,"
              "device_time_raw,device_time_invalid,received_utc\n";
    for (const Entry &row : rows) {
        using PowerComm::Iec104::TimestampKind;
        const QString kind = row.deviceTime.kind == TimestampKind::Cp24Time2a
            ? QStringLiteral("CP24") : row.deviceTime.kind == TimestampKind::Cp56Time2a
            ? QStringLiteral("CP56") : QStringLiteral("none");
        QStringList fields{QString::number(row.sequence), QString::number(row.session),
                           QString::number(row.commonAddress), Iec104Shared::formatIoa(row.ioa),
                           QString::number(row.ioa), row.name, QString::number(row.typeId),
                           QString::number(row.cause), statusText(row.previous), statusText(row.current),
                           QStringLiteral("0x%1").arg(row.quality, 2, 16, QLatin1Char('0')).toUpper(),
                           kind, deviceTimeText(row.deviceTime),
                           QString::fromLatin1(row.deviceTime.raw.toHex()),
                           row.deviceTime.invalid ? QStringLiteral("1") : QStringLiteral("0"),
                           row.receivedAtUtc.toUTC().toString(Qt::ISODateWithMs)};
        for (QString &field : fields)
            field = csvCell(field);
        stream << fields.join(QLatin1Char(',')) << '\n';
    }
    stream.flush();
    if (stream.status() != QTextStream::Ok || !file.commit())
        return tr("保存事件历史失败：%1").arg(file.errorString());
    return {};
}

Iec104EventFilterModel::Iec104EventFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
}

void Iec104EventFilterModel::setSpontaneousOnly(bool enabled)
{
    if (m_spontaneousOnly == enabled)
        return;
    m_spontaneousOnly = enabled;
    invalidateRowsFilter();
}

void Iec104EventFilterModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    invalidateRowsFilter();
}

bool Iec104EventFilterModel::filterAcceptsRow(int sourceRow,
                                            const QModelIndex &sourceParent) const
{
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    if (m_spontaneousOnly && row.data(Iec104EventModel::CauseRole).toInt() != 3)
        return false;
    if (m_searchText.isEmpty())
        return true;
    return Iec104Shared::ioaMatchesFilter(row.data(Iec104EventModel::IoaRole).toUInt(), m_searchText)
        || row.data(Iec104EventModel::NameRole).toString().contains(m_searchText, Qt::CaseInsensitive)
        || row.data(Iec104EventModel::TypeRole).toString().contains(m_searchText, Qt::CaseInsensitive);
}
