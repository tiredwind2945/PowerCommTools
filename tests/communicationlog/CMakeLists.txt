qt_add_executable(communicationlogtest
    tstcommunicationlog.cpp
)

target_include_directories(communicationlogtest PRIVATE
    ../../src/services/communicationlog
)

target_link_libraries(communicationlogtest PRIVATE
    powercommtools_communicationlog
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
)

add_test(NAME communicationlog COMMAND communicationlogtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlog-test.txt,txt)
set_tests_properties(communicationlog PROPERTIES
    TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)

if(WIN32)
    set_tests_properties(communicationlog PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

qt_add_executable(communicationlogreadertest tstcommunicationlogreader.cpp)
target_link_libraries(communicationlogreadertest PRIVATE powercommtools_communicationlog Qt6::Test)
add_test(NAME communicationlogreader COMMAND communicationlogreadertest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogreader-test.txt,txt)
set_tests_properties(communicationlogreader PROPERTIES TIMEOUT 30)

qt_add_executable(communicationlogrecordingtest tstcommunicationlogrecording.cpp)
target_link_libraries(communicationlogrecordingtest PRIVATE powercommtools_communicationlog Qt6::Gui Qt6::Test)
add_test(NAME communicationlogrecording COMMAND communicationlogrecordingtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogrecording-test.txt,txt)
set_tests_properties(communicationlogrecording PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(communicationlogarchivetest tstcommunicationlogarchive.cpp)
target_link_libraries(communicationlogarchivetest PRIVATE
    powercommtools_communicationlog powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME communicationlogarchive COMMAND communicationlogarchivetest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogarchive-test.txt,txt)
set_tests_properties(communicationlogarchive PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(communicationlogreader communicationlogrecording communicationlogarchive PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(communicationlogworkflowtest tstcommunicationlogworkflow.cpp)
target_link_libraries(communicationlogworkflowtest PRIVATE
    powercommtools_communicationlog
    powercommtools_controlsqmlplugin
    powercommtools_servicesqmlplugin
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
add_test(NAME communicationlogworkflow COMMAND communicationlogworkflowtest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogworkflow-test.txt,txt)
set_tests_properties(communicationlogworkflow PROPERTIES
    TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
)
if(WIN32)
    set_tests_properties(communicationlogworkflow PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

qt_add_executable(communicationlogregressiontest
    tstcommunicationlogregressions.cpp
)
target_link_libraries(communicationlogregressiontest PRIVATE
    powercommtools_communicationlog
    Qt6::Gui
    Qt6::Qml
    Qt6::Test
)
add_test(NAME communicationlogregressions COMMAND communicationlogregressiontest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogregressions-test.txt,txt)
set_tests_properties(communicationlogregressions PROPERTIES
    TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
if(WIN32)
    set_tests_properties(communicationlogregressions PROPERTIES
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()

qt_add_executable(communicationlogsnapshottest tstcommunicationlogsnapshot.cpp)
target_link_libraries(communicationlogsnapshottest PRIVATE powercommtools_communicationlog Qt6::Gui Qt6::Test)
add_test(NAME communicationlogsnapshot COMMAND communicationlogsnapshottest
    -o ${CMAKE_CURRENT_BINARY_DIR}/communicationlogsnapshot-test.txt,txt)
set_tests_properties(communicationlogsnapshot PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
if(WIN32)
    set_tests_properties(communicationlogsnapshot PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )
endif()
