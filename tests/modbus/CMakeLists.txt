qt_add_executable(modbusrtucontrollertest
    tstmodbusrtucontroller.cpp
)
target_include_directories(modbusrtucontrollertest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbusrtucontrollertest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    PowerComm::Modbus
    Qt6::Core
    Qt6::Test
)
add_test(NAME modbusrtucontroller COMMAND modbusrtucontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-rtu-controller-test.txt,txt)
set_tests_properties(modbusrtucontroller PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(modbusrtucontroller PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(modbusrtupageqmltest
    tstmodbusrtupage.cpp
)
target_include_directories(modbusrtupageqmltest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbusrtupageqmltest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    powercommtools_modbusqmlplugin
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

qt_add_executable(modbustcpcontrollertest
    tstmodbustcpcontroller.cpp
)
target_include_directories(modbustcpcontrollertest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbustcpcontrollertest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    Qt6::Core
    Qt6::Network
    Qt6::Test
)
add_test(NAME modbustcpcontroller COMMAND modbustcpcontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-tcp-controller-test.txt,txt)
set_tests_properties(modbustcpcontroller PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(modbustcpcontroller PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(modbustcppageqmltest
    tstmodbustcppage.cpp
)
target_include_directories(modbustcppageqmltest PRIVATE
    ../../src/modules/modbus
    ../../src/services/communicationlog
)
target_link_libraries(modbustcppageqmltest PRIVATE
    powercommtools_modbus
    powercommtools_communicationlog
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    powercommtools_modbusqmlplugin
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


qt_add_executable(modbustcpsimulatortest tstmodbustcpsimulator.cpp)
target_link_libraries(modbustcpsimulatortest PRIVATE
    powercommtools_modbus
    Qt6::Network
    Qt6::Test
)
add_test(NAME modbustcpsimulator COMMAND modbustcpsimulatortest
    -o ${CMAKE_CURRENT_BINARY_DIR}/modbus-tcp-simulator-test.txt,txt)
set_tests_properties(modbustcpsimulator PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(modbustcpsimulator PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
