#include "iec104languagenotifier.h"

#include <QCoreApplication>
#include <QEvent>

namespace Iec104Shared {

LanguageNotifier *LanguageNotifier::instance()
{
    static LanguageNotifier *notifier = nullptr;
    if (notifier)
        return notifier;
    auto *application = QCoreApplication::instance();
    if (!application)
        return nullptr;
    notifier = new LanguageNotifier(application);
    application->installEventFilter(notifier);
    return notifier;
}

LanguageNotifier::LanguageNotifier(QObject *parent)
    : QObject(parent)
{
}

bool LanguageNotifier::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange)
        emit languageChanged();
    return QObject::eventFilter(watched, event);
}

}
