include(../../src/modules/network/sources.cmake)

qt_add_executable(networkdiagnostichelperstest
    tstnetworkdiagnostichelpers.cpp
)

set_source_files_properties(../../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon PageHeader Panel)
    set_source_files_properties(../../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()

qt_add_qml_module(networkdiagnostichelperstest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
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
        ../../src/qml/components/ModernIcon.qml
        ../../src/qml/components/PageHeader.qml
        ../../src/qml/components/Panel.qml
        ${powercommtools_network_qml_files}
        ../../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_network_qml_types}
)

target_include_directories(networkdiagnostichelperstest PRIVATE
    ../../src/modules/network
)

target_link_libraries(networkdiagnostichelperstest PRIVATE
    powercommtools_network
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

