include(../../src/services/communicationlog/sources.cmake)

qt_add_executable(communicationlogtest
    tstcommunicationlog.cpp
)

set_source_files_properties(../../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon Panel)
    set_source_files_properties(../../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()
qt_add_qml_module(communicationlogtest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/communicationlogqml/PowerCommTools
    QML_FILES
        ../../src/qml/components/AppCheckBox.qml
        ../../src/qml/components/AppComboBox.qml
        ../../src/qml/components/AppSwitch.qml
        ../../src/qml/components/AppTextField.qml
        ../../src/qml/components/AppToolButton.qml
        ../../src/qml/components/AppScrollBar.qml
        ../../src/qml/components/AppMenu.qml
        ../../src/qml/components/AppMenuItem.qml
        ../../src/qml/components/AppDialog.qml
        ../../src/qml/components/AppButton.qml
        ../../src/qml/components/AppIcon.qml
        ${powercommtools_communicationlog_qml_files}
        ../../src/qml/components/ModernIcon.qml
        ../../src/qml/components/Panel.qml
        ../../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
)

target_include_directories(communicationlogtest PRIVATE
    ../../src/services/communicationlog
)

target_link_libraries(communicationlogtest PRIVATE
    powercommtools_communicationlog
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

