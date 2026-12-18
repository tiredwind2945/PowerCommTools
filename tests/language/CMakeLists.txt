cmake_minimum_required(VERSION 3.22)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(PowerCommToolsLanguageTests LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    if(MSVC)
        add_compile_options(/utf-8)
    endif()
    enable_testing()
    find_package(Qt6 6.10 REQUIRED COMPONENTS Qml Quick QuickControls2 Test)
    qt_standard_project_setup(REQUIRES 6.10)
    add_subdirectory(../../src/qml qml)
    add_subdirectory(../../src/services services)
endif()

qt_add_executable(languageservicetest tstlanguageservice.cpp)
target_link_libraries(languageservicetest PRIVATE powercommtools_language
    powercommtools_controlsqmlplugin powercommtools_servicesqmlplugin
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
qt_add_resources(languageservicetest translationcatalogsources
    PREFIX /testtranslations BASE ../../src/resources/translations
    FILES ../../src/resources/translations/powercommtoolsen.ts
          ../../src/resources/translations/powercommtoolszhcn.ts
          ../../src/resources/translations/powercommtoolsja.ts
          ../../src/resources/translations/powercommtoolsko.ts
          ../../src/resources/translations/powercommtoolsfr.ts)
add_test(NAME languageservice COMMAND languageservicetest
    -o ${CMAKE_CURRENT_BINARY_DIR}/languageservice-test.txt,txt)
set_tests_properties(languageservice PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(languageservice PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
