include(sources.cmake)
add_library(powercommtools_iec104server STATIC ${powercommtools_iec104server_sources})
target_include_directories(powercommtools_iec104server PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec104server
    PUBLIC powercommtools_iec104pointtable powercommtools_iec104shared PowerComm::IEC104 powercommtools_communicationlog Qt6::Core Qt6::Gui
    PRIVATE powercommtools_settings Qt6::Concurrent
)
qt_extract_metatypes(powercommtools_iec104server)
