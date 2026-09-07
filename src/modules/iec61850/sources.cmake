set(powercommtools_iec61850_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml
    ${CMAKE_CURRENT_LIST_DIR}/PropertyTable.qml
    ${CMAKE_CURRENT_LIST_DIR}/MockTree.qml
)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850Page.qml)
foreach(_component PropertyTable MockTree)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_component}.qml
        PROPERTIES QT_RESOURCE_ALIAS qml/components/${_component}.qml)
endforeach()
