set(powercommtools_iec61850_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servermodels.h
    ${CMAKE_CURRENT_LIST_DIR}/iec61850servermodels.cpp
)

set(powercommtools_iec61850_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/iec61850serverqmltypes.h)

set(powercommtools_iec61850_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml)

set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Iec61850Page.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850Page.qml)
