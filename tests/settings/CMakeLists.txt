qt_add_executable(settingsservicetest tstsettingsservice.cpp)
target_link_libraries(settingsservicetest PRIVATE
    powercommtools_settings
    Qt6::Core
    Qt6::Test
)

add_test(NAME settingsservice COMMAND settingsservicetest)
set_tests_properties(settingsservice PROPERTIES TIMEOUT 10)

if(WIN32)
    set_tests_properties(settingsservice PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()
