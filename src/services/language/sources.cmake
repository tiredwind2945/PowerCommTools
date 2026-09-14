set(powercommtools_language_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/SettingsPage.qml)
set(powercommtools_language_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/languageqmltypes.h)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/SettingsPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/SettingsPage.qml)
