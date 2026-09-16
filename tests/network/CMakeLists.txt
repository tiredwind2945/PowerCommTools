include(../../src/modules/network/sources.cmake)

qt_add_executable(networkdiagnostichelperstest
    tstnetworkdiagnostichelpers.cpp
)

qt_add_qml_module(networkdiagnostichelperstest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES
        ${powercommtools_network_qml_files}
    SOURCES
        ${powercommtools_network_qml_types}
)

target_include_directories(networkdiagnostichelperstest PRIVATE
    ../../src/modules/network
)

target_link_libraries(networkdiagnostichelperstest PRIVATE
    powercommtools_network
    powercommtools_controlsqmlplugin
    Qt6::Concurrent
    Qt6::Core
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)

if(WIN32)
    target_link_libraries(networkdiagnostichelperstest PRIVATE iphlpapi)
endif()

add_test(NAME networkdiagnostichelpers COMMAND networkdiagnostichelperstest -o ${CMAKE_CURRENT_BINARY_DIR}/networkdiagnostics-test.txt,txt)
set_tests_properties(networkdiagnostichelpers PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

if(WIN32)
    set_tests_properties(networkdiagnostichelpers PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

