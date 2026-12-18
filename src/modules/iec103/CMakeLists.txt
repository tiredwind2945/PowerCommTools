add_library(powercommtools_iec103 STATIC
    iec103mastercontroller.cpp iec103mastercontroller.h
    iec103framelog.cpp iec103framelog.h
    iec103mapping.cpp iec103mapping.h
    iec103readmodel.cpp iec103readmodel.h
    iec103stationcontroller.cpp iec103stationcontroller.h
)
target_include_directories(powercommtools_iec103 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec103
    PUBLIC powercommtools_communicationlog PowerComm::IEC103 Qt6::Core
    PRIVATE PowerComm::Data Qt6::SerialPort Qt6::Concurrent
)
qt_extract_metatypes(powercommtools_iec103)

set(_iec103_guide "${PROJECT_SOURCE_DIR}/docs/design/iec103master.zh-CN.md")
set_source_files_properties("${_iec103_guide}" PROPERTIES QT_RESOURCE_ALIAS docs/iec103master.md)
set(_iec103_guide_en "${PROJECT_SOURCE_DIR}/docs/design/iec103master.md")
set_source_files_properties("${_iec103_guide_en}" PROPERTIES QT_RESOURCE_ALIAS docs/iec103master.en.md)
set(_guide_locales)
foreach(_locale IN ITEMS ja ko fr)
    set(_guide "${PROJECT_SOURCE_DIR}/docs/design/iec103master.${_locale}.md")
    set_source_files_properties("${_guide}" PROPERTIES QT_RESOURCE_ALIAS "docs/iec103master.${_locale}.md")
    list(APPEND _guide_locales "${_guide}")
endforeach()
set(_iec103_guide_images)
foreach(_image IN ITEMS modes.png station.png diagnostics.png evidence.png)
    set(_image_path "${PROJECT_SOURCE_DIR}/docs/images/iec103/${_image}")
    set_source_files_properties("${_image_path}" PROPERTIES QT_RESOURCE_ALIAS "docs/images/${_image}")
    list(APPEND _iec103_guide_images "${_image_path}")
endforeach()

foreach(_image IN ITEMS modes.png station.png)
    set(_image_path "${PROJECT_SOURCE_DIR}/docs/images/iec103/en/${_image}")
    set_source_files_properties("${_image_path}" PROPERTIES QT_RESOURCE_ALIAS "docs/images/en/${_image}")
    list(APPEND _iec103_guide_images "${_image_path}")
endforeach()


qt_add_qml_module(powercommtools_iec103qml
    STATIC
    URI PowerComm.Iec103
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/Iec103
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS
        TARGET powercommtools_controlsqml
        TARGET powercommtools_servicesqml
    QML_FILES
        Iec103SerialToolbar.qml Iec103MasterPage.qml Iec103StationPage.qml Iec103DiagnosticsDialog.qml
        Iec103GuideDialog.qml
    SOURCES iec103qmltypes.h iec103guide.h iec103guide.cpp
    RESOURCES "${_iec103_guide}" "${_iec103_guide_en}" ${_guide_locales} ${_iec103_guide_images}
)
target_link_libraries(powercommtools_iec103qml PRIVATE
    powercommtools_iec103 powercommtools_documentation Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)
