include(sources.cmake)

add_library(powercommtools_communicationlog STATIC ${powercommtools_communicationlog_sources})
target_include_directories(powercommtools_communicationlog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_communicationlog
    PUBLIC Qt6::Core
    PRIVATE Qt6::Gui Qt6::Concurrent
    # 日志保留条数与导出目录经统一 Settings Service 持久化。
    PRIVATE powercommtools_settings
)
# Supply foreign-type metadata to the application and test QML registrars.
qt_extract_metatypes(powercommtools_communicationlog)
