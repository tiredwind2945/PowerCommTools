qt_add_executable(powercomm61850 main.cpp)

qt_add_qml_module(powercomm61850
    URI PowerComm61850
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec61850qml
    QML_FILES Main.qml
)

target_link_libraries(powercomm61850 PRIVATE powercommtools_iec61850server)
powercommtools_configure_gui_target(powercomm61850 "PowerComm61850"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercomm61850.rc
    QML_PLUGINS powercommtools_iec61850qmlplugin)
