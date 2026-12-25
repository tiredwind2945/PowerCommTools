find_package(Python3 QUIET COMPONENTS Interpreter)
find_program(POWERCOMM_XVFB_RUN xvfb-run)
find_program(POWERCOMM_XAUTH xauth)
find_program(POWERCOMM_XWININFO xwininfo)
find_program(POWERCOMM_XPROP xprop)
find_library(POWERCOMM_XTEST_LIBRARY NAMES Xtst libXtst.so.6)
if(Python3_Interpreter_FOUND AND POWERCOMM_XVFB_RUN AND POWERCOMM_XAUTH
   AND POWERCOMM_XWININFO AND POWERCOMM_XPROP AND POWERCOMM_XTEST_LIBRARY)
    add_test(NAME workbenchlauncherlifecycle
        COMMAND "${POWERCOMM_XVFB_RUN}" -a -s "-screen 0 1600x1000x24"
                "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/smoke_x11.py"
                "$<TARGET_FILE_DIR:powercommtools>" "$<TARGET_EXISTS:powercommmodbus>" "$<TARGET_EXISTS:powercomm103>")
    set_tests_properties(workbenchlauncherlifecycle PROPERTIES TIMEOUT 90)
    add_test(NAME iec104temporarywindows
        COMMAND "${POWERCOMM_XVFB_RUN}" -a -s "-screen 0 1600x1000x24"
                "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/smoke_x11.py"
                "$<TARGET_FILE_DIR:powercomm104>" --temporary-servers)
    set_tests_properties(iec104temporarywindows PROPERTIES TIMEOUT 45)
endif()
