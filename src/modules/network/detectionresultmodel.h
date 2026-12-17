#pragma once
#include <QAbstractListModel>
#include <QVariantList>

class DetectionResultModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit DetectionResultModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    quint64 append(const QString &type, const QString &target, int port, quint64 run = 0);
    void complete(quint64 id, const QString &status, double latency, const QString &reason);
    void refreshTranslations();
    Q_INVOKABLE void clear();
private:
    struct Row { quint64 id; QVariantList cells; QString status; quint64 run; };
    QList<Row> m_rows;
    quint64 m_nextId = 0;
};
