add_subdirectory(qml)
add_subdirectory(services)
add_subdirectory(modules/iec104)
add_subdirectory(modules/iec61850)
add_subdirectory(modules/network)
add_subdirectory(modules/fileanalysis)
add_subdirectory(modules/modbus)
if(POWERCOMMTOOLS_BUILD_IEC103_APP)
    add_subdirectory(modules/iec103)
endif()

add_library(powercommtools_applicationlogging STATIC
    app/applicationlogging/applicationlogservice.cpp
    app/applicationlogging/applicationlogservice.h
    app/applicationlogging/applicationlogging.cpp
    app/applicationlogging/applicationlogging.h
)
target_include_directories(powercommtools_applicationlogging PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/app/applicationlogging
)
target_link_libraries(powercommtools_applicationlogging PUBLIC
    powercommtools_communicationlog
    PowerComm::Logging
    Qt6::Core
    Qt6::Gui
    Qt6::Concurrent
)

add_library(powercommtools_applicationruntime STATIC
    app/applicationrunner.cpp
    app/applicationrunner.h
    app/workbench/workbenchcontroller.cpp
    app/workbench/workbenchcontroller.h
)
target_include_directories(powercommtools_applicationruntime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)
target_link_libraries(powercommtools_applicationruntime PUBLIC
    powercommtools_applicationlogging
    powercommtools_language
    powercommtools_theme
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::QuickControls2
    Qt6::Network
)
if(WIN32)
    target_link_libraries(powercommtools_applicationruntime PRIVATE shell32 user32)
endif()
target_compile_definitions(powercommtools_applicationruntime PRIVATE
    POWERCOMMTOOLS_VERSION="${PROJECT_VERSION}"
    POWERCOMMTOOLS_HAS_IEC103_APP=$<BOOL:${POWERCOMMTOOLS_BUILD_IEC103_APP}>
)

include(app/sources.cmake)
include(qml/sources.cmake)
include(modules/network/sources.cmake)

set_source_files_properties(resources/icons/app.png
    PROPERTIES QT_RESOURCE_ALIAS icons/app.png)
set_source_files_properties(resources/icons/powercomm104.png
    PROPERTIES QT_RESOURCE_ALIAS icons/powercomm104.png)
set_source_files_properties(resources/icons/powercomm61850.png
    PROPERTIES QT_RESOURCE_ALIAS icons/powercomm61850.png)
set_source_files_properties(resources/icons/powercommmodbus.png
    PROPERTIES QT_RESOURCE_ALIAS icons/powercommmodbus.png)
set_source_files_properties(resources/icons/powercomm103.png
    PROPERTIES QT_RESOURCE_ALIAS icons/powercomm103.png)
