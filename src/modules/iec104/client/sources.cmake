set(powercommtools_iec104client_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec104Page.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ClientCommandDrawer.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TriageView.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TriagePopup.qml
)

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/Iec104Page.qml
    PROPERTIES QT_RESOURCE_ALIAS Iec104Page.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ClientCommandDrawer.qml
    PROPERTIES QT_RESOURCE_ALIAS Iec104ClientCommandDrawer.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TriageView.qml
    PROPERTIES QT_RESOURCE_ALIAS Iec104TriageView.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TriagePopup.qml
    PROPERTIES QT_RESOURCE_ALIAS Iec104TriagePopup.qml
)

set(powercommtools_iec104client_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec104clientcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104clientcontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104datamodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104datamodel.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104triage.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104triage.h
)

set(powercommtools_iec104client_qml_types ${CMAKE_CURRENT_LIST_DIR}/iec104qmltypes.h)
