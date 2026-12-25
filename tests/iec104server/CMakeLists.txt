qt_add_executable(iec104servertriagetest tstiec104servertriage.cpp)
target_include_directories(iec104servertriagetest PRIVATE
    ../../src/modules/iec104/server
)
target_link_libraries(iec104servertriagetest PRIVATE
    powercommtools_iec104server
    Qt6::Core
    Qt6::Test
)
add_test(NAME iec104servertriage COMMAND iec104servertriagetest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-triage-test.txt,txt)

qt_add_executable(iec104serverworkspacetest tstiec104serverworkspace.cpp)
target_link_libraries(iec104serverworkspacetest PRIVATE powercommtools_iec104server
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin powercommtools_iec104qmlplugin
    Qt6::Network Qt6::Test Qt6::Qml Qt6::Quick Qt6::QuickControls2)
add_test(NAME iec104serverworkspace COMMAND iec104serverworkspacetest)

qt_add_executable(iec104servertest tstiec104servercontroller.cpp)
qt_add_executable(iec104matrixtest tstiec104conformancematrix.cpp)
target_link_libraries(iec104matrixtest PRIVATE powercommtools_iec104server Qt6::Test)
add_test(NAME iec104matrix COMMAND iec104matrixtest)
target_link_libraries(iec104servertest PRIVATE powercommtools_iec104server
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_iec104qmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME iec104servercontroller COMMAND iec104servertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-test.txt,txt)
add_test(NAME iec104servermigration COMMAND iec104servertest
    restoresLastSelectedServerFromLegacyList ignoresInvalidLegacyServerSelection
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-migration-test.txt,txt)
add_test(NAME iec104loggingworkflow COMMAND iec104servertest
    logsStructuredConnectionDiagnostics sessionLifecycleLogsKeepPeerIdentity
    submissionLogsKeepRequestedPeerAfterClosure assignsPointValuesAndSendsTestFlag
    failureCancelRestartAndRelease
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-logging-workflow-test.txt,txt)
add_test(NAME iec104feedbackmapping COMMAND iec104servertest
    configuredFeedbackMapsCommandsAndRestores feedbackMappingRejectsInvalidTargetsAndChangedTable
    feedbackTargetTypeChangeDisablesMapping feedbackMappingWriteFailureKeepsPrevious
    loadsAndOperatesPage
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-feedback-mapping-test.txt,txt)
add_test(NAME iec104conformance COMMAND iec104servertest
    preparesAndSubmitsManualTestPoint conformanceDataValidationAndCache
    conformanceControlAndSetpointCatalog
    conformanceSystemAndParameterCatalog conformanceFileCatalog conformanceLinkFaults
    loadsAndOperatesConformancePage
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-conformance-test.txt,txt)

qt_add_executable(iec104serversimulationtest tstiec104serversimulation.cpp)
target_link_libraries(iec104serversimulationtest PRIVATE powercommtools_iec104server powercommtools_language
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_iec104qmlplugin Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME iec104serversimulation COMMAND iec104serversimulationtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-simulation-test.txt,txt)
add_test(NAME iec104serversimulationoffline COMMAND iec104serversimulationtest englishOfflineSimulationFeedback
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-simulation-offline-test.txt,txt)
add_test(NAME iec104serversimulationregression COMMAND iec104servertest
    assignsPointValuesAndSendsTestFlag timestampsSpontaneousStatusWhenSoeEnabled
    loopbackInterrogationAndSubmission
    pointFiltersSelectionAndLimit setpointFeedbackKeepsControlType
    failureCancelRestartAndRelease reimportsPointTable restoresLastPointTable
    loadsAndOperatesPage tabAvailabilityFollowsPointTable
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-simulation-regression-test.txt,txt)
set_tests_properties(iec104serversimulation iec104serversimulationregression iec104serversimulationoffline PROPERTIES
    TIMEOUT 90 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
# 既有页面交互用例使用中文界面文字定位；只固定该入口的运行环境。
set_property(TEST iec104serversimulationregression APPEND PROPERTY ENVIRONMENT
    "LC_ALL=zh_CN.UTF-8" "LANG=zh_CN.UTF-8" "LANGUAGE=zh_CN:zh")
if(WIN32)
    set_property(TEST iec104serversimulation iec104serversimulationregression APPEND PROPERTY
        ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104serversimulation iec104serversimulationregression iec104serversimulationoffline PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
set_tests_properties(iec104servercontroller iec104loggingworkflow iec104feedbackmapping iec104conformance iec104matrix
    iec104servertriage iec104serverworkspace iec104servermigration PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
set_property(TEST iec104feedbackmapping APPEND PROPERTY ENVIRONMENT
    "LC_ALL=zh_CN.UTF-8" "LANG=zh_CN.UTF-8" "LANGUAGE=zh_CN:zh")
if(WIN32)
    set_property(TEST iec104servercontroller iec104loggingworkflow iec104feedbackmapping iec104conformance iec104matrix
        iec104servertriage iec104serverworkspace iec104servermigration APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104servercontroller iec104loggingworkflow iec104feedbackmapping iec104conformance iec104matrix
        iec104servertriage iec104serverworkspace iec104servermigration PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
