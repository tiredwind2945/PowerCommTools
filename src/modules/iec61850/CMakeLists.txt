include(sources.cmake)

add_library(powercommtools_iec61850common STATIC
    ${powercommtools_iec61850_common_sources})

target_include_directories(powercommtools_iec61850common
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common
)

target_link_libraries(powercommtools_iec61850common
    PUBLIC
        PowerComm::Data
        # 点表保存装置侧品质（q）与时标（t），类型定义在 Core 的 61850 公共头文件中。
        PowerComm::IEC61850Client
        Qt6::Core
)

add_library(powercommtools_iec61850client STATIC
    ${powercommtools_iec61850_client_sources})

target_include_directories(powercommtools_iec61850client
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/client
)

target_link_libraries(powercommtools_iec61850client
    PUBLIC
        powercommtools_iec61850common
        PowerComm::IEC61850Client
        powercommtools_communicationlog
        Qt6::Core
    PRIVATE
        powercommtools_settings
        Qt6::Concurrent
        # 复制对象引用到剪贴板需要 QtGui（QClipboard）。
        Qt6::Gui
        Qt6::Network
)

add_library(powercommtools_iec61850server STATIC
    ${powercommtools_iec61850_server_sources})

target_include_directories(powercommtools_iec61850server
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/server
)

target_link_libraries(powercommtools_iec61850server
    PUBLIC
        powercommtools_iec61850common
        PowerComm::IEC61850Server
        powercommtools_communicationlog
        Qt6::Core
    PRIVATE
        powercommtools_settings
        Qt6::Concurrent
        Qt6::Network
)

if(WIN32)
    target_link_libraries(powercommtools_iec61850server PRIVATE iphlpapi shell32 ws2_32)
endif()

qt_extract_metatypes(powercommtools_iec61850client)
qt_extract_metatypes(powercommtools_iec61850server)

qt_add_qml_module(powercommtools_iec61850qml
    STATIC
    URI PowerComm.IEC61850
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/IEC61850
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS
        TARGET powercommtools_controlsqml
        TARGET powercommtools_servicesqml
    QML_FILES ${powercommtools_iec61850_qml_files}
    SOURCES ${powercommtools_iec61850_qml_types}
)

target_link_libraries(powercommtools_iec61850qml PRIVATE
    powercommtools_iec61850client
    powercommtools_iec61850server
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
