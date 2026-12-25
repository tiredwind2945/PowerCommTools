qt_add_executable(iec104triagetest
    tstiec104triage.cpp
)

qt_add_executable(iec104connectionstest tstiec104connections.cpp)
target_link_libraries(iec104connectionstest PRIVATE powercommtools_iec104client powercommtools_iec104server
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_iec104qmlplugin PowerComm::IEC104 Qt6::Test Qt6::Quick
    Qt6::QuickControls2 Qt6::Network)
add_test(NAME iec104multiconnection COMMAND iec104connectionstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-connections-test.txt,txt)
add_test(NAME iec104multiconnectionworkflow COMMAND iec104connectionstest
    settingsAndValidation duplicateEndpointAcrossSavePaths persistenceFailureKeepsList sidebarShowsBothErrorSources
    simultaneousConnectionsAndCommandTarget exportBlocksRemoval pageSwitchesModelsAndKeepsFilters
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-multiconnection-workflow-test.txt,txt)
add_test(NAME iec104quickpointtable COMMAND iec104connectionstest generatesTablesAndStartsBothPages
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-quick-point-table-test.txt,txt)
add_test(NAME iec104examplepointtable COMMAND iec104connectionstest
    exampleWorkspaceLifecycle exampleRespectsExistingSettings exampleLoopback exampleMenu
    workspaceDiagnosticsIncludesEveryConnection
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-example-point-table-test.txt,txt)
set_tests_properties(iec104multiconnection iec104multiconnectionworkflow iec104quickpointtable
    iec104examplepointtable PROPERTIES TIMEOUT 90
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
# 侧栏错误展示用例通过已有的中文提示确认两个错误来源均可见。
set_property(TEST iec104multiconnectionworkflow APPEND PROPERTY ENVIRONMENT
    "LC_ALL=zh_CN.UTF-8" "LANG=zh_CN.UTF-8" "LANGUAGE=zh_CN:zh")
if(WIN32)
    set_tests_properties(iec104multiconnection iec104multiconnectionworkflow iec104quickpointtable iec104examplepointtable
        PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
target_include_directories(iec104triagetest PRIVATE
    ../../src/modules/iec104/client
)
target_link_libraries(iec104triagetest PRIVATE
    powercommtools_iec104client
    PowerComm::IEC104
    Qt6::Core
    Qt6::Test
)
add_test(NAME iec104triage COMMAND iec104triagetest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-triage-test.txt,txt)
set_tests_properties(iec104triage PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
if(WIN32)
    # 纯 C++ 用例不构建 Quick 插件，运行期仍需 Qt 运行库在 PATH 中。
    set_tests_properties(iec104triage PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(iec104clienttest
    tstiec104clientcontroller.cpp
)

target_include_directories(iec104clienttest PRIVATE
    ../../src/modules/iec104/client
)

target_link_libraries(iec104clienttest PRIVATE
    powercommtools_iec104client
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    powercommtools_iec104qmlplugin
    PowerComm::IEC104
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)

add_test(NAME iec104clientcontroller COMMAND iec104clienttest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-client-test.txt,txt)
set_tests_properties(iec104clientcontroller PROPERTIES
    TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

add_test(NAME iec104connectionworkflow COMMAND iec104clienttest
    rejectsInvalidConnectionParameters validatesCommonAddressSize reportsProtocolActionsWithoutConnection
    savingConfigurationCancelsPendingReconnect connectPersistsLastUsedSettings
    restoresConnectionOptionsAndLastPointTable
    reconnectsAutomaticallyAfterServerRestart connectsAndReceivesGeneralInterrogationData
    oneByteCommonAddressInterrogation
    triageUsesOnlyCurrentCompleteTimestamp
    notifiesGeneralInterrogationCompletion separatesStationInterrogationFromSpontaneousAndCommands
    autoScrollIgnoresStationInterrogation autoScrollTracksFilteredPoint
    generalInterrogationResultsKeepRequestSession
    triageUsesStructuredStages
    loadsIec104Page triageViewMatchesSession failedImportKeepsAutoConnectDialogOpen
    successfulImportClosesDialog
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-connection-workflow-test.txt,txt)
set_tests_properties(iec104connectionworkflow PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

add_test(NAME iec104commandworkflow COMMAND iec104clienttest
    executesRemoteControlAndSetpoint setpointRejectsFloatOverflow
    cancelCommandRequiresSelectedStage disconnectDuringCommandFailsStateMachine
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-command-workflow-test.txt,txt)
set_tests_properties(iec104commandworkflow PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

if(WIN32)
    set_tests_properties(iec104clientcontroller iec104connectionworkflow iec104commandworkflow PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

qt_add_executable(iec104datamodeltest tstiec104datamodel.cpp)
target_link_libraries(iec104datamodeltest PRIVATE
    powercommtools_iec104client
    PowerComm::IEC104
    Qt6::Core
    Qt6::Test
)
add_test(NAME iec104datamodel COMMAND iec104datamodeltest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-data-model-test.txt,txt)
set_tests_properties(iec104datamodel PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(iec104datamodel PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(iec104eventhistorytest tstiec104eventhistory.cpp)
target_link_libraries(iec104eventhistorytest PRIVATE powercommtools_iec104client Qt6::Test)
add_test(NAME iec104eventhistory COMMAND iec104eventhistorytest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-event-history-test.txt,txt)
set_tests_properties(iec104eventhistory PROPERTIES TIMEOUT 60
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

qt_add_executable(iec104typedcommandstest tstiec104typedcommands.cpp)
target_link_libraries(iec104typedcommandstest PRIVATE powercommtools_iec104client
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin powercommtools_iec104qmlplugin
    PowerComm::IEC104 Qt6::Test Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2)
add_test(NAME iec104typedcommands COMMAND iec104typedcommandstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-typed-commands-test.txt,txt)
set_tests_properties(iec104typedcommands PROPERTIES TIMEOUT 90
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

qt_add_executable(iec104logdiagnosticstest tstiec104logdiagnostics.cpp)
target_link_libraries(iec104logdiagnosticstest PRIVATE
    powercommtools_iec104client powercommtools_iec104server
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_iec104qmlplugin Qt6::Test Qt6::Quick Qt6::QuickControls2 Qt6::Network)
add_test(NAME iec104logdiagnostics COMMAND iec104logdiagnosticstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-log-diagnostics-test.txt,txt)
set_tests_properties(iec104logdiagnostics PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(iec104logdiagnostics PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
qt_add_executable(iec104pointimporttest tstiec104pointimport.cpp)
target_link_libraries(iec104pointimporttest PRIVATE powercommtools_iec104client
    powercommtools_iec104server QXlsx::QXlsx Qt6::Test)
target_compile_definitions(iec104pointimporttest PRIVATE
    POWERCOMM_FRAMEWORK_TEST_DATA_DIR="${POWERCOMM_FRAMEWORK_SOURCE_DIR}/tests/data")
add_test(NAME iec104pointimport COMMAND iec104pointimporttest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-point-import-test.txt,txt)
add_test(NAME iec104pointencoding COMMAND iec104pointimporttest
    detectsCsvEncodingWarning validatesWholeFile importsExcelAddressAndUnit importsRcdLikeReferenceServer
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-point-encoding-test.txt,txt)
add_test(NAME iec104pointgeneration COMMAND iec104pointimporttest
    generatesReusableQuickCsv rejectsInvalidQuickCounts
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-point-generation-test.txt,txt)
set_tests_properties(iec104pointimport iec104pointencoding iec104pointgeneration PROPERTIES TIMEOUT 40
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

qt_add_executable(iec104monitortest tstiec104monitor.cpp)
target_link_libraries(iec104monitortest PRIVATE powercommtools_iec104client
    powercommtools_iec104server Qt6::Test Qt6::Network)
add_test(NAME iec104monitor COMMAND iec104monitortest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-monitor-test.txt,txt)
set_tests_properties(iec104monitor PROPERTIES TIMEOUT 40
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
