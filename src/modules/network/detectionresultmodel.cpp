#include "detectionresultmodel.h"
#include <QDateTime>
DetectionResultModel::DetectionResultModel(QObject *parent) : QAbstractListModel(parent) {}
int DetectionResultModel::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : m_rows.size(); }
QVariant DetectionResultModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) return {};
    const auto &row = m_rows.at(index.row());
    if (role == Qt::UserRole + 1) return row.cells;
    if (role == Qt::UserRole + 2) return row.status;
    if (role == Qt::UserRole + 3) return QString::number(row.run);
    return {};
}
QHash<int, QByteArray> DetectionResultModel::roleNames() const { return {{Qt::UserRole + 1, "cells"}, {Qt::UserRole + 2, "probeStatus"},
    {Qt::UserRole + 3, "runNumber"}}; }
quint64 DetectionResultModel::append(const QString &type, const QString &target, int port, quint64 run)
{
    if (m_rows.size() >= 1000) {
        beginRemoveRows({}, 0, 0); m_rows.removeFirst(); endRemoveRows();
    }
    const quint64 id = ++m_nextId;
    beginInsertRows({}, m_rows.size(), m_rows.size());
    m_rows.append({id, {QString::number(id), type, target, port ? QString::number(port) : QStringLiteral("-"),
        tr("检测中"), QStringLiteral("-"), QStringLiteral("-"),
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")}, "Running", run});
    endInsertRows();
    return id;
}
void DetectionResultModel::complete(quint64 id, const QString &status, double latency, const QString &reason)
{
    for (int i = 0; i < m_rows.size(); ++i) {
        auto &row = m_rows[i];
        if (row.id != id) continue;
        row.status = status;
        row.cells[4] = status == "Success" ? tr("成功") : status == "Cancelled" ? tr("已取消") : tr("失败");
        row.cells[5] = latency == 0 ? QStringLiteral("<1 ms") : latency > 0 ? QString::number(latency, 'g', 5) + " ms" : "-";
        row.cells[6] = reason.isEmpty() ? QStringLiteral("-") : reason;
        emit dataChanged(index(i), index(i));
        return;
    }
}
void DetectionResultModel::refreshTranslations()
{
    for (auto &row : m_rows) {
        row.cells[4] = row.status == "Running" ? tr("检测中")
            : row.status == "Success" ? tr("成功")
            : row.status == "Cancelled" ? tr("已取消") : tr("失败");
    }
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {Qt::UserRole + 1});
}
void DetectionResultModel::clear() { beginResetModel(); m_rows.clear(); endResetModel(); }
