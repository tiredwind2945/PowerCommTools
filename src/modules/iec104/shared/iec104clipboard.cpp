#include "iec104clipboard.h"

#include <QClipboard>
#include <QGuiApplication>

namespace Iec104Shared {

void copyTextToClipboard(const QString &text)
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

}
