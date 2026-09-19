include(sources.cmake)
add_library(powercommtools_iec104pointtable STATIC iec104pointimporter.cpp iec104pointimporter.h)
target_include_directories(powercommtools_iec104pointtable PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(powercommtools_iec104pointtable
    PUBLIC Qt6::Core Qt6::Concurrent powercommtools_iec104shared
    PRIVATE PowerComm::Data)
