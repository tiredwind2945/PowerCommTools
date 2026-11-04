include(sources.cmake)

add_library(powercommtools_iec104client STATIC ${powercommtools_iec104client_sources})
target_include_directories(powercommtools_iec104client PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec104client
    PUBLIC powercommtools_iec104pointtable powercommtools_iec104shared PowerComm::IEC104 Qt6::Core powercommtools_communicationlog
    PRIVATE powercommtools_settings Qt6::Gui Qt6::Concurrent
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_iec104client)
