cmake_minimum_required(VERSION 3.22)
project(PowerCommTools VERSION 0.1.0 DESCRIPTION "Desktop tools for power communication engineering" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(POWERCOMMTOOLS_BUILD_TESTS "Build PowerCommTools tests" OFF)
option(POWERCOMMTOOLS_BUILD_SUITE "Build the complete PowerCommTools application" ON)
option(POWERCOMMTOOLS_BUILD_IEC104_APP "Build the standalone PowerComm104 application" ON)
option(POWERCOMMTOOLS_BUILD_IEC61850_APP "Build the standalone PowerComm61850 application" ON)
option(POWERCOMMTOOLS_BUILD_MODBUS_APP "Build the standalone PowerCommModbus application" ON)

# --- Simplified source directory defaults (legacy migration cleaned up 2026-09-23) ---
# Previous logic handled migration from ../powercommfoundation and ../powercommcore
# and third_party/libredwg/source. Now that migration is complete, defaults are
# direct and user can override via -D flags. Old cached values will be reset on
# clean configure.
set(POWERCOMM_FRAMEWORK_SOURCE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../powercommframework" CACHE PATH
    "PowerCommFramework source directory")
set(POWERCOMM_FOUNDATION_SOURCE_DIR
    "${POWERCOMM_FRAMEWORK_SOURCE_DIR}/foundation" CACHE PATH
    "PowerCommFoundation source directory")
set(POWERCOMMCORE_SOURCE_DIR
    "${POWERCOMM_FRAMEWORK_SOURCE_DIR}/core" CACHE PATH
    "PowerCommCore source directory")
set(POWERCOMM_LIBREDWG_SOURCE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/libredwg" CACHE PATH
    "Vendored LibreDWG source directory")

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Developer convenience for the repository's known Windows workstation. CI and
# other machines should pass CMAKE_PREFIX_PATH or Qt6_DIR explicitly.
# Kept but moved to CMakePresets.json in future.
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
foreach(_target IN ITEMS powercommtools powercomm104 powercomm61850 powercommmodbus)
    if(TARGET ${_target})
        list(APPEND _powercommtools_gui_targets ${_target})
    endif()
endforeach()

foreach(_target IN LISTS _powercommtools_gui_targets)
    install(TARGETS ${_target}
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

    # Keep every installed executable runnable, including its Qt and QML imports.
    # Windows 上不随包附带 VC 运行库安装程序（目标机系统已提供 MSVC 运行库），
    # 避免把 vc_redist.x64.exe 复制进安装目录。
    set(_deploy_extra_options)
    if(WIN32)
        list(APPEND _deploy_extra_options NO_COMPILER_RUNTIME)
    endif()
    qt_generate_deploy_qml_app_script(
        TARGET ${_target}
        OUTPUT_SCRIPT _deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
        DEPLOY_USER_QML_MODULES_ON_UNSUPPORTED_PLATFORM
        ${_deploy_extra_options}
    )
    install(SCRIPT ${_deploy_script})
endforeach()
unset(_deploy_extra_options)
unset(_powercommtools_gui_targets)

if(WIN32)
    # windeployqt 只会把 Qt 运行时 DLL 放在可执行文件旁边。安装完成后统一移动到
    # <prefix>/lib，可执行文件依靠 PATH 中的该目录加载，install/bin 只保留程序本身。
    # 该目录由 build.bat/安装说明负责加入用户 PATH。
    install(CODE "
        set(_bin_dir \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}\")
        set(_lib_dir \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}\")
        file(GLOB _deployed_dlls \"\${_bin_dir}/*.dll\")
        if(_deployed_dlls)
            file(MAKE_DIRECTORY \"\${_lib_dir}\")
            foreach(_dll IN LISTS _deployed_dlls)
                get_filename_component(_dll_name \"\${_dll}\" NAME)
                file(RENAME \"\${_dll}\" \"\${_lib_dir}/\${_dll_name}\")
            endforeach()
            file(GLOB _lib_dlls \"\${_lib_dir}/*.dll\")
            list(LENGTH _lib_dlls _lib_dll_count)
            message(STATUS \"已整理 Qt 运行时库：\${_lib_dll_count} 个 DLL 位于 \${_lib_dir}\")
        endif()
    ")
endif()

if(POWERCOMMTOOLS_BUILD_TESTS)
    include(CTest)
    add_subdirectory(tests EXCLUDE_FROM_ALL)
endif()
