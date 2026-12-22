# Exercise actual compiler initialization, including C enabled by a dependency
# after the top-level CXX project, matching the application/Core build layout.
set(source_dir "${TEST_DIR}/source")
set(build_dir "${TEST_DIR}/build")
file(REMOVE_RECURSE "${build_dir}")
file(MAKE_DIRECTORY "${source_dir}/dependency")
file(WRITE "${source_dir}/CMakeLists.txt"
    "cmake_minimum_required(VERSION 3.22)\nproject(CompilerReconfigure LANGUAGES CXX)\nadd_subdirectory(dependency)\n")
file(WRITE "${source_dir}/dependency/CMakeLists.txt"
    "project(CompilerDependency LANGUAGES C CXX)\n")
set(configure_command "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}" -G "${TEST_GENERATOR}")
if(TEST_PLATFORM)
    list(APPEND configure_command -A "${TEST_PLATFORM}")
endif()
if(TEST_TOOLSET)
    list(APPEND configure_command -T "${TEST_TOOLSET}")
endif()
execute_process(COMMAND ${configure_command}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Initial compiler configuration failed: ${output}${error}")
endif()

# Visual Studio can retain a compiler only in generated language metadata,
# without a CMAKE_C_COMPILER entry in CMakeCache.txt.
set(compiler_file "${build_dir}/CMakeFiles/${CMAKE_VERSION}/CMakeCCompiler.cmake")
file(READ "${compiler_file}" compiler_info)
set(removed_compiler "${TEST_DIR}/removed tools (x64)/cl.exe")
string(REGEX REPLACE "set\\(CMAKE_C_COMPILER \"[^\"]*\"\\)"
    "set(CMAKE_C_COMPILER \"${removed_compiler}\")" compiler_info "${compiler_info}")
string(FIND "${compiler_info}" "${removed_compiler}" removed_index)
if(removed_index EQUAL -1 OR EXISTS "${removed_compiler}")
    message(FATAL_ERROR "Failed to prepare a stale C compiler in generated metadata")
endif()
file(WRITE "${compiler_file}" "${compiler_info}")
file(READ "${build_dir}/CMakeCache.txt" cache)
file(STRINGS "${build_dir}/CMakeCache.txt" compiler_entries REGEX "^CMAKE_C_COMPILER:")
foreach(entry IN LISTS compiler_entries)
    string(REPLACE "//C compiler\n${entry}\n" "" cache "${cache}")
endforeach()
file(WRITE "${build_dir}/CMakeCache.txt" "${cache}")
file(STRINGS "${build_dir}/CMakeCache.txt" compiler_entries REGEX "^CMAKE_C_COMPILER:")
if(compiler_entries)
    message(FATAL_ERROR "The regression fixture must not retain a cached C compiler entry")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${build_dir}"
        -P "${PROJECT_ROOT}/cmake/windowsbuildcache.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Compiler metadata recovery failed: ${output}${error}")
endif()
execute_process(COMMAND ${configure_command}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Reconfiguration with a stale C compiler in language metadata failed: ${output}${error}")
endif()
file(READ "${compiler_file}" restored_info)
string(FIND "${restored_info}" "${removed_compiler}" removed_index)
if(NOT removed_index EQUAL -1)
    message(FATAL_ERROR "Reconfiguration retained the removed C compiler")
endif()
