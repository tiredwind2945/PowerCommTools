find_package(Qt6 6.10 REQUIRED COMPONENTS LinguistTools)
include(sources.cmake)

add_library(powercommtools_language STATIC languageservice.cpp languageservice.h)
target_include_directories(powercommtools_language PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_language PUBLIC powercommtools_settings Qt6::Core)
qt_extract_metatypes(powercommtools_language)

set(_catalogs
    ${CMAKE_CURRENT_LIST_DIR}/../../resources/translations/powercommtoolsen.ts
    ${CMAKE_CURRENT_LIST_DIR}/../../resources/translations/powercommtoolszhcn.ts)
qt_add_lrelease(powercommtools_language TS_FILES ${_catalogs}
    QM_FILES_OUTPUT_VARIABLE _qm_files)
qt_add_resources(powercommtools_language powercommtoolstranslations
    PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${_qm_files})

# Explicitly invoked by maintainers; normal builds never rewrite source catalogs.
# lupdate's CMake project format requires files, not directory entries.
file(GLOB_RECURSE _translation_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/../../app/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../app/*.h"
    "${CMAKE_CURRENT_LIST_DIR}/../../app/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../qml/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/*.h"
    "${CMAKE_CURRENT_LIST_DIR}/../*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../*.h")
qt_add_lupdate(SOURCE_TARGETS powercommtools_language
    SOURCES ${_translation_sources} ${CMAKE_CURRENT_LIST_DIR}/../settings/SettingsPage.qml
    TS_FILES ${_catalogs}
    OPTIONS -no-obsolete
    LUPDATE_TARGET powercommtools_translations_update)
