#pragma once

#include <powercomm/data/model/scdmodel.h>

#include <QChar>
#include <QString>

namespace PowerCommTools::Iec61850 {

QString logicalNodeName(const PowerComm::Data::SclLogicalNodeInfo &node);
QString pathWithSeparator(QString value, QChar separator);
int categoryOf(const QString &fc, const QString &cdc = {});
bool ignoredAttribute(const PowerComm::Data::SclDataAttributeInfo &attribute);
bool isPrimaryPointAttribute(int category,
                             const PowerComm::Data::SclDataAttributeInfo &attribute);

} // namespace PowerCommTools::Iec61850
