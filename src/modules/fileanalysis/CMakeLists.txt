include(sources.cmake)

add_library(powercommtools_fileanalysis STATIC ${powercommtools_fileanalysis_sources})
target_include_directories(powercommtools_fileanalysis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_fileanalysis
    PUBLIC PowerComm::Data Qt6::Core Qt6::Quick
    PRIVATE Qt6::Concurrent Qt6::Gui Qt6::Svg
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_fileanalysis)
