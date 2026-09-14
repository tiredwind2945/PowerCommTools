include(../../src/modules/modbus/sources.cmake)
include(../../src/services/communicationlog/sources.cmake)
include(../../src/qml/sources.cmake)

qt_add_executable(modbusrtuprototypecontrollertest
    tstmodbusrtuprototypecontroller.cpp
)
target_include_directories(modbusrtuprototypecontrollertest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbusrtuprototypecontrollertest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    PowerComm::Modbus
    Qt6::Core
    Qt6::Test
)
add_test(NAME modbusrtuprototypecontroller COMMAND modbusrtuprototypecontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-rtu-prototype-controller-test.txt,txt)
set_tests_properties(modbusrtuprototypecontroller PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(modbusrtuprototypecontroller PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(modbusrtupageqmltest
    tstmodbusrtupage.cpp
)
qt_add_qml_module(modbusrtupageqmltest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/modbusrtuqml/PowerCommTools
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
        ../../src/qml/components/Panel.qml
        ${powercommtools_communicationlog_qml_files}
        ../../src/modules/modbus/ModbusRtuPage.qml
        ../../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_modbus_qml_types}
)
target_include_directories(modbusrtupageqmltest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbusrtupageqmltest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)
add_test(NAME modbusrtupageqml COMMAND modbusrtupageqmltest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-rtu-page-test.txt,txt)
set_tests_properties(modbusrtupageqml PROPERTIES
    TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_property(TEST modbusrtupageqml APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(modbusrtupageqml PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(modbustcpprototypecontrollertest
    tstmodbustcpprototypecontroller.cpp
)
target_include_directories(modbustcpprototypecontrollertest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbustcpprototypecontrollertest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    Qt6::Core
    Qt6::Test
)
add_test(NAME modbustcpprototypecontroller COMMAND modbustcpprototypecontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-tcp-prototype-controller-test.txt,txt)
set_tests_properties(modbustcpprototypecontroller PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(modbustcpprototypecontroller PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(modbustcppageqmltest
    tstmodbustcppage.cpp
)
qt_add_qml_module(modbustcppageqmltest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/modbustcpqml/PowerCommTools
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
        ../../src/qml/components/Panel.qml
        ${powercommtools_communicationlog_qml_files}
        ../../src/modules/modbus/ModbusTcpPage.qml
        ../../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_modbus_qml_types}
)
target_include_directories(modbustcppageqmltest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbustcppageqmltest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)
add_test(NAME modbustcppageqml COMMAND modbustcppageqmltest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-tcp-page-test.txt,txt)
set_tests_properties(modbustcppageqml PROPERTIES
    TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_property(TEST modbustcppageqml APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(modbustcppageqml PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

