include(sources.cmake)

qt_add_qml_module(powercommtools_controlsqml
    STATIC
    URI PowerComm.Controls
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/Controls
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES ${powercommtools_controls_qml_files}
)

target_link_libraries(powercommtools_controlsqml PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
