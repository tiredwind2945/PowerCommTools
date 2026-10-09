qt_add_executable(iec61850servercontrollertest
    tstiec61850servercontroller.cpp
)
target_include_directories(iec61850servercontrollertest PRIVATE
    ../../src/modules/iec61850/server
)
target_link_libraries(iec61850servercontrollertest PRIVATE
    powercommtools_iec61850server
    PowerComm::Data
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
    ../../src/modules/iec61850/client
    ../../src/services/communicationlog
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
set_tests_properties(iec61850clientcontroller PROPERTIES TIMEOUT 60)
if(WIN32)
    set_tests_properties(iec61850clientcontroller PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()


qt_add_executable(iec61850clientpagetest tstiec61850clientpage.cpp)
target_link_libraries(iec61850clientpagetest PRIVATE
    powercommtools_iec61850client
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_iec61850qmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME iec61850clientpage COMMAND iec61850clientpagetest)
set_tests_properties(iec61850clientpage PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(iec61850clientpage PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
