set(powercommtools_modbus_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/ModbusWorkspace.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusGuideDialog.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusTcpPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusRtuPage.qml
    ${CMAKE_CURRENT_LIST_DIR}/ModbusTcpSimulatorPage.qml
)
foreach(_qml_file IN LISTS powercommtools_modbus_qml_files)
    get_filename_component(_qml_name "${_qml_file}" NAME)
    set_source_files_properties("${_qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

set(powercommtools_modbus_sources
    ${CMAKE_CURRENT_LIST_DIR}/modbuspresentation.h
    ${CMAKE_CURRENT_LIST_DIR}/modbussettings.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpsimulator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpsimulator.h
    ${CMAKE_CURRENT_LIST_DIR}/modbussettings.h
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpcontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbustcpcontroller.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuserialadapter.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtuserialadapter.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtucontroller.cpp
    ${CMAKE_CURRENT_LIST_DIR}/modbusrtucontroller.h
)

set(powercommtools_modbus_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/modbusqmltypes.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusguide.h
    ${CMAKE_CURRENT_LIST_DIR}/modbusguide.cpp
)
