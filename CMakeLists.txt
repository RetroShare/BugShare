# plugins/BugShare/CMakeLists.txt
cmake_minimum_required(VERSION 3.18)
project(BugSharePlugin)

if(NOT DEFINED QT_VERSION_MAJOR)
    find_package(Qt6 QUIET COMPONENTS Core)
    if(Qt6_FOUND)
        set(QT_VERSION_MAJOR 6)
    else()
        find_package(Qt5 COMPONENTS Core REQUIRED)
        set(QT_VERSION_MAJOR 5)
    endif()
endif()
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Widgets REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(BUGSHARE_SOURCES
    BugSharePlugin.cpp
    BugShareActivity.cpp
    BugShareFile.cpp
    BugShareIssue.cpp
    BugShareSharing.cpp
    BugShareStore.cpp
    services/p3BugShare.cpp
    services/rsBugShareItems.cpp
    gui/BugSharePage.cpp
    gui/BugShareActivityView.cpp
    gui/BugShareAssigneeChooser.cpp
    gui/BugShareAvatars.cpp
    gui/BugShareBoard.cpp
    gui/BugShareCodeView.cpp
    gui/BugShareCommitGraph.cpp
    gui/BugShareDateChooser.cpp
    gui/BugShareEpicChooser.cpp
    gui/BugShareExchange.cpp
    gui/BugShareIndicators.cpp
    gui/BugShareIssueDialog.cpp
    gui/BugShareIssuePanel.cpp
    gui/BugShareIssueWindow.cpp
    gui/BugShareLabelChooser.cpp
    gui/BugShareLabels.cpp
    gui/BugShareLink.cpp
    gui/BugShareNavigation.cpp
    gui/BugShareNoticeBar.cpp
    gui/BugSharePopup.cpp
    gui/BugShareProjectDialog.cpp
    gui/BugShareRepositories.cpp
    gui/BugShareSettingsDialog.cpp
    gui/BugShareStatusColorsDialog.cpp
    gui/BugShareTimeline.cpp
    gui/BugShareUserNotify.cpp
)

set(BUGSHARE_HEADERS
    BugSharePlugin.h
    BugShareActivity.h
    BugShareFile.h
    BugShareIssue.h
    BugShareSharing.h
    BugShareStore.h
    interface/rsBugShare.h
    services/p3BugShare.h
    services/rsBugShareItems.h
    gui/BugSharePage.h
    gui/BugShareActivityView.h
    gui/BugShareAssigneeChooser.h
    gui/BugShareAvatars.h
    gui/BugShareBoard.h
    gui/BugShareCodeView.h
    gui/BugShareColors.h
    gui/BugShareCommitGraph.h
    gui/BugShareDateChooser.h
    gui/BugShareEpicChooser.h
    gui/BugShareExchange.h
    gui/BugShareIndicators.h
    gui/BugShareIssueDialog.h
    gui/BugShareIssuePanel.h
    gui/BugShareIssueWindow.h
    gui/BugShareLabelChooser.h
    gui/BugShareLabels.h
    gui/BugShareLink.h
    gui/BugShareNavigation.h
    gui/BugShareNoticeBar.h
    gui/BugSharePopup.h
    gui/BugShareProjectDialog.h
    gui/BugShareRepositories.h
    gui/BugShareSettings.h
    gui/BugShareSettingsDialog.h
    gui/BugShareStatusColorsDialog.h
    gui/BugShareTimeline.h
    gui/BugShareUserNotify.h
)

set(BUGSHARE_FORMS
    gui/BugSharePage.ui
    gui/BugShareIssueDialog.ui
    gui/BugShareIssuePanel.ui
    gui/BugShareProjectDialog.ui
)

set(BUGSHARE_RESOURCES
    BugShare_images.qrc
)

add_library(BugShare MODULE
    ${BUGSHARE_SOURCES}
    ${BUGSHARE_HEADERS}
    ${BUGSHARE_FORMS}
    ${BUGSHARE_RESOURCES}
)

