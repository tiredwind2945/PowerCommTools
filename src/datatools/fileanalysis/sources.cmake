set(powercommtools_fileanalysis_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/StructuredFileBrowser.qml
)

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/FileAnalysisPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/FileAnalysisPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/StructuredFileBrowser.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/StructuredFileBrowser.qml
)

set(powercommtools_fileanalysis_sources
    ${CMAKE_CURRENT_LIST_DIR}/filebrowsercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filebrowsercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/scdviewercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scdviewercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/scdviewmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scdviewmodels.h
)
