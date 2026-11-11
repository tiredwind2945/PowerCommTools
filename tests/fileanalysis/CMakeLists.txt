qt_add_executable(scdviewercontrollertest
    tstscdviewercontroller.cpp
)
target_compile_definitions(scdviewercontrollertest PRIVATE
    POWERCOMMTOOLS_TEST_ARTIFACT_DIR="${CMAKE_CURRENT_BINARY_DIR}/visualqa")

target_include_directories(scdviewercontrollertest PRIVATE
    ../../src/modules/fileanalysis
)

target_link_libraries(scdviewercontrollertest PRIVATE
    powercommtools_fileanalysis
    powercommtools_fileanalysisqmlplugin
    powercommtools_controlsqmlplugin
    PowerComm::Data
    QXlsx::QXlsx
    Qt6::Concurrent
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
    Qt6::Xml
)

add_test(NAME scdviewercontroller COMMAND scdviewercontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/scd-viewer-test.txt,txt)
set_tests_properties(scdviewercontroller PROPERTIES
    TIMEOUT 90
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

if(WIN32)
    set_property(TEST scdviewercontroller APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(scdviewercontroller PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

