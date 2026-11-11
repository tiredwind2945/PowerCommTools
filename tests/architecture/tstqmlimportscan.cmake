include("${PROJECT_ROOT}/cmake/qmlimportscan.cmake")

set(_scan_dir "${TEST_DIR}/app")
set(_legacy_dir "${TEST_DIR}/suite")
set(_scan_file "${_scan_dir}/.qt/qml_imports/example_build.cmake")
file(MAKE_DIRECTORY "${_scan_dir}/.qt/qml_imports" "${_legacy_dir}")
file(REMOVE "${_legacy_dir}/qml/qmldir")

# A scan from before the directory move must be regenerated.
file(WRITE "${_scan_file}" "NAME;QML;PATH;${_legacy_dir}/QML;PLUGIN;old;\n")
powercommtools_invalidate_legacy_qml_scan(example "${_scan_dir}" "${_legacy_dir}")
if(EXISTS "${_scan_file}")
    message(FATAL_ERROR "Stale scan was retained")
endif()

# A valid scan and a missing scan are left alone.
file(WRITE "${_scan_file}" "NAME;QML;PATH;${TEST_DIR}/qt/QML;\n")
powercommtools_invalidate_legacy_qml_scan(example "${_scan_dir}" "${_legacy_dir}")
if(NOT EXISTS "${_scan_file}")
    message(FATAL_ERROR "Valid scan was removed")
endif()
powercommtools_invalidate_legacy_qml_scan(missing "${_scan_dir}" "${_legacy_dir}")

# An existing module index makes a matching scan valid.
file(MAKE_DIRECTORY "${_legacy_dir}/qml")
file(WRITE "${_legacy_dir}/qml/qmldir" "module example\n")
file(WRITE "${_scan_file}" "NAME;QML;PATH;${_legacy_dir}/QML;PLUGIN;existing;\n")
powercommtools_invalidate_legacy_qml_scan(example "${_scan_dir}" "${_legacy_dir}")
if(NOT EXISTS "${_scan_file}")
    message(FATAL_ERROR "Scan for an existing module was removed")
endif()
file(REMOVE "${_legacy_dir}/qml/qmldir")
