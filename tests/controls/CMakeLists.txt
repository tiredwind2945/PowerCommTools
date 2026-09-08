cmake_minimum_required(VERSION 3.22)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(PowerCommToolsControlTests LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_AUTOMOC ON)
    enable_testing()
    find_package(Qt6 6.10 REQUIRED COMPONENTS Qml Quick QuickControls2 Test)
endif()
qt_add_executable(styledcontrolstest ../tststyledcontrols.cpp)
set(_styled_controls_qml)
foreach(_component AppButton AppIcon ModernIcon AppCheckBox AppSwitch AppComboBox
                   AppTextField AppToolButton AppScrollBar AppMenu AppMenuItem AppDialog)
    set(_file ${CMAKE_CURRENT_LIST_DIR}/../../src/qml/components/${_component}.qml)
    set_source_files_properties(${_file} PROPERTIES QT_RESOURCE_ALIAS qml/components/${_component}.qml)
    list(APPEND _styled_controls_qml ${_file})
endforeach()
set(_theme ${CMAKE_CURRENT_LIST_DIR}/../../src/qml/theme/Theme.qml)
set_source_files_properties(${_theme} PROPERTIES QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS qml/theme/Theme.qml)
qt_add_qml_module(styledcontrolstest
    URI PowerCommTools VERSION 1.0 NO_CACHEGEN NO_GENERATE_EXTRA_QMLDIRS
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerCommTools
    QML_FILES ${_styled_controls_qml} ${_theme})
target_link_libraries(styledcontrolstest PRIVATE
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME styledcontrols COMMAND styledcontrolstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/styledcontrols-test.txt,txt)
set_tests_properties(styledcontrols PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(styledcontrols PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
