set(powercommtools_iec61850_common_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servermodels.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servermodels.cpp
)

set(powercommtools_iec61850_client_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec61850clientcontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850clientcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec61850clientmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850clientmodels.cpp
)

set(powercommtools_iec61850_server_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec61850networkmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850networkmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec61850networkhelper.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850networkhelper.cpp
)

set(powercommtools_iec61850_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/iec61850clientqmltypes.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850serverqmltypes.h)

set(powercommtools_iec61850_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850Workspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850ClientPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850CategorySelector.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850IedTree.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850ResizableHeader.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850NetworkConfigDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/MockTree.qml
    ${CMAKE_CURRENT_LIST_DIR}/PropertyTable.qml)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850Workspace.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850Workspace.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850ClientPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850ClientPage.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850Page.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850CategorySelector.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850CategorySelector.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850IedTree.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850IedTree.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850ResizableHeader.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850ResizableHeader.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850NetworkConfigDialog.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850NetworkConfigDialog.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/MockTree.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/MockTree.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/PropertyTable.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/PropertyTable.qml)