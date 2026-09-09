set(powercommtools_iec104_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec104Workspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104LogAnalysisPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TroubleshootingPage.qml
)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec104Workspace.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec104Workspace.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec104LogAnalysisPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec104LogAnalysisPage.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec104TroubleshootingPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec104TroubleshootingPage.qml)
