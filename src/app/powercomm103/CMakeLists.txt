qt_add_executable(powercomm103 main.cpp)

qt_add_qml_module(powercomm103
    URI PowerComm103
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec103qml
    QML_FILES Main.qml Iec103ModeWindow.qml
)

powercommtools_configure_gui_target(powercomm103 "PowerComm103"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercomm103.rc
    QML_PLUGINS powercommtools_iec103qmlplugin)
