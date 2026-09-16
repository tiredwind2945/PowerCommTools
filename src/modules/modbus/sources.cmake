set(powercommtools_modbus_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/ModbusWorkspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusTcpPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusRtuPage.qml
)
foreach(_qml_file IN LISTS powercommtools_modbus_qml_files)
    get_filename_component(_qml_name "${_qml_file}" NAME)
    set_source_files_properties("${_qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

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
