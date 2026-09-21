cmake_minimum_required(VERSION 3.22)
project(PowerCommTools VERSION 0.1.0 DESCRIPTION "Desktop tools for power communication engineering" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(POWERCOMMTOOLS_BUILD_TESTS "Build PowerCommTools tests" OFF)
option(POWERCOMMTOOLS_BUILD_SUITE "Build the complete PowerCommTools application" ON)
option(POWERCOMMTOOLS_BUILD_IEC104_APP "Build the standalone PowerComm104 application" ON)
option(POWERCOMMTOOLS_BUILD_IEC104_TEST_APP "Build the standalone PowerComm104Test application" ON)
option(POWERCOMMTOOLS_BUILD_IEC61850_APP "Build the standalone PowerComm61850 application" ON)
option(POWERCOMMTOOLS_BUILD_MODBUS_APP "Build the standalone PowerCommModbus application" ON)
set(_powercommtools_legacy_framework_source_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/../powercommfoundation")
set(_powercommtools_default_framework_source_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/../powercommframework")
cmake_path(NORMAL_PATH _powercommtools_legacy_framework_source_dir)
cmake_path(NORMAL_PATH _powercommtools_default_framework_source_dir)
set(_powercommtools_cached_framework_source_dir
    "${POWERCOMM_FRAMEWORK_SOURCE_DIR}")
cmake_path(NORMAL_PATH _powercommtools_cached_framework_source_dir)
if(DEFINED POWERCOMM_FRAMEWORK_SOURCE_DIR
        AND _powercommtools_cached_framework_source_dir STREQUAL
            _powercommtools_legacy_framework_source_dir)
    set(POWERCOMM_FRAMEWORK_SOURCE_DIR
        "${_powercommtools_default_framework_source_dir}" CACHE PATH
        "PowerCommFramework source directory" FORCE)
else()
    set(POWERCOMM_FRAMEWORK_SOURCE_DIR
        "${_powercommtools_default_framework_source_dir}" CACHE PATH
        "PowerCommFramework source directory")
endif()
set(_powercommtools_legacy_foundation_source_dir
    "${_powercommtools_legacy_framework_source_dir}/foundation")
set(_powercommtools_default_foundation_source_dir
    "${POWERCOMM_FRAMEWORK_SOURCE_DIR}/foundation")
cmake_path(NORMAL_PATH _powercommtools_legacy_foundation_source_dir)
cmake_path(NORMAL_PATH _powercommtools_default_foundation_source_dir)
set(_powercommtools_cached_foundation_source_dir
    "${POWERCOMM_FOUNDATION_SOURCE_DIR}")
cmake_path(NORMAL_PATH _powercommtools_cached_foundation_source_dir)
if(DEFINED POWERCOMM_FOUNDATION_SOURCE_DIR
        AND _powercommtools_cached_foundation_source_dir STREQUAL
            _powercommtools_legacy_foundation_source_dir)
    set(POWERCOMM_FOUNDATION_SOURCE_DIR
        "${_powercommtools_default_foundation_source_dir}" CACHE PATH
        "PowerCommFoundation source directory" FORCE)
else()
    set(POWERCOMM_FOUNDATION_SOURCE_DIR
        "${_powercommtools_default_foundation_source_dir}" CACHE PATH
        "PowerCommFoundation source directory")
endif()
# Preserve explicit component overrides while migrating build directories that
# still cache either former sibling-repository default.
set(_powercommtools_legacy_core_source_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/../powercommcore")
set(_powercommtools_legacy_framework_core_source_dir
    "${_powercommtools_legacy_framework_source_dir}/core")
set(_powercommtools_default_core_source_dir
    "${POWERCOMM_FRAMEWORK_SOURCE_DIR}/core")
cmake_path(NORMAL_PATH _powercommtools_legacy_core_source_dir)
cmake_path(NORMAL_PATH _powercommtools_legacy_framework_core_source_dir)
cmake_path(NORMAL_PATH _powercommtools_default_core_source_dir)
set(_powercommtools_cached_core_source_dir "${POWERCOMMCORE_SOURCE_DIR}")
cmake_path(NORMAL_PATH _powercommtools_cached_core_source_dir)
if(DEFINED POWERCOMMCORE_SOURCE_DIR
        AND (_powercommtools_cached_core_source_dir STREQUAL
                _powercommtools_legacy_core_source_dir
            OR _powercommtools_cached_core_source_dir STREQUAL
                _powercommtools_legacy_framework_core_source_dir))
    set(POWERCOMMCORE_SOURCE_DIR "${_powercommtools_default_core_source_dir}"
        CACHE PATH "PowerCommCore source directory" FORCE)
else()
    set(POWERCOMMCORE_SOURCE_DIR "${_powercommtools_default_core_source_dir}"
        CACHE PATH "PowerCommCore source directory")
endif()
unset(_powercommtools_legacy_framework_source_dir)
unset(_powercommtools_default_framework_source_dir)
unset(_powercommtools_cached_framework_source_dir)
unset(_powercommtools_legacy_foundation_source_dir)
unset(_powercommtools_default_foundation_source_dir)
unset(_powercommtools_cached_foundation_source_dir)
unset(_powercommtools_legacy_core_source_dir)
unset(_powercommtools_legacy_framework_core_source_dir)
unset(_powercommtools_default_core_source_dir)
unset(_powercommtools_cached_core_source_dir)
set(_powercommtools_legacy_libredwg_source_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libredwg/source")
set(_powercommtools_default_libredwg_source_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/libredwg")
if(DEFINED POWERCOMM_LIBREDWG_SOURCE_DIR
        AND POWERCOMM_LIBREDWG_SOURCE_DIR STREQUAL
            _powercommtools_legacy_libredwg_source_dir)
    set(POWERCOMM_LIBREDWG_SOURCE_DIR
        "${_powercommtools_default_libredwg_source_dir}" CACHE PATH
        "Vendored LibreDWG source directory" FORCE)
else()
    set(POWERCOMM_LIBREDWG_SOURCE_DIR
        "${_powercommtools_default_libredwg_source_dir}" CACHE PATH
        "Vendored LibreDWG source directory")
endif()
unset(_powercommtools_legacy_libredwg_source_dir)
unset(_powercommtools_default_libredwg_source_dir)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Developer convenience for the repository's known Windows workstation. CI and
# other machines should pass CMAKE_PREFIX_PATH or Qt6_DIR explicitly.
if(WIN32 AND NOT Qt6_DIR AND NOT CMAKE_PREFIX_PATH)
    set(_powercommtools_local_qt "C:/Qt/6.10.3/msvc2022_64")
    if(EXISTS "${_powercommtools_local_qt}/lib/cmake/Qt6")
        list(PREPEND CMAKE_PREFIX_PATH "${_powercommtools_local_qt}")
    endif()
endif()

find_package(Qt6 6.10 REQUIRED COMPONENTS Concurrent Core Gui Qml Quick QuickControls2 Network Xml Svg SerialPort)
qt_policy(SET QTP0004 NEW)
qt_standard_project_setup(REQUIRES 6.10)
include(GNUInstallDirs)

if(TARGET PowerComm::Logging)
    # Supplied by a parent superbuild.
elseif(EXISTS "${POWERCOMM_FOUNDATION_SOURCE_DIR}/CMakeLists.txt")
    set(POWERCOMM_FOUNDATION_QT_MAJOR 6 CACHE STRING
        "Qt major version used to build PowerCommFoundation" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_CRYPTO OFF CACHE BOOL
        "Build PowerCommFoundation Crypto" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_LICENSE OFF CACHE BOOL
        "Build PowerCommFoundation License" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_QRTRANSFER OFF CACHE BOOL
        "Build PowerCommFoundation QrTransfer" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_UPDATER OFF CACHE BOOL
        "Build PowerCommFoundation Updater" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_EQUIPMENTICONS OFF CACHE BOOL
        "Build PowerCommFoundation equipment icons" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_LOGGING ON CACHE BOOL
        "Build PowerCommFoundation Logging" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_TESTS OFF CACHE BOOL
        "Build PowerCommFoundation tests" FORCE)
    set(POWERCOMM_FOUNDATION_BUILD_EXAMPLES OFF CACHE BOOL
        "Build PowerCommFoundation examples" FORCE)
    add_subdirectory("${POWERCOMM_FOUNDATION_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/powercommfoundation" EXCLUDE_FROM_ALL)
else()
    find_package(PowerCommFoundation CONFIG REQUIRED COMPONENTS Logging)
endif()

if(EXISTS "${POWERCOMMCORE_SOURCE_DIR}/CMakeLists.txt")
    set(POWERCOMM_QT_MAJOR 6 CACHE STRING
        "Qt major version used to build PowerCommCore" FORCE)
    set(POWERCOMM_BUILD_TESTS OFF CACHE BOOL "Build PowerCommCore tests" FORCE)
    set(POWERCOMM_BUILD_TIMESYNC OFF CACHE BOOL "Build PowerCommCore TimeSync" FORCE)
    set(POWERCOMM_BUILD_DATA ON CACHE BOOL "Build PowerCommCore Data" FORCE)
    set(POWERCOMM_BUILD_SCL_DATA ON CACHE BOOL "Build PowerCommCore SCL data" FORCE)
    set(POWERCOMM_BUILD_XLSX ON CACHE BOOL "Build PowerCommCore XLSX" FORCE)
    set(POWERCOMM_BUILD_IEC103 OFF CACHE BOOL "Build PowerCommCore IEC103" FORCE)
    set(POWERCOMM_BUILD_IEC104 ON CACHE BOOL "Build PowerCommCore IEC104" FORCE)
    set(POWERCOMM_BUILD_MODBUS ON CACHE BOOL "Build PowerCommCore Modbus" FORCE)
    set(POWERCOMM_BUILD_FILETRANSFER OFF CACHE BOOL
        "Build PowerCommCore file transfer" FORCE)
    set(POWERCOMM_BUILD_IEC61850 ON CACHE BOOL "Build PowerCommCore IEC61850" FORCE)
    set(POWERCOMM_BUILD_IEC61850_CLIENT ON CACHE BOOL
        "Build PowerCommCore IEC61850 client" FORCE)
    set(POWERCOMM_BUILD_IEC61850_SERVER ON CACHE BOOL
        "Build PowerCommCore IEC61850 server" FORCE)
    set(POWERCOMM_IEC61850_SERVER_BACKEND "LIBIEC61850" CACHE STRING
        "IEC 61850 server backend" FORCE)
    set(POWERCOMM_BUILD_GOOSE OFF CACHE BOOL "Build PowerCommCore GOOSE" FORCE)
    add_subdirectory("${POWERCOMMCORE_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/powercommcore" EXCLUDE_FROM_ALL)
else()
    find_package(PowerCommCore CONFIG REQUIRED COMPONENTS Data SclData IEC104 IEC61850Client IEC61850Server Modbus)
endif()

include(cmake/libredwg.cmake)
powercommtools_add_libredwg()

add_subdirectory(src)
if(TARGET powercommtools)
    add_dependencies(powercommtools dwg2dxf)
endif()

set(_powercommtools_gui_targets)
foreach(_target IN ITEMS powercommtools powercomm104 powercomm104test powercomm61850 powercommmodbus)
    if(TARGET ${_target})
        list(APPEND _powercommtools_gui_targets ${_target})
    endif()
endforeach()

foreach(_target IN LISTS _powercommtools_gui_targets)
    install(TARGETS ${_target}
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

    # Keep every installed executable runnable, including its Qt and QML imports.
    qt_generate_deploy_qml_app_script(
        TARGET ${_target}
        OUTPUT_SCRIPT _deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
        DEPLOY_USER_QML_MODULES_ON_UNSUPPORTED_PLATFORM
    )
    install(SCRIPT ${_deploy_script})
endforeach()
unset(_powercommtools_gui_targets)

if(POWERCOMMTOOLS_BUILD_TESTS)
    include(CTest)
    add_subdirectory(tests EXCLUDE_FROM_ALL)
endif()
