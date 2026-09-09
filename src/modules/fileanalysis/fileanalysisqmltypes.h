#pragma once

#include "scdviewercontroller.h"
#include "filebrowsercontroller.h"
#include "fileanalysissession.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct ScdViewerControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ScdViewerController)
    QML_NAMED_ELEMENT(ScdViewerController)
};

struct FileBrowserControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(FileBrowserController)
    QML_NAMED_ELEMENT(FileBrowserController)
};

struct FileAnalysisSessionQmlType
{
    Q_GADGET
    QML_FOREIGN(FileAnalysisSession)
    QML_NAMED_ELEMENT(FileAnalysisSession)
};

