qt_add_executable(themeservicetest tstthemeservice.cpp)
target_link_libraries(themeservicetest PRIVATE
    powercommtools_theme
    Qt6::Core
    Qt6::Test
)

add_test(NAME themeservice COMMAND themeservicetest)
set_tests_properties(themeservice PROPERTIES TIMEOUT 10)

if(WIN32)
    set_tests_properties(themeservice PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()
