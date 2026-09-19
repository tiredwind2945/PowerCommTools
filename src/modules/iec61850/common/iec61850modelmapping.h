#pragma once

#include <powercomm/data/model/scdmodel.h>

#include <QChar>
#include <QString>

namespace PowerCommTools::Iec61850 {

QString logicalNodeName(const PowerComm::Data::SclLogicalNodeInfo &node);
QString pathWithSeparator(QString value, QChar separator);
/// SCL 逻辑设备对应的 MMS 域名：优先使用 LDevice@ldName，缺省回退 IED 名 + inst。
/// 点表与报告控制块的域名必须由同一规则推导，否则在线枚举结果无法回填。
QString logicalDeviceDomain(const PowerComm::Data::SclIedModel &ied,
                            const PowerComm::Data::SclLogicalDeviceInfo &logicalDevice);
/// 按 LDevice@inst 在该 IED 的所有 AccessPoint 中查找域名，未命中时回退 IED 名 + inst。
QString logicalDeviceDomainForInst(const PowerComm::Data::SclIedModel &ied,
                                   const QString &ldInst);
int categoryOf(const QString &fc, const QString &cdc = {});
bool ignoredAttribute(const PowerComm::Data::SclDataAttributeInfo &attribute);
bool isPrimaryPointAttribute(int category,
                             const PowerComm::Data::SclDataAttributeInfo &attribute);

} // namespace PowerCommTools::Iec61850