# Version numbers are in bugshare_version.h.in; the git commit is read here.
set(BUGSHARE_GIT_REV 0000000)
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD")
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
                    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                    OUTPUT_VARIABLE BUGSHARE_GIT_HEAD OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET)
    # Git may refuse the folder (a clone owned by another user): the default stays.
    # Seven digits exactly: the number has to fit an int.
    if(BUGSHARE_GIT_HEAD MATCHES "^[0-9a-f]+$")
        string(SUBSTRING "${BUGSHARE_GIT_HEAD}" 0 7 BUGSHARE_GIT_REV)
    endif()
    # re-run CMake after a commit, pull or checkout
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                 "${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD" "${CMAKE_CURRENT_SOURCE_DIR}/.git/logs/HEAD")
endif()
# The template uses qmake's $$BUGSHARE_GIT_REV syntax
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/bugshare_version.h.in" BUGSHARE_VERSION_H)
string(REPLACE "$$BUGSHARE_GIT_REV" "${BUGSHARE_GIT_REV}" BUGSHARE_VERSION_H "${BUGSHARE_VERSION_H}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/bugshare_version.h.tmp" "${BUGSHARE_VERSION_H}")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/bugshare_version.h.tmp"
               "${CMAKE_CURRENT_BINARY_DIR}/bugshare_version.h" COPYONLY)

set_target_properties(BugShare PROPERTIES
    PREFIX "lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
    AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/gui"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Works from the super-project (add_subdirectory) and standalone, as long as
# the plugin lives in <root>/plugins/BugShare.
get_filename_component(RS_SUPERPROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

if(WIN32)
    target_compile_definitions(BugShare PRIVATE WINDOWS_SYS)

    # A Windows DLL must resolve every symbol at link time: link against
    # RetroShare itself (targets in the super-project, import libraries
    # of a RetroShare build tree when standalone).
    if(TARGET retroshare AND TARGET retroshare-gui)
        target_link_libraries(BugShare PRIVATE retroshare retroshare-gui)
    else()
        set(RS_BUILD_DIR "${RS_SUPERPROJECT_ROOT}/Build-cmake" CACHE PATH
            "RetroShare build directory to link against when building standalone")
        find_library(RS_LIBRETROSHARE_IMPLIB NAMES retroshare
                     HINTS "${RS_BUILD_DIR}/libretroshare" NO_DEFAULT_PATH)
        find_library(RS_GUI_IMPLIB NAMES retroshare-gui
                     HINTS "${RS_BUILD_DIR}/retroshare-gui" NO_DEFAULT_PATH)
        if(NOT RS_LIBRETROSHARE_IMPLIB OR NOT RS_GUI_IMPLIB)
            message(FATAL_ERROR
                "Standalone Windows build needs the import libraries of a built "
                "RetroShare. Looked in ${RS_BUILD_DIR} for libretroshare.dll.a and "
                "libretroshare-gui.dll.a. Build RetroShare first, or point "
                "-DRS_BUILD_DIR=<its build directory> at it.")
        endif()
        message(STATUS "BugShare: standalone Windows link against ${RS_BUILD_DIR}")
        target_link_libraries(BugShare PRIVATE "${RS_LIBRETROSHARE_IMPLIB}" "${RS_GUI_IMPLIB}")
    endif()
endif()

target_link_libraries(BugShare PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Widgets
)

target_compile_definitions(BugShare PRIVATE RS_NO_WARN_DEPRECATED)

# Must match the host build: RS_USE_CALENDAR adds a member to RsPlugInInterfaces
# (retroshare/rsplugin.h) before mGxsTunnels. A mismatch makes the plugin read
# the wrong pointer and crash at startup. ON by default, like libretroshare.
option(RS_USE_CALENDAR "Build against a RetroShare with the GXS Calendar service (default in CMake builds)" ON)
if(RS_USE_CALENDAR)
    target_compile_definitions(BugShare PRIVATE RS_USE_CALENDAR)
endif()

target_compile_options(BugShare PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall;-Wextra;-Wno-deprecated-declarations>
    $<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,15>>:-Wno-template-body>
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

target_include_directories(BugShare PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}   # generated bugshare_version.h
    ${RS_SUPERPROJECT_ROOT}/libretroshare/src
    ${RS_SUPERPROJECT_ROOT}/retroshare-gui/src
    ${RS_SUPERPROJECT_ROOT}/retroshare-gui/src/retroshare-gui
    ${RS_SUPERPROJECT_ROOT}/supportlibs/rapidjson/include
)

install(TARGETS BugShare DESTINATION lib/retroshare/plugins)
