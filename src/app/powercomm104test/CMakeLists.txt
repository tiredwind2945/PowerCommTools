qt_add_executable(powercomm104test main.cpp)

qt_add_qml_module(powercomm104test
    URI PowerComm104Test
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec104qml
    QML_FILES Main.qml
)

powercommtools_configure_gui_target(powercomm104test "PowerComm104Test"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercomm104test.rc
    QML_PLUGINS powercommtools_iec104qmlplugin)
