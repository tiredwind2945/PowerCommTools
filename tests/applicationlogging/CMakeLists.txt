qt_add_executable(applicationloggingtest
    tstapplicationlogging.cpp
)
target_link_libraries(applicationloggingtest PRIVATE
    powercommtools_applicationlogging
    Qt6::Core
    Qt6::Test
)
add_test(NAME applicationlogging COMMAND applicationloggingtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/applicationlogging-test.txt,txt)
set_tests_properties(applicationlogging PROPERTIES TIMEOUT 20)
if(WIN32)
    set_tests_properties(applicationlogging PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
