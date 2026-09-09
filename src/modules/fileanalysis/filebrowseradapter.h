#pragma once

#include "browserdocument.h"

namespace FileBrowserAdapter {

QString viewerKind(const QString &path);
BrowserDocument load(const QString &path, const QString &kind, QString *error);

} // namespace FileBrowserAdapter
