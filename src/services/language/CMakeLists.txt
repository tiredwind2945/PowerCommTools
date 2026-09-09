find_package(Qt6 6.10 REQUIRED COMPONENTS LinguistTools)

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
    "${CMAKE_CURRENT_LIST_DIR}/../../qml/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec104/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec104/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec104/*.h"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/Iec61850Page.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/Iec61850ClientPage.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/Iec61850IedTree.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/Iec61850Workspace.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/Iec61850NetworkConfigDialog.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850servercontroller.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850servermodels.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850clientcontroller.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850clientmodels.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850networkmodels.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/iec61850/iec61850networkhelper.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/fileanalysis/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/fileanalysis/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../modules/fileanalysis/*.h"
    "${CMAKE_CURRENT_LIST_DIR}/../communicationlog/*.qml"
    "${CMAKE_CURRENT_LIST_DIR}/../communicationlog/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../communicationlog/*.h")
qt_add_lupdate(SOURCE_TARGETS powercommtools_language
    SOURCES ${_translation_sources} ${CMAKE_CURRENT_LIST_DIR}/SettingsPage.qml
    TS_FILES ${_catalogs}
    OPTIONS -no-obsolete
    LUPDATE_TARGET powercommtools_translations_update)
