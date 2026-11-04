#pragma once

#include <QObject>

namespace Iec104Shared {

/// 语言切换的单一通知源：客户端/服务端 Controller 与点表 Model 共享一次
/// QCoreApplication 事件过滤，不再为每条连接各装一个全局事件过滤器。
/// 通知对象挂在应用对象下，随 QCoreApplication 一起销毁。
class LanguageNotifier final : public QObject
{
    Q_OBJECT
public:
    /// 首次调用时创建并安装事件过滤器；没有 QCoreApplication 时返回 nullptr。
    static LanguageNotifier *instance();
signals:
    void languageChanged();
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
private:
    explicit LanguageNotifier(QObject *parent);
};

}
