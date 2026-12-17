set(powercommtools_fileanalysis_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/ComtradeWaveformBrowser.qml
    ${CMAKE_CURRENT_LIST_DIR}/DwgFileBrowser.qml
    ${CMAKE_CURRENT_LIST_DIR}/SvgFileBrowser.qml
    ${CMAKE_CURRENT_LIST_DIR}/ScdFileBrowser.qml
    ${CMAKE_CURRENT_LIST_DIR}/SclCompareDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisWorkspacePage.qml
    ${CMAKE_CURRENT_LIST_DIR}/StructuredFileBrowser.qml
    ${CMAKE_CURRENT_LIST_DIR}/ValidationIssuesPanel.qml
)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/ComtradeWaveformBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/ComtradeWaveformBrowser.qml)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/SvgFileBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/SvgFileBrowser.qml)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/DwgFileBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/DwgFileBrowser.qml)

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/FileAnalysisPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisWorkspacePage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/FileAnalysisWorkspacePage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/StructuredFileBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/StructuredFileBrowser.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ValidationIssuesPanel.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/ValidationIssuesPanel.qml
)

set(powercommtools_fileanalysis_sources
    ${CMAKE_CURRENT_LIST_DIR}/browserdocument.h
    ${CMAKE_CURRENT_LIST_DIR}/dwgcanvas.h
    ${CMAKE_CURRENT_LIST_DIR}/dwgcanvas.cpp
    ${CMAKE_CURRENT_LIST_DIR}/dwgscene.h
    ${CMAKE_CURRENT_LIST_DIR}/dwgscene.cpp
    ${CMAKE_CURRENT_LIST_DIR}/browsertablemodel.h
    ${CMAKE_CURRENT_LIST_DIR}/browsertablemodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filebrowseradapter.h
    ${CMAKE_CURRENT_LIST_DIR}/filebrowseradapter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/fileanalysissession.h
    ${CMAKE_CURRENT_LIST_DIR}/fileanalysissession.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filebrowsercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filebrowsercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/scdviewercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/sclcomparisonmodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/sclcomparisonmodel.h
    ${CMAKE_CURRENT_LIST_DIR}/scdviewercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/scdviewmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scdviewmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/validationissuemodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/validationissuemodel.h
)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/SclCompareDialog.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/SclCompareDialog.qml)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/ScdFileBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/ScdFileBrowser.qml)

set(powercommtools_fileanalysis_qml_types ${CMAKE_CURRENT_LIST_DIR}/fileanalysisqmltypes.h)
