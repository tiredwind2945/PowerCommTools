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
add_test(NAME iec104loggingworkflow COMMAND iec104servertest
    logsStructuredConnectionDiagnostics sessionLifecycleLogsKeepPeerIdentity
    submissionLogsKeepRequestedPeerAfterClosure assignsPointValuesAndSendsTestFlag
    failureCancelRestartAndRelease
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-logging-workflow-test.txt,txt)
add_test(NAME iec104conformance COMMAND iec104servertest
    preparesAndSubmitsManualTestPoint conformanceDataValidationAndCache
    conformanceControlAndSetpointCatalog
    conformanceSystemAndParameterCatalog conformanceFileCatalog conformanceLinkFaults
    loadsAndOperatesConformancePage
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-conformance-test.txt,txt)
set_tests_properties(iec104servercontroller iec104loggingworkflow iec104conformance iec104matrix
    iec104servertriage PROPERTIES TIMEOUT 60
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_property(TEST iec104servercontroller iec104loggingworkflow iec104conformance iec104matrix
        iec104servertriage APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104servercontroller iec104loggingworkflow iec104conformance iec104matrix
        iec104servertriage PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
