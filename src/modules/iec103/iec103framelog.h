#pragma once

#include <powercomm/iec103/iec103diagnosticframe.h>

class CommunicationLogController;

namespace Iec103FrameLog {
void addRawReceive(CommunicationLogController &log, const QString &channel,
                   const QString &session, const QString &remote, const QByteArray &bytes);
void addFrame(CommunicationLogController &log, const QString &channel, const QString &session,
              const QString &remote, const PowerComm::Iec103::Iec103DiagnosticFrame &frame);
}
