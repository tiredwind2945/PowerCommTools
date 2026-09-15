include(../../src/app/sources.cmake)
include(../../src/qml/sources.cmake)
include(../../src/services/language/sources.cmake)
include(../../src/services/communicationlog/sources.cmake)
include(../../src/modules/iec104/pointtable/sources.cmake)
include(../../src/modules/iec104/client/sources.cmake)
include(../../src/modules/iec104/server/sources.cmake)
include(../../src/modules/iec104/sources.cmake)
include(../../src/modules/iec61850/sources.cmake)
include(../../src/modules/network/sources.cmake)
include(../../src/modules/fileanalysis/sources.cmake)
include(../../src/modules/modbus/sources.cmake)

qt_add_executable(applicationnavigationtest tstapplicationnavigation.cpp)
qt_add_qml_module(applicationnavigationtest
    URI PowerCommTools
    VERSION 1.0
    NO_CACHEGEN
    NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/navigationqml/PowerCommTools
    QML_FILES
        ${powercommtools_shell_qml_files}
        ${powercommtools_language_qml_files}
        ${powercommtools_iec104_qml_files}
        ${powercommtools_iec104server_qml_files}
        ${powercommtools_communicationlog_qml_files}
        ${powercommtools_iec61850_qml_files}
        ${powercommtools_iec104pointtable_qml_files}
        ${powercommtools_iec104client_qml_files}
        ${powercommtools_network_qml_files}
        ${powercommtools_fileanalysis_qml_files}
        ${powercommtools_modbus_qml_files}
    SOURCES
        ${powercommtools_language_qml_types}
        ${powercommtools_iec104client_qml_types}
        ${powercommtools_iec104server_qml_types}
        ${powercommtools_communicationlog_qml_types}
        ${powercommtools_iec61850_qml_types}
        ${powercommtools_network_qml_types}
        ${powercommtools_fileanalysis_qml_types}
        ${powercommtools_modbus_qml_types}
        ${powercommtools_applicationlogging_qml_types}
        ${powercommtools_powercommappruntime_qml_types}
)
target_link_libraries(applicationnavigationtest PRIVATE
    powercommtools_applicationlogging
    powercommtools_powercommappruntime
    powercommtools_language
    powercommtools_iec104client powercommtools_network powercommtools_fileanalysis
    powercommtools_iec104server powercommtools_iec61850client powercommtools_iec61850server
    powercommtools_communicationlog
    powercommtools_modbus
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
set_source_files_properties(../../src/resources/images/homehero.png
    PROPERTIES QT_RESOURCE_ALIAS images/homehero.png)
set_source_files_properties(../../src/resources/images/brandmark.png
    PROPERTIES QT_RESOURCE_ALIAS images/brandmark.png)
qt_add_resources(applicationnavigationtest navigationimages
    PREFIX /qt/qml/PowerCommTools
    FILES ../../src/resources/images/homehero.png ../../src/resources/images/brandmark.png)
add_test(NAME applicationnavigation COMMAND applicationnavigationtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/applicationnavigation-test.txt,txt)
set_tests_properties(applicationnavigation PROPERTIES
    TIMEOUT 120
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_property(TEST applicationnavigation APPEND PROPERTY ENVIRONMENT
        "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(applicationnavigation PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(powercommappruntimeservicetest
    tstpowercommappruntimeservice.cpp)
target_link_libraries(powercommappruntimeservicetest PRIVATE
    powercommtools_powercommappruntime
    Qt6::Test
)
add_test(NAME powercommappruntime COMMAND powercommappruntimeservicetest)
set_tests_properties(powercommappruntime PROPERTIES TIMEOUT 30)
if(WIN32)
    set_tests_properties(powercommappruntime PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

