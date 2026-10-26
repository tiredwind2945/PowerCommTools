set(powercommtools_communicationlog_sources
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogarchivecontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogarchivecontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogreader.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogreader.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogcontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogcopytext.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogexportcoordinator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogexportcoordinator.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogexporter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogexporter.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogjson.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogmodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogmodels.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogrecorder.cpp
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogrecorder.h
    ${CMAKE_CURRENT_LIST_DIR}/communicationlogrecords.h
)

set(powercommtools_communicationlog_qml_types ${CMAKE_CURRENT_LIST_DIR}/communicationlogqmltypes.h)

set(powercommtools_communicationlog_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/CommunicationLogPanel.qml
    ${CMAKE_CURRENT_LIST_DIR}/CommunicationLogArchiveView.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/CommunicationLogArchiveView.qml
    PROPERTIES QT_RESOURCE_ALIAS CommunicationLogArchiveView.qml)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/CommunicationLogPanel.qml
    PROPERTIES QT_RESOURCE_ALIAS CommunicationLogPanel.qml)
