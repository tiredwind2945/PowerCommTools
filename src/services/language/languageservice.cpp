#include "languageservice.h"

#include "settingsservice.h"

#include <QCoreApplication>
#include <QLocale>

namespace {
QString catalogPath(const QString &language)
{
    if (language == QStringLiteral("zh-CN"))
        return QStringLiteral(":/i18n/powercommtoolszhcn.qm");
    if (language == QStringLiteral("en"))
        return QStringLiteral(":/i18n/powercommtoolsen.qm");
    if (language == QStringLiteral("ja"))
        return QStringLiteral(":/i18n/powercommtoolsja.qm");
    if (language == QStringLiteral("ko"))
        return QStringLiteral(":/i18n/powercommtoolsko.qm");
    if (language == QStringLiteral("fr"))
        return QStringLiteral(":/i18n/powercommtoolsfr.qm");
    return {};
}
} // namespace

// The service lives in a static library; explicitly retain its translation resource.
static void initializeTranslations()
{
    Q_INIT_RESOURCE(powercommtoolstranslations);
}

LanguageService::LanguageService(QObject *parent) : QObject(parent)
{
    initializeTranslations();
    loadPreference(m_preferenceGroup, QStringLiteral("system"));
}

LanguageService::~LanguageService()
{
    if (m_translator)
        QCoreApplication::removeTranslator(m_translator.get());
}

QString LanguageService::resolveLanguage(const QString &selection, const QStringList &uiLanguages)
{
    if (!catalogPath(selection).isEmpty())
        return selection;
    for (const QString &tag : uiLanguages) {
        const QLocale locale(tag);
        if (locale.language() == QLocale::Chinese && locale.script() == QLocale::SimplifiedChineseScript)
            return QStringLiteral("zh-CN");
        if (locale.language() == QLocale::Japanese)
            return QStringLiteral("ja");
        if (locale.language() == QLocale::Korean)
            return QStringLiteral("ko");
        if (locale.language() == QLocale::French)
            return QStringLiteral("fr");
        if (locale.language() == QLocale::English)
            return QStringLiteral("en");
    }
    return QStringLiteral("en");
}

bool LanguageService::applyLanguage(const QString &selection, const QString &effective)
{
    if (effective != m_effectiveLanguage) {
        auto translator = std::make_unique<QTranslator>();
        const QString resource = catalogPath(effective);
        // Load before removing the active catalog so failure preserves the current language.
        if (!translator->load(resource) || !QCoreApplication::installTranslator(translator.get()))
            return false;
        if (m_translator)
            QCoreApplication::removeTranslator(m_translator.get());
        m_translator = std::move(translator);
        m_effectiveLanguage = effective;
    }
    m_language = selection;
    return true;
}

void LanguageService::loadPreference(const QString &group, const QString &fallback)
{
    const auto saved = SettingsService::readGroup(group);
    QString selection = saved.value(QStringLiteral("language"), fallback).toString();
    if (selection != QStringLiteral("system") && catalogPath(selection).isEmpty())
        selection = fallback;
    const auto effective = resolveLanguage(selection, QLocale::system().uiLanguages());
    if ((selection != m_language || effective != m_effectiveLanguage)
        && applyLanguage(selection, effective))
        emit languageChanged();
}

void LanguageService::useWorkbenchPreference()
{
    if (m_workbenchManaged)
        return;
    m_preferenceGroup = QStringLiteral("workbench");
    loadPreference(m_preferenceGroup, m_language.isEmpty() ? QStringLiteral("system") : m_language);
}

bool LanguageService::applyWorkbenchLanguage(const QString &selection, const QString &effective)
{
    if (catalogPath(effective).isEmpty()
        || (selection != QStringLiteral("system") && selection != effective))
        return false;
    const bool changed = selection != m_language || effective != m_effectiveLanguage;
    if (changed && !applyLanguage(selection, effective))
        return false;
    if (!m_workbenchManaged) {
        m_workbenchManaged = true;
        emit workbenchManagedChanged();
    }
    if (changed)
        emit languageChanged();
    return true;
}

bool LanguageService::setLanguage(const QString &language)
{
    if (m_workbenchManaged || (language != QStringLiteral("system") && catalogPath(language).isEmpty()))
        return false;
    const auto effective = resolveLanguage(language, QLocale::system().uiLanguages());
    if (language == m_language && effective == m_effectiveLanguage)
        return true;
    if (!applyLanguage(language, effective))
        return false;
    SettingsService::writeGroup(m_preferenceGroup, {{QStringLiteral("language"), language}});
    emit languageChanged();
    return true;
}
