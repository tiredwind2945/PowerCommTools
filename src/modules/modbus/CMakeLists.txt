include(sources.cmake)

add_library(powercommtools_modbus STATIC ${powercommtools_modbus_sources})
target_include_directories(powercommtools_modbus PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_modbus
    PUBLIC powercommtools_communicationlog PowerComm::Modbus Qt6::Core Qt6::SerialPort
    PRIVATE powercommtools_settings
)
qt_extract_metatypes(powercommtools_modbus)

set(_modbus_guide "${PROJECT_SOURCE_DIR}/docs/design/modbusguide.zh-CN.md")
set_source_files_properties("${_modbus_guide}" PROPERTIES QT_RESOURCE_ALIAS docs/modbusguide.md)
set(_modbus_guide_en "${PROJECT_SOURCE_DIR}/docs/design/modbusguide.md")
set_source_files_properties("${_modbus_guide_en}" PROPERTIES QT_RESOURCE_ALIAS docs/modbusguide.en.md)
set(_guide_locales)
foreach(_locale IN ITEMS ja ko fr)
    set(_guide "${PROJECT_SOURCE_DIR}/docs/design/modbusguide.${_locale}.md")
    set_source_files_properties("${_guide}" PROPERTIES QT_RESOURCE_ALIAS "docs/modbusguide.${_locale}.md")
    list(APPEND _guide_locales "${_guide}")
endforeach()
set(_modbus_guide_images)
foreach(_image IN ITEMS tcp.png rtu.png simulator.png)
    set(_image_path "${PROJECT_SOURCE_DIR}/docs/images/modbus/${_image}")
    set_source_files_properties("${_image_path}" PROPERTIES QT_RESOURCE_ALIAS "docs/images/${_image}")
    list(APPEND _modbus_guide_images "${_image_path}")
endforeach()

foreach(_image IN ITEMS tcp.png rtu.png simulator.png)
    set(_image_path "${PROJECT_SOURCE_DIR}/docs/images/modbus/en/${_image}")
    set_source_files_properties("${_image_path}" PROPERTIES QT_RESOURCE_ALIAS "docs/images/en/${_image}")
    list(APPEND _modbus_guide_images "${_image_path}")
endforeach()

qt_add_qml_module(powercommtools_modbusqml
    STATIC
    URI PowerComm.Modbus
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/Modbus
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS
        TARGET powercommtools_controlsqml
        TARGET powercommtools_servicesqml
    QML_FILES ${powercommtools_modbus_qml_files}
    SOURCES ${powercommtools_modbus_qml_types}
    RESOURCES "${_modbus_guide}" "${_modbus_guide_en}" ${_guide_locales} ${_modbus_guide_images}
)

target_link_libraries(powercommtools_modbusqml PRIVATE
    powercommtools_modbus
    powercommtools_documentation
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
