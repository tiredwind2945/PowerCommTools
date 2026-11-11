include(sources.cmake)

add_library(powercommtools_fileanalysis STATIC ${powercommtools_fileanalysis_sources})
target_include_directories(powercommtools_fileanalysis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_fileanalysis
    PUBLIC PowerComm::Data Qt6::Core Qt6::Quick
    PRIVATE Qt6::Concurrent Qt6::Gui Qt6::Svg
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_fileanalysis)

qt_add_qml_module(powercommtools_fileanalysisqml
    STATIC
    URI PowerComm.FileAnalysis
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerComm/FileAnalysis
    NO_GENERATE_EXTRA_QMLDIRS
    IMPORTS TARGET powercommtools_controlsqml
    QML_FILES ${powercommtools_fileanalysis_qml_files}
    SOURCES ${powercommtools_fileanalysis_qml_types}
)
target_link_libraries(powercommtools_fileanalysisqml PRIVATE
    powercommtools_fileanalysis Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
