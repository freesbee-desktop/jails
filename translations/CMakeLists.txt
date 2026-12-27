# Translations: one Qt Linguist file per language
# (translations/freesbee-jails_<lang>.ts), compiled to .qm files that
# freesbee-jails loads at startup. Needs Qt LinguistTools (qt6-tools on
# FreeBSD); without it, the app builds in English only.
#
# To refresh strings after editing sources:
#   cmake --build build --target jails_update_translations

find_package(Qt6 6.7 QUIET COMPONENTS LinguistTools)
if(NOT Qt6LinguistTools_FOUND)
    message(STATUS "freesbee-jails: Qt LinguistTools (6.7+) NOT found, building without translations")
    return()
endif()

set(jails_ts_files
    ${CMAKE_CURRENT_SOURCE_DIR}/freesbee-jails_pt_BR.ts
)

# Each platform compiles only its own backend; list both, so lupdate on one
# platform does not drop the other's strings.
qt_add_lupdate(
    SOURCE_TARGETS jails_core freesbee-jails
    SOURCES
        ${PROJECT_SOURCE_DIR}/src/backend/freebsd_backend.cpp
        ${PROJECT_SOURCE_DIR}/src/backend/linux_backend.cpp
    TS_FILES ${jails_ts_files}
    NO_GLOBAL_TARGET
    LUPDATE_TARGET jails_update_translations
    OPTIONS -no-obsolete -locations relative
)

qt_add_lrelease(
    TS_FILES ${jails_ts_files}
    QM_FILES_OUTPUT_VARIABLE jails_qm_files
    OPTIONS -silent
)

set_source_files_properties(${jails_qm_files} PROPERTIES GENERATED TRUE)
add_custom_target(jails_translations ALL DEPENDS ${jails_qm_files})
foreach(qm IN LISTS jails_qm_files)
    get_filename_component(name ${qm} NAME)
    add_custom_command(TARGET jails_translations POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${qm} ${CMAKE_BINARY_DIR}/translations/${name})
endforeach()

install(FILES ${jails_qm_files}
    DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee-jails/translations)
