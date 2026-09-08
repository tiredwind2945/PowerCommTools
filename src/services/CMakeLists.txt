add_library(powercommtools_settings STATIC settingsservice.cpp settingsservice.h)
target_include_directories(powercommtools_settings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_settings PUBLIC Qt6::Core)

add_subdirectory(communicationlog)
add_subdirectory(language)
