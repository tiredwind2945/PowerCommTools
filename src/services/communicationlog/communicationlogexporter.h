#pragma once

#include "communicationlogrecords.h"

#include <QString>
#include <QVector>

class CommunicationLogExporter final
{
public:
    enum class Format {
        Text,
        Json,
        Pcap,
        PcapNg
    };

    static bool exportEvents(const QVector<CommunicationEventRecord> &records,
                             const QString &path, Format format,
                             QString *errorMessage = nullptr);
    static bool exportFrames(const QVector<ProtocolFrameRecord> &records,
                             const QString &path, Format format,
                             QString *errorMessage = nullptr);
    static bool formatFromName(const QString &name, Format *format);
};
