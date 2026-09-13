set(powercommtools_modbus_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/ModbusWorkspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusTcpPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusRtuPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ModbusTcpPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/ModbusTcpPage.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ModbusWorkspace.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/ModbusWorkspace.qml
)
set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ModbusRtuPage.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/ModbusRtuPage.qml
)

set(powercommtools_modbus_sources
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpprototypecontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpprototypecontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuserialadapter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuserialadapter.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuprototypecontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuprototypecontroller.h
)

set(powercommtools_modbus_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/modbusqmltypes.h
)
