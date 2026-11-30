cmake_minimum_required(VERSION 3.16)

project(focuspath VERSION 0.1.0 LANGUAGES C CXX)

set(FOCUSPATH_APP_ID io.github.alihaydarsucu.FocusPath)

# ================== C++ ==================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Export compile commands for IDE IntelliSense
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ================== Qt ==================
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Svg DBus)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Svg DBus)
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS SvgWidgets)
endif()

# ================== nlohmann/json ==================
# Header-only. Prefer the distro package (nlohmann-json3-dev); otherwise fetch
# the pinned single-header release so a fresh clone still builds.
find_package(nlohmann_json 3.2 QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    FetchContent_Declare(nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(nlohmann_json)
endif()

# ================== X11 ==================
find_package(X11 REQUIRED)

# ================== Wayland ==================
# wlr-foreign-toplevel-management tells FocusPath the focused window on
# Hyprland, Sway, niri, river, labwc, Wayfire and other wlroots-style
# compositors. The protocol XML is vendored in protocols/.
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

set(WLR_TOPLEVEL_XML ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-foreign-toplevel-management-unstable-v1.xml)
set(WLR_TOPLEVEL_HEADER ${CMAKE_CURRENT_BINARY_DIR}/generated/wlr-foreign-toplevel-management-unstable-v1-client-protocol.h)
set(WLR_TOPLEVEL_CODE ${CMAKE_CURRENT_BINARY_DIR}/generated/wlr-foreign-toplevel-management-unstable-v1-protocol.c)
add_custom_command(
    OUTPUT ${WLR_TOPLEVEL_HEADER} ${WLR_TOPLEVEL_CODE}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/generated
    COMMAND ${WAYLAND_SCANNER} client-header ${WLR_TOPLEVEL_XML} ${WLR_TOPLEVEL_HEADER}
    COMMAND ${WAYLAND_SCANNER} private-code ${WLR_TOPLEVEL_XML} ${WLR_TOPLEVEL_CODE}
    DEPENDS ${WLR_TOPLEVEL_XML}
    VERBATIM)

# ================== SOURCES ==================
# ================== CORE LIBRARY ==================
# Tracking, log parsing and analysis. No widgets, so it can be exercised by
# the headless check in tests/ as well as by the app.
add_library(focuspath_core STATIC
    src/core/AppPaths.h
    src/core/AppCatalog.cpp
    src/core/AppCatalog.h
    src/core/FocusSource.cpp
    src/core/FocusSource.h
    src/core/X11FocusSource.cpp
    src/core/X11FocusSource.h
    src/core/GnomeShellFocusSource.cpp
    src/core/GnomeShellFocusSource.h
    src/core/KWinFocusSource.cpp
    src/core/KWinFocusSource.h
    src/core/WlrFocusSource.cpp
    src/core/WlrFocusSource.h
    ${WLR_TOPLEVEL_HEADER}
    ${WLR_TOPLEVEL_CODE}
    src/core/WindowTracker.cpp
    src/core/WindowTracker.hpp
    src/core/SystemController.cpp
    src/core/SystemController.hpp
    src/core/Workflow.cpp
    src/core/Workflow.h
    src/core/LogParser.cpp
    src/core/LogParser.hpp
    src/core/AttentionAnalyzer.cpp
    src/core/AttentionAnalyzer.hpp
    src/core/AppUsageAnalyzer.cpp
    src/core/AppUsageAnalyzer.hpp
    src/core/EfficiencyMeter.cpp
    src/core/EfficiencyMeter.hpp
    src/core/SessionReport.cpp
    src/core/SessionReport.h
    src/core/TrackerExtension.cpp
    src/core/TrackerExtension.h
    src/core/DesktopIntegration.cpp
    src/core/DesktopIntegration.h
)
configure_file(src/core/AppInfo.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/AppInfo.h @ONLY)
target_include_directories(focuspath_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_BINARY_DIR}/generated
    PRIVATE ${X11_INCLUDE_DIR}
)
target_link_libraries(focuspath_core
    PUBLIC Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::DBus nlohmann_json::nlohmann_json
    PRIVATE ${X11_LIBRARIES} PkgConfig::WAYLAND_CLIENT
)

# ================== APP ==================
set(PROJECT_SOURCES
    src/main.cpp

    src/ui/Theme.h
    src/ui/IconProvider.cpp
    src/ui/IconProvider.h
    src/ui/HeaderBar.cpp
    src/ui/HeaderBar.h
    src/ui/Sidebar.cpp
    src/ui/Sidebar.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/SummaryCard.cpp
    src/ui/SummaryCard.h
    src/ui/WeeklyBarChart.cpp
    src/ui/WeeklyBarChart.h
    src/ui/PeriodNavigator.cpp
    src/ui/PeriodNavigator.h
    src/ui/FocusHeatmap.cpp
    src/ui/FocusHeatmap.h
    src/ui/ProgressRing.cpp
    src/ui/ProgressRing.h
    src/ui/DashboardPage.cpp
    src/ui/DashboardPage.h
    src/ui/WorkflowSetupPage.cpp
    src/ui/WorkflowSetupPage.h
    src/ui/CustomSlider.cpp
    src/ui/CustomSlider.h
    src/ui/EmojiSelector.cpp
    src/ui/EmojiSelector.h
    src/ui/InputWindow.cpp
    src/ui/InputWindow.h
    src/ui/OutputWindow.cpp
    src/ui/OutputWindow.h
    src/ui/WorkflowPage.cpp
    src/ui/WorkflowPage.h
    src/ui/ResultPage.cpp
    src/ui/ResultPage.h
    src/ui/TemplatesPage.cpp
    src/ui/TemplatesPage.h
    src/ui/HistoryPage.cpp
    src/ui/HistoryPage.h
    src/ui/WorkflowCard.cpp
    src/ui/WorkflowCard.h

    src/ui/ReportCharts.cpp
    src/ui/ReportCharts.h
    src/ui/OnboardingPage.cpp
    src/ui/OnboardingPage.h
    src/ui/AboutDialog.cpp
    src/ui/AboutDialog.h
    src/ui/Language.cpp
    src/ui/Language.h

    resources.qrc
)

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_executable(focuspath ${PROJECT_SOURCES})
else()
    add_executable(focuspath ${PROJECT_SOURCES})
endif()

target_include_directories(focuspath PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

target_link_libraries(focuspath PRIVATE
    focuspath_core
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
)
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    target_link_libraries(focuspath PRIVATE Qt${QT_VERSION_MAJOR}::SvgWidgets)
endif()

# ================== TRANSLATIONS ==================
# English is the source language; focuspath_en.ts only holds its plural forms
# ("%n session(s)"). Both are compiled into the binary under :/i18n/. Refresh it after changing UI text with
#   cmake --build build --target update_translations
find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
get_target_property(FOCUSPATH_CORE_SOURCES focuspath_core SOURCES)
qt_add_translations(focuspath
    TS_FILES translations/focuspath_tr.ts translations/focuspath_en.ts
    SOURCES ${PROJECT_SOURCES} ${FOCUSPATH_CORE_SOURCES}
    RESOURCE_PREFIX /i18n
    LUPDATE_OPTIONS -no-obsolete -locations none
)

# ================== CHECKS ==================
# tests/tracker_check.cpp drives the real tracking pipeline; see tests/README.md.
option(FOCUSPATH_BUILD_CHECKS "Build the headless tracking check" ON)
if(FOCUSPATH_BUILD_CHECKS)
    add_executable(focuspath_tracker_check tests/tracker_check.cpp)
    target_link_libraries(focuspath_tracker_check PRIVATE focuspath_core)
endif()

# ================== INSTALL ==================
include(GNUInstallDirs)
install(TARGETS focuspath
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES packaging/${FOCUSPATH_APP_ID}.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/${FOCUSPATH_APP_ID}.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES packaging/icons/${FOCUSPATH_APP_ID}.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
foreach(size 16 24 32 48 64 128 256 512)
    install(FILES packaging/icons/${size}x${size}/${FOCUSPATH_APP_ID}.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps)
endforeach()

# ================== PACKAGES ==================
# .deb for Debian, Ubuntu and Pardus: packaging/build-deb.sh, or
#   cmake --build build && cd build && cpack -G DEB
set(CPACK_PACKAGE_NAME focuspath)
set(CPACK_PACKAGE_VENDOR "FocusPath")
set(CPACK_PACKAGE_CONTACT "Ali Haydar Sucu <alihaydarsucu@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Focus session tracker that keeps everything on your computer")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/alihaydarsucu/FocusPath")
set(CPACK_PACKAGE_FILE_NAME "focuspath_${PROJECT_VERSION}_amd64")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION
"FocusPath times a focus session, notes which app has focus while it runs
and shows afterwards how much time went to the apps you meant to use.
It works on X11, on GNOME Wayland (with its small tracker extension), on KDE
Plasma and on Hyprland, Sway, niri and other wlroots-style compositors.
.
FocusPath does not collect data: it has no network code, no analytics and
no accounts. Sessions, logs and reports stay in ~/.local/share/FocusPath.")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Plugins are loaded at runtime, so dpkg-shlibdeps cannot see them: the X11
# platform plugin lives in qt6-qpa-plugins on Debian 12 and in libqt6gui6t64
# on Ubuntu 24.04.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins | libqt6gui6t64, libqt6svg6 | libqt6svg6t64")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland, qt6-translations-l10n")
include(CPack)
