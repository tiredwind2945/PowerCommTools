#pragma once

#include <QHostAddress>
#include <QString>

// 客户端连接参数与服务端监听参数的公共校验规则。错误文案由各控制器给出
// （两端面向的场景不同），这里只统一“什么算有效”的判定。
namespace Iec104Shared {

/// 远端/本地连接地址：拒绝空值、无效地址、组播与“任意地址”（IPv4/IPv6 均可）。
bool parseRemoteAddress(const QString &text, QHostAddress *result);

/// 监听地址：仅接受 IPv4，允许 0.0.0.0 通配以监听全部网卡。
bool parseListenAddress(const QString &text, QHostAddress *result);

bool isValidPort(int port);
bool isValidCommonAddress(int commonAddress);

}
