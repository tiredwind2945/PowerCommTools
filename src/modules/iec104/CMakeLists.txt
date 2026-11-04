add_subdirectory(shared)
add_subdirectory(pointtable)
add_subdirectory(client)
add_subdirectory(server)

include(sources.cmake)
include(pointtable/sources.cmake)
include(shared/sources.cmake)
include(client/sources.cmake)
include(server/sources.cmake)

set(_iec104_guide_images
    ${CMAKE_CURRENT_SOURCE_DIR}/../../resources/images/iec104guide/modes.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../../resources/images/iec104guide/import.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../../resources/images/iec104guide/log.png
)
foreach(_image IN LISTS _iec104_guide_images)
    get_filename_component(_name "${_image}" NAME)
    set_source_files_properties("${_image}" PROPERTIES
        QT_RESOURCE_ALIAS "images/iec104guide/${_name}")
endforeach()

qt_add_qml_module(powercommtools_iec104qml
    STATIC
    URI PowerComm.IEC104
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/IEC104
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS
        TARGET powercommtools_controlsqml
        TARGET powercommtools_servicesqml
    QML_FILES
        ${powercommtools_iec104_qml_files}
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104shared_qml_files}
        ${powercommtools_iec104client_qml_files}
        ${powercommtools_iec104server_qml_files}
    RESOURCES ${_iec104_guide_images}
    SOURCES
        ${powercommtools_iec104shared_qml_types}
        ${powercommtools_iec104client_qml_types}
        ${powercommtools_iec104server_qml_types}
)

target_link_libraries(powercommtools_iec104qml PRIVATE
    powercommtools_iec104client
    powercommtools_iec104server
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
