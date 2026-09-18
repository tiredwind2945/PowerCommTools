include(sources.cmake)

add_library(powercommtools_communicationlog STATIC ${powercommtools_communicationlog_sources})
target_include_directories(powercommtools_communicationlog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_communicationlog
    PUBLIC Qt6::Core
    PRIVATE Qt6::Gui Qt6::Concurrent
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_communicationlog)
