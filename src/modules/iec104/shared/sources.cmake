set(powercommtools_iec104shared_sources
    ${CMAKE_CURRENT_LIST_DIR}/iec104clipboard.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104clipboard.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104connectionvalidation.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104connectionvalidation.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104corecontract.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104corecontract.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104languagenotifier.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104languagenotifier.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104logrecords.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104logrecords.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104qualityflags.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104qualityflags.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104settings.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104settings.h
    ${CMAKE_CURRENT_LIST_DIR}/iec104tablelayoutstore.cpp
    ${CMAKE_CURRENT_LIST_DIR}/iec104tablelayoutstore.h
)

set(powercommtools_iec104shared_qml_types
    ${CMAKE_CURRENT_LIST_DIR}/iec104tablelayoutstoreqmltypes.h
)

set(powercommtools_iec104shared_qml_files
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ErrorLabel.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104SidebarToggle.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104StatusPill.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104TableCopyMenu.qml
    ${CMAKE_CURRENT_LIST_DIR}/Iec104ValueCell.qml
)
foreach(_qml IN LISTS powercommtools_iec104shared_qml_files)
    get_filename_component(_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_name}")
endforeach()
