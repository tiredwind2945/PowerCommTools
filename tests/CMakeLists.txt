include(../src/modules/iec104/pointtable/sources.cmake)
find_package(Qt6 6.10 REQUIRED COMPONENTS Test)

include(../src/modules/iec104/client/sources.cmake)
include(../src/modules/iec104/server/sources.cmake)
include(../src/modules/iec61850/sources.cmake)
include(../src/modules/iec104/sources.cmake)
include(../src/modules/network/sources.cmake)
include(../src/modules/fileanalysis/sources.cmake)
include(../src/services/communicationlog/sources.cmake)

qt_add_executable(communicationlogtest
    tstcommunicationlog.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon Panel)
    set_source_files_properties(../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()
set_source_files_properties(
    ../src/services/communicationlog/CommunicationLogPanel.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/CommunicationLogPanel.qml
)

qt_add_qml_module(communicationlogtest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/communicationlogqml/PowerCommTools
    QML_FILES
        ../src/qml/components/AppCheckBox.qml
        ../src/qml/components/AppComboBox.qml
        ../src/qml/components/AppSwitch.qml
        ../src/qml/components/AppTextField.qml
        ../src/qml/components/AppToolButton.qml
        ../src/qml/components/AppScrollBar.qml
        ../src/qml/components/AppMenu.qml
        ../src/qml/components/AppMenuItem.qml
        ../src/qml/components/AppDialog.qml
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/services/communicationlog/CommunicationLogPanel.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/Panel.qml
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
)

target_include_directories(communicationlogtest PRIVATE
    ../src/services/communicationlog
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

qt_add_executable(iec61850servercontrollertest
    tstiec61850servercontroller.cpp
)
target_include_directories(iec61850servercontrollertest PRIVATE
    ../src/modules/iec61850
)
target_link_libraries(iec61850servercontrollertest PRIVATE
    powercommtools_iec61850server
    PowerComm::Data
    PowerComm::IEC61850Client
    PowerComm::IEC61850Server
    Qt6::Core
    Qt6::Network
    Qt6::Test
)
add_test(NAME iec61850servercontroller COMMAND iec61850servercontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec61850-server-controller-test.txt,txt)
set_tests_properties(iec61850servercontroller PROPERTIES TIMEOUT 30)
if(WIN32)
    set_tests_properties(iec61850servercontroller PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(iec61850clientcontrollertest
    tstiec61850clientcontroller.cpp
)
target_include_directories(iec61850clientcontrollertest PRIVATE
    ../src/modules/iec61850
    ../src/services/communicationlog
)
target_link_libraries(iec61850clientcontrollertest PRIVATE
    powercommtools_iec61850client
    PowerComm::Data
    PowerComm::IEC61850Client
    Qt6::Core
    Qt6::Network
    Qt6::Test
)
add_test(NAME iec61850clientcontroller COMMAND iec61850clientcontrollertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec61850-client-controller-test.txt,txt)
set_tests_properties(iec61850clientcontroller PROPERTIES TIMEOUT 30)
if(WIN32)
    set_tests_properties(iec61850clientcontroller PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(networkdiagnostichelperstest
    tstnetworkdiagnostichelpers.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon PageHeader Panel)
    set_source_files_properties(../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()

qt_add_qml_module(networkdiagnostichelperstest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES
        ../src/qml/components/AppCheckBox.qml
        ../src/qml/components/AppComboBox.qml
        ../src/qml/components/AppSwitch.qml
        ../src/qml/components/AppTextField.qml
        ../src/qml/components/AppToolButton.qml
        ../src/qml/components/AppScrollBar.qml
        ../src/qml/components/AppMenu.qml
        ../src/qml/components/AppMenuItem.qml
        ../src/qml/components/AppDialog.qml
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ${powercommtools_network_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_network_qml_types}
)

target_include_directories(networkdiagnostichelperstest PRIVATE
    ../src/modules/network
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

qt_add_executable(scdviewercontrollertest
    tstscdviewercontroller.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon PageHeader Panel SectionTabs)
    set_source_files_properties(../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()

qt_add_qml_module(scdviewercontrollertest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/scdqml/PowerCommTools
    QML_FILES
        ../src/qml/components/AppCheckBox.qml
        ../src/qml/components/AppComboBox.qml
        ../src/qml/components/AppSwitch.qml
        ../src/qml/components/AppTextField.qml
        ../src/qml/components/AppToolButton.qml
        ../src/qml/components/AppScrollBar.qml
        ../src/qml/components/AppMenu.qml
        ../src/qml/components/AppMenuItem.qml
        ../src/qml/components/AppDialog.qml
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ../src/qml/components/SectionTabs.qml
        ${powercommtools_fileanalysis_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_fileanalysis_qml_types}
)

target_include_directories(scdviewercontrollertest PRIVATE
    ../src/modules/fileanalysis
)

target_link_libraries(scdviewercontrollertest PRIVATE
    powercommtools_fileanalysis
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
    TIMEOUT 20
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

qt_add_executable(iec104clienttest
    tstiec104clientcontroller.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon FormField PageHeader Panel TableFilterHeader)
    set_source_files_properties(../src/qml/components/${_component}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/components/${_component}.qml
    )
endforeach()

qt_add_qml_module(iec104clienttest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/iec104qml/PowerCommTools
    QML_FILES
        ../src/services/communicationlog/CommunicationLogPanel.qml
        ../src/qml/components/AppCheckBox.qml
        ../src/qml/components/AppComboBox.qml
        ../src/qml/components/AppSwitch.qml
        ../src/qml/components/AppTextField.qml
        ../src/qml/components/AppToolButton.qml
        ../src/qml/components/AppScrollBar.qml
        ../src/qml/components/AppMenu.qml
        ../src/qml/components/AppMenuItem.qml
        ../src/qml/components/AppDialog.qml
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/FormField.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ../src/qml/components/TableFilterHeader.qml
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104client_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_iec104client_qml_types}
)

target_include_directories(iec104clienttest PRIVATE
    ../src/modules/iec104/client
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

# Exercise page assembly without constructing Main or starting the application.
include(../src/qml/sources.cmake)
include(../src/modules/iec61850/sources.cmake)
include(../src/modules/modbus/sources.cmake)

qt_add_executable(modbusrtuprototypecontrollertest
    tstmodbusrtuprototypecontroller.cpp
)
target_include_directories(modbusrtuprototypecontrollertest PRIVATE
    ../src/modules/modbus
    ../src/services/communicationlog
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
        ../src/qml/components/AppCheckBox.qml
        ../src/qml/components/AppComboBox.qml
        ../src/qml/components/AppSwitch.qml
        ../src/qml/components/AppTextField.qml
        ../src/qml/components/AppToolButton.qml
        ../src/qml/components/AppScrollBar.qml
        ../src/qml/components/AppMenu.qml
        ../src/qml/components/AppMenuItem.qml
        ../src/qml/components/AppDialog.qml
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/Panel.qml
        ../src/services/communicationlog/CommunicationLogPanel.qml
        ../src/modules/modbus/ModbusRtuPage.qml
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_modbus_qml_types}
)
target_include_directories(modbusrtupageqmltest PRIVATE
    ../src/modules/modbus
    ../src/services/communicationlog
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

qt_add_executable(applicationnavigationtest tstapplicationnavigation.cpp)
qt_add_qml_module(applicationnavigationtest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/navigationqml/PowerCommTools
    QML_FILES
        ${powercommtools_shell_qml_files}
        ${powercommtools_iec104_qml_files}
        ${powercommtools_iec104server_qml_files}
        ../src/services/communicationlog/CommunicationLogPanel.qml
        ${powercommtools_iec61850_qml_files}
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104client_qml_files}
        ${powercommtools_network_qml_files}
        ${powercommtools_fileanalysis_qml_files}
        ${powercommtools_modbus_qml_files}
    SOURCES
        ../src/services/language/languageqmltypes.h
        ${powercommtools_iec104client_qml_types}
        ${powercommtools_iec104server_qml_types}
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_iec61850_qml_types}
        ${powercommtools_network_qml_types}
        ${powercommtools_fileanalysis_qml_types}
        ${powercommtools_modbus_qml_types}
)
target_link_libraries(applicationnavigationtest PRIVATE
    powercommtools_language
    powercommtools_iec104client powercommtools_network powercommtools_fileanalysis
    powercommtools_iec104server powercommtools_iec61850client powercommtools_iec61850server
    powercommtools_communicationlog
    powercommtools_modbus
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
set_source_files_properties(../src/resources/images/homehero.png
    PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)
set_source_files_properties(../src/resources/images/brandmark.png
    PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
qt_add_resources(applicationnavigationtest navigationimages
    PREFIX /qt/qml/PowerCommTools
    FILES ../src/resources/images/homehero.png ../src/resources/images/brandmark.png)
add_test(NAME applicationnavigation COMMAND applicationnavigationtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/applicationnavigation-test.txt,txt)
set_tests_properties(applicationnavigation PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_property(TEST applicationnavigation APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(applicationnavigation PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

include(modbustcptests.cmake)

# Keep the additional host's generated qmldir resource in its own build directory.
add_subdirectory(iec104server)

add_subdirectory(controls)
add_subdirectory(language)

qt_add_executable(iec104pointimporttest tstiec104pointimport.cpp)
target_link_libraries(iec104pointimporttest PRIVATE powercommtools_iec104client
    powercommtools_iec104server QXlsx::QXlsx Qt6::Test)
add_test(NAME iec104pointimport COMMAND iec104pointimporttest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-point-import-test.txt,txt)
set_tests_properties(iec104pointimport PROPERTIES TIMEOUT 40
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
