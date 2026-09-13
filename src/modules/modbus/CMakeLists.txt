include(sources.cmake)

add_library(powercommtools_modbus STATIC ${powercommtools_modbus_sources})
target_include_directories(powercommtools_modbus PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_modbus
    PUBLIC powercommtools_communicationlog PowerComm::Modbus Qt6::Core Qt6::SerialPort
)
qt_extract_metatypes(powercommtools_modbus)
