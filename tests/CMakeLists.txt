find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

qt_add_executable(networkdiagnostichelperstest
    tstnetworkdiagnostichelpers.cpp
)

set_source_files_properties(../src/qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
    QT_RESOURCE_ALIAS qml/theme/Theme.qml
)
set_source_files_properties(../src/qml/pages/NetworkToolsPage.qml PROPERTIES
    QT_RESOURCE_ALIAS qml/pages/NetworkToolsPage.qml
)
foreach(_network_page NetworkAdapterCard NetworkAdapterDetailCard NetworkEventLogCard NetworkInfoPage NetworkOverviewCard RouteTableCard)
    set_source_files_properties(../src/qml/pages/network/${_network_page}.qml PROPERTIES
        QT_RESOURCE_ALIAS qml/pages/${_network_page}.qml
    )
endforeach()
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
        ../src/qml/pages/NetworkToolsPage.qml
        ../src/qml/pages/network/NetworkAdapterCard.qml
        ../src/qml/pages/network/NetworkAdapterDetailCard.qml
        ../src/qml/pages/network/NetworkEventLogCard.qml
        ../src/qml/pages/network/NetworkInfoPage.qml
        ../src/qml/pages/network/NetworkOverviewCard.qml
        ../src/qml/pages/network/RouteTableCard.qml
        ../src/qml/theme/Theme.qml
    SOURCES
        ../src/utilities/network/networkdiagnosticscontroller.cpp
        ../src/utilities/network/networkdiagnosticscontroller.h
        ../src/utilities/network/networkprobeadapter.cpp
        ../src/utilities/network/networkprobeadapter.h
        ../src/utilities/network/detectionresultmodel.cpp
        ../src/utilities/network/detectionresultmodel.h
        ../src/services/settingsservice.cpp
        ../src/services/settingsservice.h
        ../src/utilities/network/networkdiagnostichelpers.cpp
        ../src/utilities/network/networkdiagnostichelpers.h
        ../src/utilities/network/networkinfocontroller.cpp
        ../src/utilities/network/networkinfocontroller.h
        ../src/utilities/network/networkinfomodels.cpp
        ../src/utilities/network/networkinfomodels.h
        ../src/utilities/network/networkinfoprovider.cpp
        ../src/utilities/network/networkinfoprovider.h
        ../src/utilities/network/networktoolcontroller.cpp
        ../src/utilities/network/networktoolcontroller.h
)

target_include_directories(networkdiagnostichelperstest PRIVATE
    ../src/utilities/network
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
set_source_files_properties(../src/qml/pages/Iec104Page.qml PROPERTIES
    QT_RESOURCE_ALIAS qml/pages/Iec104Page.qml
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
        ../src/qml/pages/Iec104Page.qml
        ../src/qml/theme/Theme.qml
    SOURCES
        ../src/modules/iec104/client/iec104clientcontroller.cpp
        ../src/modules/iec104/client/iec104clientcontroller.h
        ../src/modules/iec104/client/iec104datamodel.cpp
        ../src/modules/iec104/client/iec104datamodel.h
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
