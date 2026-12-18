add_library(powercommtools_settings STATIC
    settings/settingsservice.cpp
    settings/settingsservice.h
)
target_include_directories(powercommtools_settings PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/settings
)
target_link_libraries(powercommtools_settings PUBLIC Qt6::Core)

add_subdirectory(communicationlog)
add_subdirectory(documentation)
add_subdirectory(language)
add_subdirectory(theme)

include(settings/sources.cmake)
include(language/sources.cmake)
include(communicationlog/sources.cmake)
include(theme/sources.cmake)

qt_add_qml_module(powercommtools_servicesqml
    STATIC
    URI PowerComm.Services
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/Services
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS TARGET powercommtools_controlsqml
    QML_FILES
        ${powercommtools_settings_qml_files}
        ${powercommtools_communicationlog_qml_files}
    SOURCES
        ${powercommtools_language_qml_types}
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_theme_qml_types}
)

target_link_libraries(powercommtools_servicesqml PRIVATE
    powercommtools_language
    powercommtools_communicationlog
    powercommtools_theme
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
