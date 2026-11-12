find_package(Qt6 6.10 REQUIRED COMPONENTS Test)

add_subdirectory(settings)
add_subdirectory(theme)
add_subdirectory(communicationlog)
add_subdirectory(iec61850)
add_subdirectory(network)
add_subdirectory(fileanalysis)
add_subdirectory(iec104client)
add_subdirectory(modbus)
add_subdirectory(application)
add_subdirectory(applicationlogging)

# Keep the additional host's generated qmldir resource in its own build directory.
add_subdirectory(iec104server)
# 104 模块健壮性流程（连接/重连/异常关闭/超时/高并发/长稳/输出契约）。
add_subdirectory(iec104robustness)
add_subdirectory(controls)
add_subdirectory(language)
add_subdirectory(architecture)
if(UNIX AND NOT APPLE)
    add_subdirectory(packaging)
endif()
