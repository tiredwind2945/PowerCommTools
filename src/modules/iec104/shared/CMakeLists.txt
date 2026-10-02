include(sources.cmake)
add_library(powercommtools_iec104shared STATIC ${powercommtools_iec104shared_sources})
target_include_directories(powercommtools_iec104shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec104shared
    PUBLIC powercommtools_communicationlog Qt6::Core Qt6::Gui Qt6::Network
    PRIVATE powercommtools_settings PowerComm::IEC104
)
