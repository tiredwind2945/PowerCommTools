set(powercommtools_iec104server_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec104servercontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104servercontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104serverinstancemodel.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104serverinstancemodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104serversimulation.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104serversimulation.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104serversimulationcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104servertriage.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104servertriage.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104serverconformance.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104conformancematrix.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104conformancematrix.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104servermodels.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104servermodels.cpp
)
set(powercommtools_iec104server_qml_types ${CMAKE_CURRENT_LIST_DIR}/iec104serverqmltypes.h)
set(powercommtools_iec104server_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerInstanceList.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerInstanceDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerConformancePage.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ConformanceDataEditor.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ConformanceFeedbackStrip.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerCommandDrawer.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerAssignDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ServerSimulationDialog.qml
)
foreach(_qml IN LISTS powercommtools_iec104server_qml_files)
    get_filename_component(_name ${_qml} NAME)
    set_source_files_properties(${_qml} PROPERTIES QT_RESOURCE_ALIAS ${_name})
endforeach()
