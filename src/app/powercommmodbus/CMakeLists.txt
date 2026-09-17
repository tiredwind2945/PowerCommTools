qt_add_executable(powercommmodbus main.cpp)

qt_add_qml_module(powercommmodbus
    URI PowerCommModbus
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml
    IMPORTS
        TARGET powercommtools_appsupportqml
        TARGET powercommtools_modbusqml
    QML_FILES Main.qml
)

powercommtools_configure_gui_target(powercommmodbus "PowerCommModbus"
    WINDOWS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/powercommmodbus.rc
    QML_PLUGINS powercommtools_modbusqmlplugin)
