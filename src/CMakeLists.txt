add_subdirectory(services)
add_subdirectory(modules/iec61850)
add_subdirectory(modules/iec104/pointtable)
add_subdirectory(modules/iec104/client)
add_subdirectory(modules/iec104/server)
add_subdirectory(modules/network)
add_subdirectory(modules/fileanalysis)
add_subdirectory(modules/modbus)

add_library(powercommtools_applicationlogging STATIC
    app/applicationlogservice.cpp
    app/applicationlogservice.h
    app/applicationlogging.cpp
    app/applicationlogging.h
)
target_include_directories(powercommtools_applicationlogging PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)
target_link_libraries(powercommtools_applicationlogging PUBLIC
    PowerComm::Logging
    Qt6::Core
    Qt6::Gui
)

add_library(powercommtools_powercommappruntime STATIC
    app/powercommappruntimeservice.cpp
    app/powercommappruntimeservice.h
)
target_include_directories(powercommtools_powercommappruntime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)
target_link_libraries(powercommtools_powercommappruntime PUBLIC
    PowerComm::App
    Qt6::Core
)

qt_add_executable(powercommtools
    app/main.cpp
    app/windowchrome.cpp
    app/windowchrome.h
)

include(app/sources.cmake)
include(qml/sources.cmake)
include(services/language/sources.cmake)
include(modules/iec61850/sources.cmake)
include(modules/iec104/pointtable/sources.cmake)
include(modules/iec104/client/sources.cmake)
include(modules/iec104/server/sources.cmake)
include(modules/iec104/sources.cmake)
include(modules/network/sources.cmake)
include(modules/fileanalysis/sources.cmake)
include(modules/modbus/sources.cmake)
include(services/communicationlog/sources.cmake)

# Qt's generated QML type registrar includes registered C++ headers by their
# basename, so the directory containing WindowChrome must be on this target's
# private include path.
target_include_directories(powercommtools PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)

set_source_files_properties(resources/icons/app.svg PROPERTIES QT_RESOURCE_ALIAS icons/app.svg)
set_source_files_properties(resources/images/brandmark.png PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
set_source_files_properties(resources/images/homehero.png PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)

qt_add_qml_module(powercommtools
    URI PowerCommTools
    VERSION 1.0
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES
        qml/Main.qml
        ${powercommtools_shell_qml_files}
        ${powercommtools_language_qml_files}
        ${powercommtools_iec61850_qml_files}
        ${powercommtools_communicationlog_qml_files}
        ${powercommtools_fileanalysis_qml_files}
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104client_qml_files}
        ${powercommtools_iec104server_qml_files}
        ${powercommtools_iec104_qml_files}
        ${powercommtools_network_qml_files}
        ${powercommtools_modbus_qml_files}
    SOURCES
        ${powercommtools_language_qml_types}
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_iec61850_qml_types}
        ${powercommtools_iec104client_qml_types}
        ${powercommtools_iec104server_qml_types}
        ${powercommtools_network_qml_types}
        ${powercommtools_fileanalysis_qml_types}
        ${powercommtools_modbus_qml_types}
        ${powercommtools_applicationlogging_qml_types}
        ${powercommtools_powercommappruntime_qml_types}
    RESOURCES
        resources/icons/app.svg
        resources/images/brandmark.png
        resources/images/homehero.png
)

target_link_libraries(powercommtools PRIVATE
    powercommtools_applicationlogging
    powercommtools_powercommappruntime
    powercommtools_language
    powercommtools_iec61850client powercommtools_iec61850server
    powercommtools_iec104client powercommtools_network
    powercommtools_iec104server
    powercommtools_fileanalysis powercommtools_communicationlog
    powercommtools_modbus
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

if(WIN32)
    target_link_libraries(powercommtools PRIVATE dwmapi)
endif()

set_target_properties(powercommtools PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "PowerCommTools"
)

target_compile_definitions(powercommtools PRIVATE POWERCOMMTOOLS_VERSION="${PROJECT_VERSION}")
