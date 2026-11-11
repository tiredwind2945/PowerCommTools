qt_add_executable(applicationnavigationtest tstapplicationnavigation.cpp)
target_link_libraries(applicationnavigationtest PRIVATE
    powercommtools_applicationlogging
    powercommtools_language
    powercommtools_theme
    powercommtools_iec104client powercommtools_network powercommtools_fileanalysis
    powercommtools_iec104server powercommtools_iec61850client powercommtools_iec61850server
    powercommtools_communicationlog
    powercommtools_modbus
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    powercommtools_appsupportqmlplugin
    powercommtools_iec104qmlplugin
    powercommtools_iec61850qmlplugin
    powercommtools_modbusqmlplugin
    powercommtools_qmlplugin
    powercommtools_fileanalysisqmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
add_test(NAME applicationnavigation COMMAND applicationnavigationtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/applicationnavigation-test.txt,txt)
add_test(NAME fileanalysisnavigation COMMAND applicationnavigationtest
    assemblesPagesAndRoutesHomeLinks
    -o ${CMAKE_CURRENT_BINARY_DIR}/fileanalysis-navigation-test.txt,txt)
set_tests_properties(fileanalysisnavigation PROPERTIES TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME iec104diagnosticworkflow COMMAND applicationnavigationtest
    protocolStartupModeSelector assemblesPagesAndRoutesHomeLinks
    iec104EngineeringGuide iec104DiagnosticEvidenceSources
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-diagnostic-workflow-test.txt,txt)
set_tests_properties(applicationnavigation PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
set_tests_properties(iec104diagnosticworkflow PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_tests_properties(fileanalysisnavigation PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    set_property(TEST applicationnavigation APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(applicationnavigation PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    set_property(TEST iec104diagnosticworkflow APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104diagnosticworkflow PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
