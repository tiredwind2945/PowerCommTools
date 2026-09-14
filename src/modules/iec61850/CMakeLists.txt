include(sources.cmake)

add_library(powercommtools_iec61850common STATIC
    ${powercommtools_iec61850_common_sources})

target_include_directories(powercommtools_iec61850common
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common
)

target_link_libraries(powercommtools_iec61850common
    PUBLIC
        PowerComm::Data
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
        Qt6::Concurrent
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
        PowerComm::IEC61850Client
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
