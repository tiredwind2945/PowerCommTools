find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

include(../src/modules/iec104/client/sources.cmake)
include(../src/modules/network/sources.cmake)
include(../src/datatools/fileanalysis/sources.cmake)
include(../src/services/communicationlog/sources.cmake)

qt_add_executable(communicationlogtest
    tstcommunicationlog.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppButton AppIcon ModernIcon Panel)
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
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/services/communicationlog/CommunicationLogPanel.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/Panel.qml
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_communicationlog_sources}
)

target_include_directories(communicationlogtest PRIVATE
    ../src/services/communicationlog
)

target_link_libraries(communicationlogtest PRIVATE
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

qt_add_executable(networkdiagnostichelperstest
    tstnetworkdiagnostichelpers.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
foreach(_component AppButton AppIcon ModernIcon PageHeader Panel)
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
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ${powercommtools_network_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ../src/services/settingsservice.cpp
        ../src/services/settingsservice.h
        ${powercommtools_network_sources}
)

target_include_directories(networkdiagnostichelperstest PRIVATE
    ../src/modules/network
)

target_link_libraries(networkdiagnostichelperstest PRIVATE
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
foreach(_component AppButton AppIcon ModernIcon PageHeader Panel SectionTabs)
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
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ../src/qml/components/SectionTabs.qml
        ${powercommtools_fileanalysis_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_fileanalysis_sources}
)

target_include_directories(scdviewercontrollertest PRIVATE
    ../src/datatools/fileanalysis
)

target_link_libraries(scdviewercontrollertest PRIVATE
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
foreach(_component AppButton AppIcon ModernIcon FormField PageHeader Panel)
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
        ../src/qml/components/AppButton.qml
        ../src/qml/components/AppIcon.qml
        ../src/qml/components/ModernIcon.qml
        ../src/qml/components/FormField.qml
        ../src/qml/components/PageHeader.qml
        ../src/qml/components/Panel.qml
        ${powercommtools_iec104client_qml_files}
        ../src/qml/theme/Theme.qml
    SOURCES
        ${powercommtools_iec104client_sources}
        ../src/services/settingsservice.cpp
        ../src/services/settingsservice.h
)

target_include_directories(iec104clienttest PRIVATE
    ../src/modules/iec104/client
)

target_link_libraries(iec104clienttest PRIVATE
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
