include(../../src/modules/iec104/pointtable/sources.cmake)
include(../../src/modules/iec104/client/sources.cmake)
include(../../src/services/communicationlog/sources.cmake)

qt_add_executable(iec104clienttest
    tstiec104clientcontroller.cpp
)

set_source_files_properties(../../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon FormField PageHeader Panel TableFilterHeader)
    set_source_files_properties(../../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()

qt_add_qml_module(iec104clienttest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/iec104qml/PowerCommTools
    QML_FILES
        ${powercommtools_communicationlog_qml_files}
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
        ../../src/qml/components/FormField.qml
        ../../src/qml/components/PageHeader.qml
        ../../src/qml/components/Panel.qml
        ../../src/qml/components/TableFilterHeader.qml
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104client_qml_files}
        ../../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_iec104client_qml_types}
)

target_include_directories(iec104clienttest PRIVATE
    ../../src/modules/iec104/client
)

target_link_libraries(iec104clienttest PRIVATE
    powercommtools_iec104client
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
    TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

if(WIN32)
    set_tests_properties(iec104clientcontroller PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

qt_add_executable(iec104pointimporttest tstiec104pointimport.cpp)
target_link_libraries(iec104pointimporttest PRIVATE powercommtools_iec104client
    powercommtools_iec104server QXlsx::QXlsx Qt6::Test)
add_test(NAME iec104pointimport COMMAND iec104pointimporttest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-point-import-test.txt,txt)
set_tests_properties(iec104pointimport PROPERTIES TIMEOUT 40
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

