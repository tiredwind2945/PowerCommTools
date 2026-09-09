set(powercommtools_shell_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/../services/language/SettingsPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/AppPages.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppCheckBox.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppComboBox.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppSwitch.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppTextField.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppToolButton.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppScrollBar.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppMenu.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppMenuItem.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppButton.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppIcon.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/ModernIcon.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/FormField.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/NavigationRail.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/PageHeader.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/Panel.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/TableFilterHeader.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/SectionTabs.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/ToolCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/WindowResizeHandles.qml
    ${CMAKE_CURRENT_LIST_DIR}/pages/HomePage.qml
    ${CMAKE_CURRENT_LIST_DIR}/pages/PlaceholderPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/theme/Theme.qml
)

foreach(_qml_file IN LISTS powercommtools_shell_qml_files)
    file(RELATIVE_PATH _qml_relative "${CMAKE_CURRENT_LIST_DIR}" "${_qml_file}")
    set_source_files_properties("${_qml_file}" PROPERTIES QT_RESOURCE_ALIAS "qml/${_qml_relative}")
endforeach()
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/theme/Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../services/language/SettingsPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/SettingsPage.qml)
