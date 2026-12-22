# Match cmake --fresh without requiring CMake 3.24. Recreate configuration only
# when a tool recorded by a previous build is no longer available.
if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    message(FATAL_ERROR "BUILD_DIR is required")
endif()
set(_cache_file "${BUILD_DIR}/CMakeCache.txt")
set(_tool_names "CMAKE_(C_COMPILER|CXX_COMPILER|AR|LINKER)")
set(_tool_entries)
if(EXISTS "${_cache_file}")
    file(STRINGS "${_cache_file}" _tool_entries REGEX "^${_tool_names}:[^=]*=")
endif()

# Visual Studio may store tool paths only in these generated files. Read just
# the path declarations without loading the generated configuration into this script.
file(GLOB _compiler_files LIST_DIRECTORIES FALSE
    "${BUILD_DIR}/CMakeFiles/*/CMakeCCompiler.cmake"
    "${BUILD_DIR}/CMakeFiles/*/CMakeCXXCompiler.cmake")
foreach(_compiler_file IN LISTS _compiler_files)
    file(STRINGS "${_compiler_file}" _tool_definitions
        REGEX "^set\\(${_tool_names}[ \t]+")
    foreach(_definition IN LISTS _tool_definitions)
        if(_definition MATCHES "^set\\(${_tool_names}[ \t]+\"([^\"]*)\"\\)")
            list(APPEND _tool_entries "CMAKE_${CMAKE_MATCH_1}:FILEPATH=${CMAKE_MATCH_2}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES _tool_entries)

set(_reset_cache FALSE)
foreach(_entry IN LISTS _tool_entries)
    string(REGEX MATCH "^([^:]+):[^=]*=(.*)$" _match "${_entry}")
    set(_name "${CMAKE_MATCH_1}")
    set(_path "${CMAKE_MATCH_2}")
    # Only check AR and LINKER when CMake recorded a concrete path.
    if(NOT _name MATCHES "_COMPILER$" AND NOT IS_ABSOLUTE "${_path}")
        continue()
    endif()
    if(_path STREQUAL "" OR NOT EXISTS "${_path}" OR IS_DIRECTORY "${_path}")
        message(STATUS "Cached ${_name} is no longer available: ${_path}")
        set(_reset_cache TRUE)
    endif()
endforeach()

if(_reset_cache)
    message(STATUS "Recreating CMake configuration for the installed MSVC toolchain")
    if(EXISTS "${_cache_file}")
        configure_file("${_cache_file}" "${BUILD_DIR}/CMakeCache.beforecompilerreset.txt" COPYONLY)
    endif()
    # Objects and libraries built by the old toolset may still appear current
    # after reconfiguration. Keep this marker across failed or interrupted builds.
    file(WRITE "${BUILD_DIR}/.toolchain-clean-required" "")
    file(REMOVE "${_cache_file}")
    file(REMOVE_RECURSE "${BUILD_DIR}/CMakeFiles")
    if(EXISTS "${_cache_file}" OR EXISTS "${BUILD_DIR}/CMakeFiles")
        message(FATAL_ERROR "Cannot remove stale CMake configuration in ${BUILD_DIR}")
    endif()
endif()
