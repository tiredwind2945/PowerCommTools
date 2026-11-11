set(powercommtools_iec61850_common_sources
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850pointmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850pointmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850modelmapping.h
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850modelmapping.cpp
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850reportmapping.h
    ${CMAKE_CURRENT_LIST_DIR}/common/iec61850reportmapping.cpp
)

set(powercommtools_iec61850_client_sources
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientcontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientsessionmanager.h
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientsessionmanager.cpp
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientmodels.cpp
)

set(powercommtools_iec61850_server_sources
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850servercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850servercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850serverreportmodel.h
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850serverreportmodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850networkmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850networkmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850networkhelper.h
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850networkhelper.cpp
)

set(powercommtools_iec61850_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/client/iec61850clientqmltypes.h
    ${CMAKE_CURRENT_LIST_DIR}/server/iec61850serverqmltypes.h)

set(powercommtools_iec61850_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850Workspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850EngineeringGuideDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/client/Iec61850ClientPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/client/Iec61850PropertyTable.qml
    ${CMAKE_CURRENT_LIST_DIR}/server/Iec61850ServerPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/server/Iec61850NetworkConfigDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850CategorySelector.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850IedTree.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850ResizableHeader.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850PointPicker.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850TableCopyMenu.qml
    ${CMAKE_CURRENT_LIST_DIR}/common/Iec61850NavigationTree.qml)

foreach(_qml_file IN LISTS powercommtools_iec61850_qml_files)
    get_filename_component(_qml_name "${_qml_file}" NAME)
    set_source_files_properties("${_qml_file}"
        PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()
