qt_add_executable(powercommtools
    app/main.cpp
    app/windowchrome.cpp
    app/windowchrome.h
)

# Qt's generated QML type registrar includes registered C++ headers by their
# basename, so the directory containing WindowChrome must be on this target's
# private include path.
target_include_directories(powercommtools PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)

set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(resources/icons/app.svg PROPERTIES QT_RESOURCE_ALIAS icons/app.svg)
set_source_files_properties(resources/images/brandmark.png PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
set_source_files_properties(resources/images/homehero.png PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)

qt_add_qml_module(powercommtools
    URI PowerCommTools
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/AppPage.qml
        qml/components/AppButton.qml
        qml/components/AppIcon.qml
        qml/components/FormField.qml
        qml/components/MockTree.qml
        qml/components/NavigationRail.qml
        qml/components/PageHeader.qml
        qml/components/Panel.qml
        qml/components/PropertyTable.qml
        qml/components/SectionTabs.qml
        qml/components/ToolCard.qml
        qml/components/WindowResizeHandles.qml
        qml/pages/FileAnalysisPage.qml
        qml/pages/HomePage.qml
        qml/pages/Iec104Page.qml
        qml/pages/Iec61850Page.qml
        qml/pages/PlaceholderPage.qml
        qml/theme/Theme.qml
    RESOURCES
        resources/icons/app.svg
        resources/images/brandmark.png
        resources/images/homehero.png
)

target_link_libraries(powercommtools PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network
)

if(WIN32)
    target_link_libraries(powercommtools PRIVATE dwmapi)
endif()

set_target_properties(powercommtools PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "PowerCommTools"
)

target_compile_definitions(powercommtools PRIVATE POWERCOMMTOOLS_VERSION="${PROJECT_VERSION}")
