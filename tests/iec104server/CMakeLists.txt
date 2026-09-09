include(../../src/modules/iec104/pointtable/sources.cmake)
include(../../src/modules/iec104/server/sources.cmake)
set(_server_test_shared_qml)
foreach(_component AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog AppCheckBox AppComboBox AppSwitch AppButton AppIcon ModernIcon FormField PageHeader Panel TableFilterHeader)
    set(_file ${CMAKE_CURRENT_SOURCE_DIR}/../../src/qml/components/${_component}.qml)
    set_source_files_properties(${_file} PROPERTIES QT_RESOURCE_ALIAS qml/components/${_component}.qml)
    list(APPEND _server_test_shared_qml ${_file})
endforeach()
set(_theme ${CMAKE_CURRENT_SOURCE_DIR}/../../src/qml/theme/Theme.qml)
set_source_files_properties(${_theme} PROPERTIES QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS qml/theme/Theme.qml)
set(_log ${CMAKE_CURRENT_SOURCE_DIR}/../../src/services/communicationlog/CommunicationLogPanel.qml)
set_source_files_properties(${_log} PROPERTIES QT_RESOURCE_ALIAS qml/components/CommunicationLogPanel.qml)
qt_add_executable(iec104servertest ../tstiec104servercontroller.cpp)
qt_add_qml_module(iec104servertest
    URI PowerCommTools VERSION 1.0 NO_CACHEGEN NO_GENERATE_EXTRA_QMLDIRS
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerCommTools
    QML_FILES ${_server_test_shared_qml} ${_theme} ${_log} ${powercommtools_iec104pointtable_qml_files} ${powercommtools_iec104server_qml_files}
    SOURCES ${powercommtools_iec104server_qml_types} ${powercommtools_communicationlog_qml_types})
target_link_libraries(iec104servertest PRIVATE powercommtools_iec104server
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME iec104servercontroller COMMAND iec104servertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-server-test.txt,txt)
set_tests_properties(iec104servercontroller PROPERTIES TIMEOUT 45
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_property(TEST iec104servercontroller APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104servercontroller PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
