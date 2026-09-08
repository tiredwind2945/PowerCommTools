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
    add_library(powercommtools_settings STATIC ../../src/services/settingsservice.cpp)
    target_include_directories(powercommtools_settings PUBLIC ../../src/services)
    target_link_libraries(powercommtools_settings PUBLIC Qt6::Core)
    add_subdirectory(../../src/services/language language)
endif()

qt_add_executable(languageservicetest ../tstlanguageservice.cpp)
set(_language_qml)
foreach(_component AppComboBox ModernIcon AppIcon PageHeader)
    set(_file ${CMAKE_CURRENT_LIST_DIR}/../../src/qml/components/${_component}.qml)
    set_source_files_properties(${_file} PROPERTIES QT_RESOURCE_ALIAS qml/components/${_component}.qml)
    list(APPEND _language_qml ${_file})
endforeach()
set(_theme ${CMAKE_CURRENT_LIST_DIR}/../../src/qml/theme/Theme.qml)
set(_settings ${CMAKE_CURRENT_LIST_DIR}/../../src/services/language/SettingsPage.qml)
set_source_files_properties(${_theme} PROPERTIES QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS qml/theme/Theme.qml)
set_source_files_properties(${_settings} PROPERTIES QT_RESOURCE_ALIAS qml/pages/SettingsPage.qml)
qt_add_qml_module(languageservicetest
    URI PowerCommTools VERSION 1.0 NO_CACHEGEN NO_GENERATE_EXTRA_QMLDIRS
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PowerCommTools
    QML_FILES ${_language_qml} ${_theme} ${_settings}
    SOURCES ../../src/services/language/languageqmltypes.h)
target_link_libraries(languageservicetest PRIVATE powercommtools_language
    Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
qt_add_resources(languageservicetest translationcatalogsources
    PREFIX /testtranslations BASE ../../src/resources/translations
    FILES ../../src/resources/translations/powercommtoolsen.ts
          ../../src/resources/translations/powercommtoolszhcn.ts)
add_test(NAME languageservice COMMAND languageservicetest
    -o ${CMAKE_CURRENT_BINARY_DIR}/languageservice-test.txt,txt)
set_tests_properties(languageservice PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_tests_properties(languageservice PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()
