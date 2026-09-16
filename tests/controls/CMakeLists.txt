cmake_minimum_required(VERSION 3.22)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(PowerCommToolsControlTests LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_AUTOMOC ON)
    enable_testing()
    find_package(Qt6 6.10 REQUIRED COMPONENTS Qml Quick QuickControls2 Test)
endif()
qt_add_executable(styledcontrolstest tststyledcontrols.cpp)
target_link_libraries(styledcontrolstest PRIVATE
    powercommtools_controlsqmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME styledcontrols COMMAND styledcontrolstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/styledcontrols-test.txt,txt)
set_tests_properties(styledcontrols PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(styledcontrols PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
