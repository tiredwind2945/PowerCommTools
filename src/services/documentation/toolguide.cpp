#include "toolguide.h"

#include <QCoreApplication>

#include <QFile>
#include <QVariantMap>

QVariantList ToolGuide::read(const QString &resourcePath,
                             const QHash<QString, Illustration> &illustrations)
{
    QVariantList chapters;
    QFile file(resourcePath);
    // This service loads only compiled-in help, never paths supplied by a guide link.
    if (!resourcePath.startsWith(QLatin1String(":/")))
        return chapters;
    if (file.open(QIODevice::ReadOnly)) {
        QString title;
        QString body;
        QString preamble;
        QString fence;
        const auto appendChapter = [&] {
            if (title.isEmpty())
                return;
            const auto image = illustrations.value(title);
            chapters.append(QVariantMap{
                {QStringLiteral("title"), title},
                {QStringLiteral("body"), body.trimmed()},
                {QStringLiteral("image"), image.url},
                {QStringLiteral("caption"), image.caption}});
        };
        const auto lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        for (const auto &line : lines) {
            const auto clean = line.trimmed();
            if (title.isEmpty() && clean.endsWith(QStringLiteral("<!-- web-only -->")))
                continue;
            if (clean.startsWith(QStringLiteral("```")) || clean.startsWith(QStringLiteral("~~~"))) {
                const auto delimiter = clean.left(3);
                if (fence.isEmpty())
                    fence = delimiter;
                else if (clean == fence)
                    fence.clear();
            }
            if (fence.isEmpty() && line.startsWith(QStringLiteral("## "))) {
                appendChapter();
                body = title.isEmpty() ? preamble : QString{};
                title = line.mid(3).trimmed();
            } else if (!title.isEmpty()) {
                body += line + QLatin1Char('\n');
            } else if (!line.startsWith(QStringLiteral("# "))) {
                preamble += line + QLatin1Char('\n');
            }
        }
        appendChapter();
    }
    if (chapters.isEmpty()) {
        chapters.append(QVariantMap{{QStringLiteral("title"), QCoreApplication::translate("ToolGuide", "使用说明")},
            {QStringLiteral("body"), QCoreApplication::translate("ToolGuide", "未能打开内置说明。")},
            {QStringLiteral("image"), QString{}}});
    }
    return chapters;
}
