cmake_minimum_required(VERSION 3.21)
project(freesbee-jails VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Core library
set(JAILS_CORE_SOURCES
    src/jail_types.h
    src/jail_parsers.h
    src/jail_parsers.cpp
    src/backend/jail_backend.h
    src/backend/demo_backend.h
    src/backend/demo_backend.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    list(APPEND JAILS_CORE_SOURCES
        src/backend/freebsd_backend.h
        src/backend/freebsd_backend.cpp
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND JAILS_CORE_SOURCES
        src/backend/linux_backend.h
        src/backend/linux_backend.cpp
    )
endif()

add_library(jails_core STATIC ${JAILS_CORE_SOURCES})
target_include_directories(jails_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(jails_core PUBLIC Qt6::Core)

if(BUILD_TESTING)
    add_executable(test_jails tests/test_jails.cpp)
    target_link_libraries(test_jails PRIVATE jails_core)
    add_test(NAME jails_core COMMAND test_jails)
endif()

# ---------------------------------------------------------------- FreesbeeUI
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-jails
    src/main.cpp
    src/jails_controller.h
    src/jails_controller.cpp
)

set(JAILS_QML_FILES
    qml/Main.qml
    qml/JailsView.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS JAILS_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

qt_add_qml_module(freesbee-jails
    URI Freesbee.Jails
    VERSION 1.0
    DEPENDENCIES TARGET FreesbeeUI TARGET Mahina
    QML_FILES ${JAILS_QML_FILES}
    RESOURCES
        assets/icons/freesbee-jails.svg
)

target_include_directories(freesbee-jails PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-jails PRIVATE
    JAILS_VERSION="${PROJECT_VERSION}"
    JAILS_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    JAILS_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-jails/translations"
)

target_link_libraries(freesbee-jails PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    jails_core
)

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-jails RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-jails.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-jails.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
