qt_add_executable(architecturetest tstarchitecture.cpp)
target_link_libraries(architecturetest PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME architecture COMMAND architecturetest)
set_tests_properties(architecture PROPERTIES TIMEOUT 30)

add_test(NAME qmlimportscan
    COMMAND ${CMAKE_COMMAND}
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/qmlimportscan
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tstqmlimportscan.cmake)

add_test(NAME windowsbuildscriptformat
    COMMAND ${CMAKE_COMMAND}
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tstwindowsbuildscriptformat.cmake)

add_test(NAME windowsbuildcache
    COMMAND ${CMAKE_COMMAND}
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/windowsbuildcache
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tstwindowsbuildcache.cmake)

add_test(NAME windowscompilerreconfigure
    COMMAND ${CMAKE_COMMAND}
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/windowscompilerreconfigure
        "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
        "-DTEST_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
        "-DTEST_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tstwindowscompilerreconfigure.cmake)
set_tests_properties(windowscompilerreconfigure PROPERTIES TIMEOUT 90)

find_program(POWERCOMMTOOLS_TEST_POWERSHELL NAMES powershell.exe pwsh)
if(POWERCOMMTOOLS_TEST_POWERSHELL)
    add_test(NAME windowspackagecompilerreconfigure
        COMMAND ${CMAKE_COMMAND}
            "-DPROJECT_ROOT=${PROJECT_SOURCE_DIR}"
            "-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/windows package compiler reconfigure"
            "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
            "-DPOWERSHELL=${POWERCOMMTOOLS_TEST_POWERSHELL}"
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tstwindowspackagecompilerreconfigure.cmake)
    set_tests_properties(windowspackagecompilerreconfigure PROPERTIES TIMEOUT 180)
endif()

if(WIN32 AND POWERCOMMTOOLS_TEST_POWERSHELL)
    add_test(NAME windowsinstallprefix
        COMMAND "${POWERCOMMTOOLS_TEST_POWERSHELL}" -NoProfile -NonInteractive -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/tstwindowsinstallprefix.ps1"
            -HelperPath "${PROJECT_SOURCE_DIR}/cmake/windowsinstallprefix.ps1"
            -TestDir "${CMAKE_CURRENT_BINARY_DIR}/windows install prefix")
    set_tests_properties(windowsinstallprefix PROPERTIES TIMEOUT 30)
endif()

add_test(NAME iec61850linuxoutputlayout
    COMMAND ${CMAKE_COMMAND}
        -S ${CMAKE_CURRENT_SOURCE_DIR}/linuxoutputlayout
        -B ${CMAKE_CURRENT_BINARY_DIR}/linuxoutputlayout/clean
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR})

add_test(NAME linuxincrementaloutputlayout
    COMMAND ${CMAKE_COMMAND}
        -S ${CMAKE_CURRENT_SOURCE_DIR}/linuxoutputlayout
        -B ${CMAKE_CURRENT_BINARY_DIR}/linuxoutputlayout/legacy
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -DLEGACY_EXECUTABLES=ON)

add_test(NAME linuxlegacyqmloutputlayout
    COMMAND ${CMAKE_COMMAND}
        -S ${CMAKE_CURRENT_SOURCE_DIR}/linuxoutputlayout
        -B ${CMAKE_CURRENT_BINARY_DIR}/linuxoutputlayout/legacyqml
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR}
        -DLEGACY_QML_DIRECTORIES=ON)

if(WIN32)
    set_tests_properties(architecture PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

if(WIN32 AND _powercommtools_gui_targets)
    qt_add_executable(windowsapplicationiconstest tstwindowsapplicationicons.cpp)
    target_link_libraries(windowsapplicationiconstest PRIVATE Qt6::Core user32)
    add_dependencies(windowsapplicationiconstest ${_powercommtools_gui_targets})

    set(_application_executables)
    foreach(_target IN LISTS _powercommtools_gui_targets)
        list(APPEND _application_executables "$<TARGET_FILE:${_target}>")
    endforeach()
    add_test(NAME windowsapplicationicons
        COMMAND windowsapplicationiconstest ${_application_executables})
    set_tests_properties(windowsapplicationicons PROPERTIES
        ENVIRONMENT "QT_FORCE_STDERR_LOGGING=1"
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
