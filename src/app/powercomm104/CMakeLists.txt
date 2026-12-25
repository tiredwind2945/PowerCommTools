qt_add_executable(powercomm104 main.cpp)

qt_add_qml_module(powercomm104
    URI PowerComm104
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_iec104qml
    SOURCES serverwindowlauncher.h serverwindowlauncher.cpp
    QML_FILES Main.qml TemporaryServer.qml
)

powercommtools_configure_gui_target(powercomm104 "PowerComm104"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercomm104.rc
    QML_PLUGINS powercommtools_iec104qmlplugin)
