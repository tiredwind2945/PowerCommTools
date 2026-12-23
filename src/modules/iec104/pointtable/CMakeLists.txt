include(sources.cmake)
add_library(powercommtools_iec104pointtable STATIC iec104pointimporter.cpp iec104pointimporter.h)
target_include_directories(powercommtools_iec104pointtable PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec104pointtable
    PUBLIC Qt6::Core Qt6::Concurrent powercommtools_iec104shared
    PRIVATE PowerComm::Data)

set(_pointtable_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../../resources/pointtables")
qt_add_resources(powercommtools_iec104pointtable iec104pointtables
    PREFIX "/iec104"
    BASE "${_pointtable_dir}"
    FILES "${_pointtable_dir}/iec104example.csv")
