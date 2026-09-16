qt_add_executable(communicationlogtest
    tstcommunicationlog.cpp
)

target_include_directories(communicationlogtest PRIVATE
    ../../src/services/communicationlog
)

target_link_libraries(communicationlogtest PRIVATE
    powercommtools_communicationlog
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)

add_test(NAME communicationlog COMMAND communicationlogtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlog-test.txt,txt)
set_tests_properties(communicationlog PROPERTIES
    TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

if(WIN32)
    set_tests_properties(communicationlog PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