set_source_files_properties(resources/images/brandmark.png
    PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
set_source_files_properties(resources/images/homehero.png
    PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)

qt_add_qml_module(powercommtools_appsupportqml
    STATIC
    URI PowerComm.AppSupport
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/AppSupport
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS TARGET powercommtools_controlsqml
    IMPORTS TARGET powercommtools_servicesqml
    QML_FILES ${powercommtools_appsupport_qml_files}
    SOURCES
        app/windowchrome.cpp
        app/windowchrome.h
        ${powercommtools_applicationlogging_qml_types}
    RESOURCES
        resources/icons/app.png
        resources/icons/powercomm104.png
        resources/icons/powercomm61850.png
        resources/icons/powercommmodbus.png
        resources/icons/powercomm103.png
)

target_include_directories(powercommtools_appsupportqml PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)

target_link_libraries(powercommtools_appsupportqml PRIVATE
    powercommtools_applicationlogging
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

if(WIN32)
    target_link_libraries(powercommtools_appsupportqml PRIVATE dwmapi)
elseif(POWERCOMMTOOLS_HAS_XCB)
    target_link_libraries(powercommtools_appsupportqml PRIVATE X11::xcb)
endif()

# Qt's import scanner output can outlive a moved module's directory.
include(${PROJECT_SOURCE_DIR}/cmake/qmlimportscan.cmake)

# Remove the old generated module index, which Qt can mistake for the built-in
# QML module on case-insensitive filesystems after the output directory moves.
set(_legacy_suite_qmldir "${CMAKE_CURRENT_BINARY_DIR}/qml/qmldir")
if(EXISTS "${_legacy_suite_qmldir}")
    file(STRINGS "${_legacy_suite_qmldir}" _legacy_suite_module LIMIT_COUNT 1)
    if(_legacy_suite_module STREQUAL "module PowerCommTools")
        file(REMOVE "${_legacy_suite_qmldir}")
    endif()
endif()
powercommtools_invalidate_legacy_qml_scan(powercommtools "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
foreach(_app IN ITEMS powercomm104 powercomm61850 powercommmodbus powercomm103)
    powercommtools_invalidate_legacy_qml_scan(${_app} "${CMAKE_CURRENT_BINARY_DIR}/app/${_app}" "${CMAKE_CURRENT_BINARY_DIR}")
endforeach()

# Keep generated QML files separate from Linux executables, including binaries
# left at the former output paths by an earlier incremental build.
foreach(_icon IN ITEMS file-browser network-tools)
    set_source_files_properties(resources/icons/${_icon}.png
        PROPERTIES QT_RESOURCE_ALIAS icons/${_icon}.png)
    set_source_files_properties(resources/icons/${_icon}.svg
        PROPERTIES QT_RESOURCE_ALIAS icons/${_icon}.svg)
endforeach()
qt_add_qml_module(powercommtools_qml
    STATIC
    URI PowerCommTools
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qmlmodules/PowerCommTools
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS
        TARGET powercommtools_controlsqml
        TARGET powercommtools_servicesqml
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec104qml
        TARGET powercommtools_iec61850qml
        TARGET powercommtools_modbusqml
        TARGET powercommtools_fileanalysisqml
    QML_FILES
        qml/Main.qml
        qml/WorkbenchWindow.qml
        qml/FileBrowserWindow.qml
        qml/NetworkToolsWindow.qml
        ${powercommtools_application_qml_files}
        ${powercommtools_network_qml_files}
    SOURCES
        ${powercommtools_network_qml_types}
    RESOURCES
        resources/images/brandmark.png
        resources/images/homehero.png
        resources/icons/file-browser.png
        resources/icons/network-tools.png
        resources/icons/file-browser.svg
        resources/icons/network-tools.svg
)

# Keep the former direct resource URL available to existing consumers.
qt_add_resources(powercommtools_qml modules/fileanalysis/fileanalysislegacy.qrc)

target_link_libraries(powercommtools_qml PRIVATE
    powercommtools_network
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

function(powercommtools_configure_gui_target target output_name)
    cmake_parse_arguments(PARSE_ARGV 2 arg "" "WINDOWS_ICON" "QML_PLUGINS")
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/app)
    target_link_libraries(${target} PRIVATE
        powercommtools_applicationruntime
        powercommtools_controlsqmlplugin
        powercommtools_servicesqmlplugin
        powercommtools_appsupportqmlplugin
        ${arg_QML_PLUGINS}
        Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    )
    if(WIN32)
        # Qt's Windows platform plugin loads the named IDI_ICON1 for its window class.
        if(arg_WINDOWS_ICON)
            target_sources(${target} PRIVATE ${arg_WINDOWS_ICON})
        else()
            target_sources(${target} PRIVATE
                ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/app/powercommtools.rc)
        endif()
    endif()
    set_target_properties(${target} PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE TRUE
        OUTPUT_NAME "${output_name}"
        RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin"
    )
endfunction()

if(POWERCOMMTOOLS_BUILD_SUITE)
    qt_add_executable(powercommtools app/main.cpp)
    set(_suite_plugins
        powercommtools_qmlplugin
        powercommtools_iec104qmlplugin
        powercommtools_iec61850qmlplugin
        powercommtools_modbusqmlplugin
        powercommtools_fileanalysisqmlplugin
    )
    target_link_libraries(powercommtools PRIVATE powercommtools_iec61850server)
    powercommtools_configure_gui_target(powercommtools "PowerCommTools" QML_PLUGINS ${_suite_plugins})

    qt_add_executable(powercommfiles app/workbench/utilitymain.cpp)
    target_compile_definitions(powercommfiles PRIVATE POWERCOMMTOOLS_FILE_BROWSER)
    powercommtools_configure_gui_target(powercommfiles "PowerCommFiles"
        WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/app/workbench/filebrowser.rc
        QML_PLUGINS ${_suite_plugins})

    qt_add_executable(powercommnetwork app/workbench/utilitymain.cpp)
    powercommtools_configure_gui_target(powercommnetwork "PowerCommNetwork"
        WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/app/workbench/networktools.rc
        QML_PLUGINS ${_suite_plugins})

    # Building PowerCommTools alone produces all enabled launcher entries.
    add_dependencies(powercommtools powercommfiles powercommnetwork)
endif()

if(POWERCOMMTOOLS_BUILD_IEC104_APP)
    add_subdirectory(app/powercomm104)
endif()

if(POWERCOMMTOOLS_BUILD_IEC61850_APP)
    add_subdirectory(app/powercomm61850)
endif()

if(POWERCOMMTOOLS_BUILD_MODBUS_APP)
    add_subdirectory(app/powercommmodbus)
endif()

if(POWERCOMMTOOLS_BUILD_IEC103_APP)
    add_subdirectory(app/powercomm103)
endif()

if(TARGET powercommtools)
    foreach(_tool IN ITEMS powercomm104 powercomm61850 powercommmodbus powercomm103)
        if(TARGET ${_tool})
            add_dependencies(powercommtools ${_tool})
        endif()
    endforeach()
endif()
