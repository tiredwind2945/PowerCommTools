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

public:
    explicit LanguageService(QObject *parent = nullptr);
    ~LanguageService() override;

    QString language() const { return m_language; }
    QString effectiveLanguage() const { return m_effectiveLanguage; }
    Q_INVOKABLE bool setLanguage(const QString &language);
    static QString resolveLanguage(const QString &selection, const QStringList &uiLanguages);

signals:
    void languageChanged();

private:
    bool applyLanguage(const QString &language);
    QString m_language;
    QString m_effectiveLanguage;
    std::unique_ptr<QTranslator> m_translator;
};
