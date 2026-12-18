set(powercommtools_application_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/AppPages.qml
    ${CMAKE_CURRENT_LIST_DIR}/pages/HomePage.qml
)

set(powercommtools_controls_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/components/AppCheckBox.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/AppComboBox.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/MenuOptionButton.qml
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
    ${CMAKE_CURRENT_LIST_DIR}/components/WorkspaceViewport.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/SectionTabs.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/ToolCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/ToolGuideDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/WindowResizeHandles.qml
    ${CMAKE_CURRENT_LIST_DIR}/components/PlaceholderPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/theme/Theme.qml
)

set(powercommtools_appsupport_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/ProtocolApplicationWindow.qml
    ${CMAKE_CURRENT_LIST_DIR}/StartupModeSelector.qml
    ${CMAKE_CURRENT_LIST_DIR}/ThemeMenuButton.qml
    ${CMAKE_CURRENT_LIST_DIR}/ThemeModeList.qml
)

foreach(_qml_file IN LISTS powercommtools_application_qml_files)
    file(RELATIVE_PATH _qml_relative "${CMAKE_CURRENT_LIST_DIR}" "${_qml_file}")
    set_source_files_properties("${_qml_file}" PROPERTIES QT_RESOURCE_ALIAS "qml/${_qml_relative}")
endforeach()

foreach(_qml_file IN LISTS powercommtools_controls_qml_files powercommtools_appsupport_qml_files)
    get_filename_component(_qml_name "${_qml_file}" NAME)
    set_source_files_properties("${_qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/theme/Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
