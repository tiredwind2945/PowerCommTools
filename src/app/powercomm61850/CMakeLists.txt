qt_add_executable(powercomm61850 main.cpp)

# On Linux the executable has no suffix, so it cannot share a path with the
# PowerComm61850 QML module's output directory.
if(UNIX AND NOT APPLE)
    set_target_properties(powercomm61850 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")
endif()

# The previous output directory can shadow Qt's built-in QML module on Windows.
set(_legacy_61850_qmldir "${CMAKE_CURRENT_BINARY_DIR}/qml/qmldir")
if(EXISTS "${_legacy_61850_qmldir}")
    file(STRINGS "${_legacy_61850_qmldir}" _legacy_61850_module LIMIT_COUNT 1)
    if(_legacy_61850_module STREQUAL "module PowerComm61850")
        file(REMOVE "${_legacy_61850_qmldir}")
    endif()
endif()
powercommtools_invalidate_legacy_qml_scan(powercomm61850 "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

qt_add_qml_module(powercomm61850
    URI PowerComm61850
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qmlmodules/PowerComm61850
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec61850qml
        TARGET powercommtools_fileanalysisqml
    QML_FILES Main.qml
)

target_link_libraries(powercomm61850 PRIVATE powercommtools_iec61850server)
powercommtools_configure_gui_target(powercomm61850 "PowerComm61850"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercomm61850.rc
    QML_PLUGINS powercommtools_iec61850qmlplugin powercommtools_fileanalysisqmlplugin)
