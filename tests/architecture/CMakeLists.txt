qt_add_executable(architecturetest tstarchitecture.cpp)
target_link_libraries(architecturetest PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME architecture COMMAND architecturetest)
set_tests_properties(architecture PROPERTIES TIMEOUT 30)

if(WIN32)
    set_tests_properties(architecture PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()
