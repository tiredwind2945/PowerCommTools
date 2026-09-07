include(sources.cmake)

add_library(powercommtools_network STATIC ${powercommtools_network_sources})
target_include_directories(powercommtools_network PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_network
    PUBLIC Qt6::Core Qt6::Network
    PRIVATE powercommtools_settings Qt6::Concurrent Qt6::Gui
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_network)

if(WIN32)
    target_link_libraries(powercommtools_network PRIVATE iphlpapi)
endif()
