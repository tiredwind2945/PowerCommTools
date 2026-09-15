find_package(Qt6 6.10 REQUIRED COMPONENTS Test)

add_subdirectory(settings)
add_subdirectory(communicationlog)
add_subdirectory(iec61850)
add_subdirectory(network)
add_subdirectory(fileanalysis)
add_subdirectory(iec104client)
add_subdirectory(modbus)
add_subdirectory(application)
add_subdirectory(applicationlogging)

# Keep the additional host's generated qmldir resource in its own build directory.
add_subdirectory(iec104server)
add_subdirectory(controls)
add_subdirectory(language)
