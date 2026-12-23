set(powercommtools_iec104pointtable_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ExampleNotice.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104PointImportDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104PointTableButton.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104PointTableMenu.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104QuickPointTableDialog.qml
)
foreach(_qml IN LISTS powercommtools_iec104pointtable_qml_files)
    get_filename_component(_name ${_qml} NAME)
    set_source_files_properties(${_qml} PROPERTIES QT_RESOURCE_ALIAS ${_name})
endforeach()
