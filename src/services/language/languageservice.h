#pragma once

#include <QObject>
#include <QStringList>
#include <QTranslator>

#include <memory>

class LanguageService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(QString effectiveLanguage READ effectiveLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool workbenchManaged READ workbenchManaged NOTIFY workbenchManagedChanged)

public:
    explicit LanguageService(QObject *parent = nullptr);
    ~LanguageService() override;

    QString language() const { return m_language; }
    QString effectiveLanguage() const { return m_effectiveLanguage; }
    bool workbenchManaged() const { return m_workbenchManaged; }
    void useWorkbenchPreference();
    bool applyWorkbenchLanguage(const QString &selection, const QString &effective);
    Q_INVOKABLE bool setLanguage(const QString &language);
    static QString resolveLanguage(const QString &selection, const QStringList &uiLanguages);

signals:
    void languageChanged();
    void workbenchManagedChanged();

private:
    bool applyLanguage(const QString &selection, const QString &effective);
    void loadPreference(const QString &group, const QString &fallback);
    QString m_preferenceGroup = QStringLiteral("interface");
    bool m_workbenchManaged = false;
    QString m_language;
    QString m_effectiveLanguage;
    std::unique_ptr<QTranslator> m_translator;
};
