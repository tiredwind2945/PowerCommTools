function(powercommtools_add_libredwg)
    if(NOT EXISTS "${POWERCOMM_LIBREDWG_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "Vendored LibreDWG source not found: ${POWERCOMM_LIBREDWG_SOURCE_DIR}")
    endif()

    # PowerCommTools only needs the standalone DWG-to-DXF reader. Keep the
    # library private and static so the application continues to invoke the
    # converter across a process boundary without shipping extra runtime DLLs.
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_TESTING OFF)
    set(DISABLE_WERROR ON)
    set(ENABLE_LTO OFF)
    set(LIBREDWG_DISABLE_JSON ON)
    set(LIBREDWG_DISABLE_WRITE ON)
    set(LIBREDWG_LIBONLY OFF)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release)
    endif()

    add_subdirectory("${POWERCOMM_LIBREDWG_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/libredwg" EXCLUDE_FROM_ALL)
    if(NOT TARGET dwg2dxf)
        message(FATAL_ERROR "Vendored LibreDWG did not define the dwg2dxf target")
    endif()

    if(TARGET libredwg)
        set(_libredwg_target libredwg)
    else()
        set(_libredwg_target redwg)
    endif()
    if(MSVC)
        target_compile_options(${_libredwg_target} PRIVATE /W0)
        target_compile_options(dwg2dxf PRIVATE /W0)
    else()
        target_compile_options(${_libredwg_target} PRIVATE -w)
        target_compile_options(dwg2dxf PRIVATE -w)
    endif()
    unset(_libredwg_target)

    if(CMAKE_CONFIGURATION_TYPES)
        foreach(_config IN LISTS CMAKE_CONFIGURATION_TYPES)
            string(TOUPPER "${_config}" _config_upper)
            set_target_properties(dwg2dxf PROPERTIES
                "RUNTIME_OUTPUT_DIRECTORY_${_config_upper}"
                    "${CMAKE_BINARY_DIR}/${_config}/libexec/libredwg")
        endforeach()
    else()
        set_target_properties(dwg2dxf PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY
                "${CMAKE_BINARY_DIR}/libexec/libredwg")
    endif()

    if(POWERCOMMTOOLS_BUILD_SUITE)
        install(TARGETS dwg2dxf
            RUNTIME DESTINATION "${CMAKE_INSTALL_LIBEXECDIR}/libredwg")
    endif()
endfunction()
