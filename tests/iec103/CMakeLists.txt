qt_add_executable(iec103pageqmltest tstiec103page.cpp)
target_link_libraries(iec103pageqmltest PRIVATE
    powercommtools_iec103
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin powercommtools_iec103qmlplugin
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
add_test(NAME iec103pageqml COMMAND iec103pageqmltest)
set_tests_properties(iec103pageqml PROPERTIES
    TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_tests_properties(iec103pageqml PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::SerialPort>"
    )
endif()

qt_add_executable(iec103mappingtest tstiec103mapping.cpp)
target_link_libraries(iec103mappingtest PRIVATE powercommtools_iec103 Qt6::Test)
add_test(NAME iec103mapping COMMAND iec103mappingtest)
set_tests_properties(iec103mapping PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(iec103mapping PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
