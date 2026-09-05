qt_add_executable(powercommtools app/main.cpp)

set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(powercommtools
    URI PowerCommTools
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/AppPage.qml
        qml/theme/Theme.qml
    RESOURCES
        resources/icons/app.svg
)

target_link_libraries(powercommtools PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network
)

set_target_properties(powercommtools PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "PowerCommTools"
)

target_compile_definitions(powercommtools PRIVATE POWERCOMMTOOLS_VERSION="${PROJECT_VERSION}")
