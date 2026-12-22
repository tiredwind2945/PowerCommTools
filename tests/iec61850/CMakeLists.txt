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

qt_add_executable(iec61850serverreportintegrationtest
    tstiec61850serverreportintegration.cpp)
target_include_directories(iec61850serverreportintegrationtest PRIVATE
    ../../src/modules/iec61850/server
    ../../src/modules/iec61850/client)
target_link_libraries(iec61850serverreportintegrationtest PRIVATE
    powercommtools_iec61850server
    powercommtools_iec61850client
    PowerComm::IEC61850Client
    PowerComm::IEC61850Server
    Qt6::Core Qt6::Network Qt6::Test)
add_test(NAME iec61850serverreportintegration COMMAND iec61850serverreportintegrationtest)
set_tests_properties(iec61850serverreportintegration PROPERTIES TIMEOUT 45)
if(WIN32)
    set_tests_properties(iec61850serverreportintegration PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(iec61850standalonefiletest tstiec61850standalonefile.cpp)
set_source_files_properties(../../src/app/powercomm61850/Main.qml
    PROPERTIES QT_RESOURCE_ALIAS Main.qml)
qt_add_qml_module(iec61850standalonefiletest
    URI PowerComm61850
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm61850
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec61850qml
        TARGET powercommtools_fileanalysisqml
    QML_FILES ../../src/app/powercomm61850/Main.qml)
target_link_libraries(iec61850standalonefiletest PRIVATE
    powercommtools_iec61850client powercommtools_iec61850server
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    powercommtools_appsupportqmlplugin powercommtools_iec61850qmlplugin
    powercommtools_fileanalysisqmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Test)
add_test(NAME iec61850standalonefile COMMAND iec61850standalonefiletest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec61850-standalone-file-test.txt,txt)
set_tests_properties(iec61850standalonefile PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_property(TEST iec61850standalonefile APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec61850standalonefile PROPERTIES ENVIRONMENT_MODIFICATION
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
# 该用例集包含多轮 512 点顺序读取，Debug 下实测 37–62 s：60 s 上限会随机器负载误判超时。
set_tests_properties(iec61850clientcontroller PROPERTIES TIMEOUT 180)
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

# 报告成员映射是纯函数：不连网、不开 QML，只验证 SCL 对齐规则。
qt_add_executable(iec61850reportmappingtest tstiec61850reportmapping.cpp)
target_link_libraries(iec61850reportmappingtest PRIVATE
    powercommtools_iec61850common
    PowerComm::Data
    PowerComm::IEC61850Client
    Qt6::Core
    Qt6::Test)
add_test(NAME iec61850reportmapping COMMAND iec61850reportmappingtest)
set_tests_properties(iec61850reportmapping PROPERTIES TIMEOUT 30)
if(WIN32)
    set_tests_properties(iec61850reportmapping PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
