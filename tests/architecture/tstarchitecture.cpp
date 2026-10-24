#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTextStream>

class ArchitectureTest : public QObject
{
    Q_OBJECT

private slots:
    void testNoDirectProtocolLibInclude();
    void testNoCoreDependsOnTools();
    void testQmlComponentsArePureVisual();
    void testNoAbsoluteDevPaths();

private:
    QString projectRoot() const;
    QStringList findFiles(const QString &root, const QStringList &nameFilters) const;
    bool fileContains(const QString &filePath, const QRegularExpression &re, QString *matchedLine = nullptr) const;
};

QString ArchitectureTest::projectRoot() const
{
    // tests/architecture -> project root is ../../
    QDir dir(QStringLiteral(__FILE__));
    dir.cdUp();
    dir.cdUp();
    dir.cdUp();
    return dir.absolutePath();
}

QStringList ArchitectureTest::findFiles(const QString &root, const QStringList &nameFilters) const
{
    QStringList result;
    QDirIterator it(root, nameFilters, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString path = it.next();
        // Skip build dirs and 3rdparty libredwg source (GPL isolation is via subprocess)
        if (path.contains(QStringLiteral("/.build/")) || path.contains(QStringLiteral("\\.build\\")) ||
            path.contains(QStringLiteral("/build/")) ||
            path.contains(QStringLiteral("/3rdparty/libredwg/")) ||
            path.contains(QStringLiteral("\\3rdparty\\libredwg\\")) ||
            path.contains(QStringLiteral("/install/")) ||
            path.contains(QStringLiteral("/dist/")))
            continue;
        result << path;
    }
    return result;
}

bool ArchitectureTest::fileContains(const QString &filePath, const QRegularExpression &re, QString *matchedLine) const
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    QTextStream ts(&f);
    while (!ts.atEnd()) {
        QString line = ts.readLine();
        auto m = re.match(line);
        if (m.hasMatch()) {
            if (matchedLine) *matchedLine = line.trimmed();
            return true;
        }
    }
    return false;
}

void ArchitectureTest::testNoDirectProtocolLibInclude()
{
    // PowerCommTools must not directly include lib60870 / libiec61850 headers.
    // All protocol access must go via PowerCommCore.
    const QString root = projectRoot() + QStringLiteral("/src");
    const auto files = findFiles(root, {QStringLiteral("*.cpp"), QStringLiteral("*.h"), QStringLiteral("*.qml")});

    // Forbidden includes: direct lib60870 or libiec61850
    QRegularExpression forbidden(R"(#include\s*[<\"].*(lib60870|libiec61850|iec61850-common|iec61850_client|iec61850_server).*[>\"])", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression allowedCore(R"(powercomm/)"); // allowed via Core wrapper

    for (const QString &file : files) {
        // Skip Core's own implementation? We are only scanning src/ which is Tools, not Core.
        // So any direct lib include is forbidden.
        QString matched;
        if (fileContains(file, forbidden, &matched)) {
            // Allow if it's inside cmake/libredwg.cmake or explicitly allowed 3rdparty?
            // We already excluded 3rdparty/libredwg
            // Check if file is part of Tools and not allowed to include directly
            if (!matched.contains(QStringLiteral("powercomm"), Qt::CaseInsensitive)) {
                QFAIL(qPrintable(QStringLiteral("Forbidden direct protocol lib include in %1: %2").arg(file, matched)));
            }
        }
    }
}

void ArchitectureTest::testNoCoreDependsOnTools()
{
    // Simulate check: PowerCommCore should not reference PowerCommTools types.
    // Since we don't have Core sources here (it's sibling repo), we check that
    // Tools' CMake does not create a circular dependency by searching for
    // PowerCommTools includes inside expected Core paths if present.
    const QString frameworkRoot = projectRoot() + QStringLiteral("/../powercommframework/core");
    QDir coreDir(frameworkRoot);
    if (!coreDir.exists()) {
        QSKIP("PowerCommFramework core not present, skip circular check");
    }
    auto coreFiles = findFiles(frameworkRoot, {QStringLiteral("*.cpp"), QStringLiteral("*.h")});
    QRegularExpression toolsInclude(R"(PowerCommTools|powercommtools|src/qml|src/modules)", QRegularExpression::CaseInsensitiveOption);
    for (const QString &file : coreFiles) {
        QString matched;
        if (fileContains(file, toolsInclude, &matched)) {
            // Allow comments? Simple heuristic: if line contains include and tools
            if (matched.contains(QStringLiteral("#include")) && matched.contains(QStringLiteral("powercommtools"), Qt::CaseInsensitive)) {
                QFAIL(qPrintable(QStringLiteral("Core must not depend on Tools: %1 -> %2").arg(file, matched)));
            }
        }
    }
}

void ArchitectureTest::testQmlComponentsArePureVisual()
{
    // src/qml/components should only contain pure visual types, no protocol logic.
    const QString compRoot = projectRoot() + QStringLiteral("/src/qml/components");
    QDir dir(compRoot);
    if (!dir.exists()) {
        QSKIP("components dir not found");
    }
    auto files = findFiles(compRoot, {QStringLiteral("*.qml")});
    QRegularExpression forbiddenLogic(R"(\b(Iec104|Iec61850|Modbus|PowerComm::|libiec61850|import.*PowerComm\.IEC104|import.*PowerComm\.IEC61850))");
    for (const QString &file : files) {
        QString matched;
        if (fileContains(file, forbiddenLogic, &matched)) {
            QFAIL(qPrintable(QStringLiteral("QML components must be pure visual, found protocol logic in %1: %2").arg(file, matched)));
        }
    }
}

void ArchitectureTest::testNoAbsoluteDevPaths()
{
    // Ensure no hard-coded absolute dev paths like C:/Users/... or D:/Code/... except allowed Qt path.
    // Both forward and backward separators are checked, and documentation is scanned as well.
    const QString root = projectRoot();
    auto files = findFiles(root + QStringLiteral("/src"), {QStringLiteral("*.cpp"), QStringLiteral("*.h"), QStringLiteral("*.qml"), QStringLiteral("*.cmake")});
    files += findFiles(root + QStringLiteral("/cmake"), {QStringLiteral("*.cmake")});
    files += findFiles(root + QStringLiteral("/docs"), {QStringLiteral("*.md")});
    files += QStringList{root + QStringLiteral("/CMakeLists.txt")};

    QRegularExpression absPath(R"((C|D):[\\/](Users|Code)[\\/])", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression allowedQt(R"(C:/Qt/6\.10\.3/msvc2022_64)"); // allowed dev convenience

    for (const QString &file : files) {
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
        QTextStream ts(&f);
        int lineNo = 0;
        while (!ts.atEnd()) {
            QString line = ts.readLine();
            ++lineNo;
            if (line.contains(allowedQt)) continue; // skip allowed
            if (absPath.match(line).hasMatch()) {
                QFAIL(qPrintable(QStringLiteral("Absolute dev path found in %1:%2 -> %3").arg(file).arg(lineNo).arg(line.trimmed())));
            }
        }
    }
}

QTEST_MAIN(ArchitectureTest)
#include "tstarchitecture.moc"
