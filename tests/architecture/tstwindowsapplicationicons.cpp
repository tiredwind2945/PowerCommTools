#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QStringList>
#include <qt_windows.h>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList executables = app.arguments().mid(1);
    if (executables.isEmpty()) {
        qCritical("Expected at least one application executable to check.");
        return 1;
    }

    int result = 0;
    for (const QString &executable : executables) {
        const QString nativePath = QDir::toNativeSeparators(executable);
        const HMODULE module = LoadLibraryExW(reinterpret_cast<LPCWSTR>(nativePath.utf16()), nullptr,
                                              LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        if (!module) {
            const DWORD error = GetLastError();
            qCritical().noquote() << executable << "could not be opened as a resource file. Win32 error" << error;
            result = 1;
            continue;
        }

        // Qt looks up this named resource when it registers the native window class.
        const auto icon = static_cast<HICON>(LoadImageW(module, L"IDI_ICON1", IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
        if (icon) {
            DestroyIcon(icon);
        } else {
            const DWORD error = GetLastError();
            qCritical().noquote() << executable << "could not load IDI_ICON1. Win32 error" << error;
            result = 1;
        }
        FreeLibrary(module);
    }
    return result;
}
