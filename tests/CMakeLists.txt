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
        QT_RESOURCE_ALIAS qml/pages/network/${_network_page}.qml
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
