#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

// 表格列布局（列宽比例与隐藏列）的持久化入口。表头组件位于 Controls 模块、
// 不直接依赖服务模块，因此由页面把读写回调转交到这里。
class Iec104TableLayoutStore : public QObject
{
    Q_OBJECT

public:
    explicit Iec104TableLayoutStore(QObject *parent = nullptr) : QObject(parent) {}

    /// key 区分同一页面下的多张表（如 client-data / server-points）。
    Q_INVOKABLE QVariantMap load(const QString &key) const;
    Q_INVOKABLE bool save(const QString &key, const QVariantMap &state) const;
};
