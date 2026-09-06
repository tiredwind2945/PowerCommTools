cmake_minimum_required(VERSION 3.22)
project(PowerCommTools VERSION 0.1.0 DESCRIPTION "Desktop tools for power communication engineering" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(POWERCOMMTOOLS_BUILD_TESTS "Build PowerCommTools tests" OFF)
option(POWERCOMMTOOLS_WITH_CORE "Integrate PowerCommCore when it supports Qt 6" OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Developer convenience for the repository's known Windows workstation. CI and
# other machines should pass CMAKE_PREFIX_PATH or Qt6_DIR explicitly.
if(WIN32 AND NOT Qt6_DIR AND NOT CMAKE_PREFIX_PATH)
    set(_powercommtools_local_qt "C:/Qt/6.10.0/msvc2022_64")
    if(EXISTS "${_powercommtools_local_qt}/lib/cmake/Qt6")
        list(PREPEND CMAKE_PREFIX_PATH "${_powercommtools_local_qt}")
    endif()
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Concurrent Core Gui Qml Quick QuickControls2 Network)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    qt_policy(SET QTP0004 NEW)
endif()
qt_standard_project_setup(REQUIRES 6.5)

if(POWERCOMMTOOLS_WITH_CORE)
    message(FATAL_ERROR
        "PowerCommCore currently requires Qt 5.15 and cannot be linked into this Qt 6 process. "
        "Port PowerCommCore to Qt 6 (or introduce a process boundary) before enabling this option.")
endif()

add_subdirectory(src)

include(GNUInstallDirs)
install(TARGETS powercommtools BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# install(TARGETS) copies only the executable. Generate the Qt deployment step
# as part of installation so install/<preset> remains a runnable application
# tree when QML imports (for example QtQuick.Dialogs) are added.
qt_generate_deploy_qml_app_script(
    TARGET powercommtools
    OUTPUT_SCRIPT powercommtools_deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
    DEPLOY_USER_QML_MODULES_ON_UNSUPPORTED_PLATFORM
)
install(SCRIPT ${powercommtools_deploy_script})

if(POWERCOMMTOOLS_BUILD_TESTS)
    include(CTest)
    add_subdirectory(tests)
endif()
