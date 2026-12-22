# Match cmake --fresh without requiring CMake 3.24. Recreate configuration only
# when an MSVC update has removed a compiler recorded by a previous build.
if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    message(FATAL_ERROR "BUILD_DIR is required")
endif()
set(_cache_file "${BUILD_DIR}/CMakeCache.txt")
set(_compiler_entries)
if(EXISTS "${_cache_file}")
    file(STRINGS "${_cache_file}" _compiler_entries
        REGEX "^CMAKE_(C|CXX)_COMPILER:[^=]*=")
endif()

# Visual Studio may store compiler paths only in these generated files. A
# dependency can load stale C metadata even when the top-level CXX compiler is
# valid and CMakeCache.txt contains no C compiler entry. Parse, do not execute,
# the generated files; only the compiler path declarations are relevant here.
file(GLOB _compiler_files LIST_DIRECTORIES FALSE
    "${BUILD_DIR}/CMakeFiles/*/CMakeCCompiler.cmake"
    "${BUILD_DIR}/CMakeFiles/*/CMakeCXXCompiler.cmake")
foreach(_compiler_file IN LISTS _compiler_files)
    file(STRINGS "${_compiler_file}" _compiler_definitions
        REGEX "^set\\(CMAKE_(C|CXX)_COMPILER[ \t]+")
    foreach(_definition IN LISTS _compiler_definitions)
        if(_definition MATCHES "^set\\(CMAKE_(C|CXX)_COMPILER[ \t]+\"([^\"]*)\"\\)")
            list(APPEND _compiler_entries
                "CMAKE_${CMAKE_MATCH_1}_COMPILER:FILEPATH=${CMAKE_MATCH_2}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES _compiler_entries)

set(_reset_cache FALSE)
foreach(_entry IN LISTS _compiler_entries)
    string(REGEX REPLACE "^[^=]*=" "" _compiler "${_entry}")
    if(_compiler STREQUAL "" OR NOT EXISTS "${_compiler}" OR IS_DIRECTORY "${_compiler}")
        message(STATUS "Cached compiler is no longer available: ${_compiler}")
        set(_reset_cache TRUE)
    endif()
endforeach()

if(_reset_cache)
    message(STATUS "Recreating CMake configuration for the installed MSVC toolchain")
    if(EXISTS "${_cache_file}")
        configure_file("${_cache_file}" "${BUILD_DIR}/CMakeCache.beforecompilerreset.txt" COPYONLY)
    endif()
    file(REMOVE "${_cache_file}")
    file(REMOVE_RECURSE "${BUILD_DIR}/CMakeFiles")
    if(EXISTS "${_cache_file}" OR EXISTS "${BUILD_DIR}/CMakeFiles")
        message(FATAL_ERROR "Cannot remove stale CMake configuration in ${BUILD_DIR}")
    endif()
endif()
