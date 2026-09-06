qt_add_executable(powercommtools
    app/main.cpp
    app/windowchrome.cpp
    app/windowchrome.h
)

include(modules/iec104/client/sources.cmake)
include(modules/network/sources.cmake)
include(datatools/fileanalysis/sources.cmake)
include(services/communicationlog/sources.cmake)

# Qt's generated QML type registrar includes registered C++ headers by their
# basename, so the directory containing WindowChrome must be on this target's
# private include path.
target_include_directories(powercommtools PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/iec104/client
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/network
    ${CMAKE_CURRENT_SOURCE_DIR}/datatools/fileanalysis
    ${CMAKE_CURRENT_SOURCE_DIR}/services/communicationlog
)

set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(
    services/communicationlog/CommunicationLogPanel.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/CommunicationLogPanel.qml
)
set_source_files_properties(
    modules/iec61850/Iec61850Page.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/pages/Iec61850Page.qml
)
set_source_files_properties(
    modules/iec61850/PropertyTable.qml
    PROPERTIES QT_RESOURCE_ALIAS qml/components/PropertyTable.qml
)
set_source_files_properties(resources/icons/app.svg PROPERTIES QT_RESOURCE_ALIAS icons/app.svg)
set_source_files_properties(resources/images/brandmark.png PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
set_source_files_properties(resources/images/homehero.png PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)

qt_add_qml_module(powercommtools
    URI PowerCommTools
    VERSION 1.0
    NO_GENERATE_EXTRA_QMLDIRS
    QML_FILES
        qml/Main.qml
        qml/components/AppButton.qml
        qml/components/AppIcon.qml
        services/communicationlog/CommunicationLogPanel.qml
        qml/components/ModernIcon.qml
        qml/components/FormField.qml
        qml/components/MockTree.qml
        qml/components/NavigationRail.qml
        qml/components/PageHeader.qml
        qml/components/Panel.qml
        qml/components/SectionTabs.qml
        qml/components/ToolCard.qml
        qml/components/WindowResizeHandles.qml
        ${powercommtools_fileanalysis_qml_files}
        qml/pages/HomePage.qml
        modules/iec61850/Iec61850Page.qml
        modules/iec61850/PropertyTable.qml
        ${powercommtools_iec104client_qml_files}
        ${powercommtools_network_qml_files}
        qml/pages/PlaceholderPage.qml
        qml/theme/Theme.qml
    SOURCES
        services/settingsservice.cpp
        services/settingsservice.h
        ${powercommtools_communicationlog_sources}
        ${powercommtools_iec104client_sources}
        ${powercommtools_network_sources}
        ${powercommtools_fileanalysis_sources}
    RESOURCES
        resources/icons/app.svg
        resources/images/brandmark.png
        resources/images/homehero.png
)

target_link_libraries(powercommtools PRIVATE
    PowerComm::Data PowerComm::IEC104
    Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Xml
)

if(WIN32)
    target_link_libraries(powercommtools PRIVATE dwmapi iphlpapi)
endif()

set_target_properties(powercommtools PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    OUTPUT_NAME "PowerCommTools"
)

target_compile_definitions(powercommtools PRIVATE POWERCOMMTOOLS_VERSION="${PROJECT_VERSION}")
