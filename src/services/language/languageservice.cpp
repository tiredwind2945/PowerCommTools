#include "languageservice.h"

#include "settingsservice.h"

#include <QCoreApplication>
#include <QLocale>

// The service lives in a static library; explicitly retain its translation resource.
static void initializeTranslations()
{
    Q_INIT_RESOURCE(powercommtoolstranslations);
}

LanguageService::LanguageService(QObject *parent) : QObject(parent)
{
    initializeTranslations();
    const auto saved = SettingsService::readGroup(QStringLiteral("interface"));
    QString selection = saved.value(QStringLiteral("language"), QStringLiteral("system")).toString();
    if (selection != QStringLiteral("system") && selection != QStringLiteral("en")
        && selection != QStringLiteral("zh-CN"))
        selection = QStringLiteral("system");
    applyLanguage(selection);
}

LanguageService::~LanguageService()
{
    if (m_translator)
        QCoreApplication::removeTranslator(m_translator.get());
}

QString LanguageService::resolveLanguage(const QString &selection, const QStringList &uiLanguages)
{
    if (selection == QStringLiteral("en") || selection == QStringLiteral("zh-CN"))
        return selection;
    for (const QString &tag : uiLanguages) {
        const QLocale locale(tag);
        if (locale.language() == QLocale::Chinese && locale.script() == QLocale::SimplifiedChineseScript)
            return QStringLiteral("zh-CN");
        if (locale.language() == QLocale::English)
            return QStringLiteral("en");
    }
    return QStringLiteral("en");
}

bool LanguageService::applyLanguage(const QString &language)
{
    const QString effective = resolveLanguage(language, QLocale::system().uiLanguages());
    if (effective != m_effectiveLanguage) {
        auto translator = std::make_unique<QTranslator>();
        const QString resource = effective == QStringLiteral("zh-CN")
            ? QStringLiteral(":/i18n/powercommtoolszhcn.qm")
            : QStringLiteral(":/i18n/powercommtoolsen.qm");
        // Load before removing the active catalog so failure preserves the current language.
        if (!translator->load(resource) || !QCoreApplication::installTranslator(translator.get()))
            return false;
        if (m_translator)
            QCoreApplication::removeTranslator(m_translator.get());
        m_translator = std::move(translator);
        m_effectiveLanguage = effective;
    }
    m_language = language;
    return true;
}

bool LanguageService::setLanguage(const QString &language)
{
    if (language != QStringLiteral("system") && language != QStringLiteral("en")
        && language != QStringLiteral("zh-CN"))
        return false;
    if (language == m_language
        && resolveLanguage(language, QLocale::system().uiLanguages()) == m_effectiveLanguage)
        return true;
    if (!applyLanguage(language))
        return false;
    SettingsService::writeGroup(QStringLiteral("interface"), {{QStringLiteral("language"), language}});
    emit languageChanged();
    return true;
}
