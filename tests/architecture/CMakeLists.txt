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

add_test(NAME iec61850linuxoutputlayout
    COMMAND ${CMAKE_COMMAND}
        -S ${CMAKE_CURRENT_SOURCE_DIR}/linuxoutputlayout
        -B ${CMAKE_CURRENT_BINARY_DIR}/linuxoutputlayout
        -DPROJECT_ROOT=${PROJECT_SOURCE_DIR})

if(WIN32)
    set_tests_properties(architecture PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()
