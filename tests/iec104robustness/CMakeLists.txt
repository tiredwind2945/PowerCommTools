qt_add_executable(iec104robustnesstest tstiec104robustness.cpp)
target_link_libraries(iec104robustnesstest PRIVATE
    powercommtools_iec104client
    powercommtools_iec104server
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Test
)
if(WIN32)
    # 长稳采样使用 PSAPI 的 GetProcessMemoryInfo。
    target_link_libraries(iec104robustnesstest PRIVATE psapi)
endif()
add_test(NAME iec104robustness COMMAND iec104robustnesstest
    -o ${CMAKE_CURRENT_BINARY_DIR}/iec104-robustness-test.txt,txt)
# 该用例包含 1000 次重连与内存长稳，运行时间远高于常规单元测试。
set_tests_properties(iec104robustness PROPERTIES TIMEOUT 1800
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_property(TEST iec104robustness APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    set_tests_properties(iec104robustness PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
