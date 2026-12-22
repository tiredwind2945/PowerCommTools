cmake_minimum_required(VERSION 3.22)

set(repo "${TEST_DIR}/repository")
set(build_dir "${repo}/.build/windows-msvc-release")
set(install_dir "${TEST_DIR}/install")
file(REMOVE_RECURSE "${repo}" "${install_dir}")
file(MAKE_DIRECTORY "${repo}/cmake")
file(COPY "${PROJECT_ROOT}/cmake/windowsbuildcache.cmake" DESTINATION "${repo}/cmake")

# The fixture stops at the decoder check before Qt deployment. A real static
# library models a cached build product that must be rebuilt after recovery.
set(presets [=[
{
  "version": 3,
  "configurePresets": [{
    "name": "windows-msvc-release",
    "generator": "@TEST_GENERATOR@",
    "binaryDir": "${sourceDir}/.build/windows-msvc-release"
  }],
  "buildPresets": [{
    "name": "windows-msvc-release",
    "configurePreset": "windows-msvc-release",
    "configuration": "Release"
  }]
}
]=])
string(CONFIGURE "${presets}" presets @ONLY)
file(WRITE "${repo}/CMakePresets.json" "${presets}")
file(WRITE "${repo}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.22)
project(PackageCacheProbe LANGUAGES CXX)
if(EXISTS "${CMAKE_BINARY_DIR}/CMakeFiles/previous/CMakeCCompiler.cmake")
    message(FATAL_ERROR "Stale compiler metadata reached the packaging configure")
endif()
add_library(powercommtools STATIC probe.cpp)
set_target_properties(powercommtools PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    OUTPUT_NAME "probe" PREFIX "" SUFFIX ".lib")
foreach(app IN ITEMS powercomm104 powercomm61850 powercommmodbus powercomm103 powercommfiles powercommnetwork)
    add_custom_target(${app})
endforeach()
file(WRITE "${CMAKE_BINARY_DIR}/install-marker.txt" "configured and installed\n")
install(FILES "${CMAKE_BINARY_DIR}/install-marker.txt" DESTINATION .)
]=])
file(WRITE "${repo}/probe.cpp" "int probe() { return 0; }\n")
set(original_cache "PACKAGING_FIXTURE:STRING=previous configuration\n")
file(WRITE "${build_dir}/CMakeCache.txt" "${original_cache}")
file(WRITE "${build_dir}/CMakeFiles/previous/CMakeCCompiler.cmake"
    "set(CMAKE_C_COMPILER \"${repo}/removed toolset/cl.exe\")\n")

if(CMAKE_HOST_WIN32)
    get_filename_component(cmake_bin "${CMAKE_COMMAND}" DIRECTORY)
    set(ENV{PATH} "${cmake_bin};$ENV{PATH}")
else()
    file(MAKE_DIRECTORY "${TEST_DIR}/bin")
    file(CREATE_LINK "${CMAKE_COMMAND}" "${TEST_DIR}/bin/cmake.exe" SYMBOLIC)
    set(ENV{PATH} "${TEST_DIR}/bin:$ENV{PATH}")
endif()
function(checkPackageRecovery original_cache)
    file(REMOVE "${install_dir}/install-marker.txt")
    execute_process(COMMAND "${POWERSHELL}" -NoProfile -ExecutionPolicy Bypass
            -File "${PROJECT_ROOT}/packaging/package_standalone_windows.ps1"
            -Build -RequireCompleteSuite -CompressionLevel 9 -Jobs 1
            -RepoRoot "${repo}" -InstallDir "${install_dir}"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result STREQUAL "1" OR NOT error MATCHES "Installed LibreDWG runtime not found"
            OR NOT EXISTS "${install_dir}/install-marker.txt")
        message(FATAL_ERROR "Release packaging did not reach staging after configure and install:\n${output}\n${error}")
    endif()
    file(READ "${build_dir}/CMakeCache.beforecompilerreset.txt" backup)
    if(NOT backup STREQUAL original_cache)
        message(FATAL_ERROR "Release packaging did not back up the original cache")
    endif()
    if(EXISTS "${build_dir}/.toolchain-clean-required")
        message(FATAL_ERROR "Release packaging retained the cleanup marker after a successful build")
    endif()
endfunction()

checkPackageRecovery("${original_cache}")

# Simulate a cached linker from a removed toolset while the active compiler is
# still valid. The old library will be reused by a normal incremental build.
set(old_linker "${repo}/removed toolset/link.exe")
file(READ "${build_dir}/CMakeCache.txt" cache)
string(REGEX REPLACE "\nCMAKE_LINKER:[^\n]*" "" cache "${cache}")
string(APPEND cache "\nCMAKE_LINKER:FILEPATH=${old_linker}\n")
file(WRITE "${build_dir}/CMakeCache.txt" "${cache}")
set(library "${build_dir}/probe.lib")
file(WRITE "${library}" "old-toolset library\n")

checkPackageRecovery("${cache}")
file(READ "${library}" product_prefix LIMIT 8)
if(NOT product_prefix STREQUAL "!<arch>\n")
    message(FATAL_ERROR "Release packaging reused the library built with the old toolset")
endif()
