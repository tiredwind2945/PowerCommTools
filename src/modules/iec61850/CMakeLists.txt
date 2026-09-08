include(sources.cmake)

add_library(powercommtools_iec61850server STATIC
    ${powercommtools_iec61850_sources})

target_include_directories(powercommtools_iec61850server
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(powercommtools_iec61850server
    PUBLIC
        PowerComm::Data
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

qt_extract_metatypes(powercommtools_iec61850server)
