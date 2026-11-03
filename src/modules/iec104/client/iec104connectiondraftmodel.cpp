#include "iec104connectiondraftmodel.h"
#include <QFileInfo>
#include <QTimer>

Iec104ConnectionDraftModel::Iec104ConnectionDraftModel(QObject *parent)
    : QAbstractListModel(parent) {}

int Iec104ConnectionDraftModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_drafts.size();
}

QHash<int, QByteArray> Iec104ConnectionDraftModel::roleNames() const
{
    return {{NameRole, "draftName"}, {AddressRole, "draftAddress"}, {PortRole, "draftPort"},
            {CommonAddressRole, "draftCommonAddress"}, {FileNameRole, "fileName"},
            {StatusRole, "importStatus"}, {ReadyRole, "ready"}};
}

QVariant Iec104ConnectionDraftModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_drafts.size()) return {};
    const auto &d = m_drafts.at(index.row());
    switch (role) {
    case NameRole: return d.name;
    case AddressRole: return d.address;
    case PortRole: return d.port;
    case CommonAddressRole: return d.commonAddress;
    case FileNameRole: return QFileInfo(d.file.toLocalFile()).fileName();
    case ReadyRole: return d.ready;
    case StatusRole:
        if (d.finished) return d.controller->importMessage();
        return d.controller->importing() ? tr("正在解析…") : tr("等待解析…");
    default: return {};
    }
}

bool Iec104ConnectionDraftModel::busy() const
{
    for (const auto &d : m_drafts) if (!d.finished) return true;
    return false;
}

int Iec104ConnectionDraftModel::readyCount() const
{
    int count = 0;
    for (const auto &d : m_drafts) if (d.ready) ++count;
    return count;
}

void Iec104ConnectionDraftModel::clear()
{
    beginResetModel();
    for (const auto &d : m_drafts) {
        disconnect(d.controller, nullptr, this, nullptr);
        if (d.controller->parent() == this) d.controller->deleteLater();
    }
    m_drafts.clear();
    endResetModel();
    emit statusChanged();
}

void Iec104ConnectionDraftModel::start(const QList<QUrl> &files, const QString &encoding)
{
    clear();
    m_encoding = encoding;
    beginResetModel();
    for (const auto &file : files) {
        Draft d;
        d.file = file;
        d.name = QFileInfo(file.toLocalFile()).completeBaseName();
        d.controller = new Iec104ClientController(Iec104Shared::ClientConnectionSettings{}, this);
        connect(d.controller, &Iec104ClientController::importFinished, this,
                [this, controller = d.controller](bool success) {
            for (int row = 0; row < m_drafts.size(); ++row) {
                auto &draft = m_drafts[row];
                if (draft.controller != controller) continue;
                draft.finished = true;
                draft.ready = success;
                emit dataChanged(index(row), index(row), {StatusRole, ReadyRole});
                emit statusChanged();
                // The importer publishes its idle state after importFinished.
                QTimer::singleShot(0, this, &Iec104ConnectionDraftModel::importNext);
                break;
            }
        });
        m_drafts.append(d);
    }
    endResetModel();
    emit statusChanged();
    importNext();
}

void Iec104ConnectionDraftModel::importNext()
{
    for (int row = 0; row < m_drafts.size(); ++row) {
        const auto &d = m_drafts.at(row);
        if (d.finished) continue;
        if (!d.controller->importing()) {
            d.controller->importPointTable(d.file, m_encoding);
            emit dataChanged(index(row), index(row), {StatusRole});
        }
        return;
    }
}

void Iec104ConnectionDraftModel::update(int row, const QString &field, const QString &value)
{
    if (row < 0 || row >= m_drafts.size()) return;
    auto &d = m_drafts[row];
    int role = 0;
    if (field == QStringLiteral("name")) { d.name = value; role = NameRole; }
    else if (field == QStringLiteral("address")) { d.address = value; role = AddressRole; }
    else if (field == QStringLiteral("port")) { d.port = value; role = PortRole; }
    else if (field == QStringLiteral("commonAddress")) { d.commonAddress = value; role = CommonAddressRole; }
    if (role) emit dataChanged(index(row), index(row), {role});
}

void Iec104ConnectionDraftModel::remove(int row)
{
    if (row < 0 || row >= m_drafts.size()) return;
    beginRemoveRows({}, row, row);
    auto *controller = m_drafts.takeAt(row).controller;
    endRemoveRows();
    disconnect(controller, nullptr, this, nullptr);
    controller->deleteLater();
    emit statusChanged();
    importNext();
}
