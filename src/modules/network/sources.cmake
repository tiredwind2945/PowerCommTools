set(powercommtools_network_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/NetworkToolsPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/NetworkDiagnosticsPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/NetworkFoldHeader.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/NetworkAdapterCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/NetworkAdapterDetailCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/NetworkEventLogCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/NetworkInfoPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/NetworkOverviewCard.qml
    ${CMAKE_CURRENT_LIST_DIR}/info/RouteTableCard.qml
)

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/NetworkToolsPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/NetworkToolsPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/NetworkDiagnosticsPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/NetworkDiagnosticsPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/NetworkFoldHeader.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/NetworkFoldHeader.qml
)
foreach(_network_page NetworkAdapterCard NetworkAdapterDetailCard NetworkEventLogCard NetworkInfoPage NetworkOverviewCard RouteTableCard)
    set_source_files_properties(
        ${CMAKE_CURRENT_LIST_DIR}/info/${_network_page}.qml
        PROPERTIES QT_RESOURCE_ALIAS qml/pages/${_network_page}.qml
    )
endforeach()

set(powercommtools_network_sources
    ${CMAKE_CURRENT_LIST_DIR}/networkdiagnosticscontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/networkdiagnosticscontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/networkrunevidence.cpp
    ${CMAKE_CURRENT_LIST_DIR}/networkrunevidence.h
    ${CMAKE_CURRENT_LIST_DIR}/networkprobeadapter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/networkprobeadapter.h
    ${CMAKE_CURRENT_LIST_DIR}/detectionresultmodel.cpp
    ${CMAKE_CURRENT_LIST_DIR}/detectionresultmodel.h
    ${CMAKE_CURRENT_LIST_DIR}/networkdiagnostichelpers.cpp
    ${CMAKE_CURRENT_LIST_DIR}/networkdiagnostichelpers.h
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfocontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfocontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfomodels.cpp
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfomodels.h
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfoprovider.cpp
    ${CMAKE_CURRENT_LIST_DIR}/info/networkinfoprovider.h
)

set(powercommtools_network_qml_types ${CMAKE_CURRENT_LIST_DIR}/networkqmltypes.h)
