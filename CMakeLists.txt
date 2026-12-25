cmake_minimum_required(VERSION 3.16)
# VERSION here is the single source of truth for Aura's version number.
# The release workflow (.github/workflows/release.yml) bumps this line
# automatically via semantic-release + @semantic-release/exec - see
# .releaserc.json. Don't hand-edit the number outside of a release;
# semantic-release derives it from Conventional Commits history.
project(aura VERSION 1.1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTS "Build unit tests" ON)

# --- Generated version header ------------------------------------------------
configure_file(
    ${CMAKE_SOURCE_DIR}/src/version.h.in
    ${CMAKE_BINARY_DIR}/generated/version.h
    @ONLY
)

# --- Platform detection for the gamma backend -------------------------------
set(GAMMA_SOURCES src/gamma/gamma_null.cpp)
set(COLOR_FILTER_SOURCES src/gamma/color_filter_null.cpp)

if(WIN32)
    list(APPEND GAMMA_SOURCES src/gamma/gamma_windows.cpp)
    # color_filter_null.cpp compiles only when !_WIN32, so on Windows we
    # swap it out for the real Magnification-API-backed implementation.
    list(REMOVE_ITEM COLOR_FILTER_SOURCES src/gamma/color_filter_null.cpp)
    list(APPEND COLOR_FILTER_SOURCES src/gamma/color_filter_windows.cpp)
elseif(UNIX AND NOT APPLE)
    find_package(X11)
    find_library(XRANDR_LIB Xrandr)
    if(X11_FOUND AND XRANDR_LIB)
        list(APPEND GAMMA_SOURCES src/gamma/gamma_x11.cpp)
        set(HAVE_X11_BACKEND TRUE)
    else()
        message(WARNING "X11/XRandR dev libraries not found - building with null gamma backend only. Install libx11-dev + libxrandr-dev to enable real gamma control on Linux.")
    endif()
endif()

# --- Core library (platform-agnostic logic + gamma backends) ----------------
add_library(aura_core STATIC
    src/core/color_temp.h
    src/core/gamma_ramp.h
    src/scheduler/sunrise_sunset.h
    src/gamma/gamma_backend.h
    src/gamma/color_filter_backend.h
    src/autostart.h
    src/autostart_windows.cpp
    src/autostart_linux.cpp
    src/autostart_null.cpp
    ${GAMMA_SOURCES}
    ${COLOR_FILTER_SOURCES}
)
target_include_directories(aura_core PUBLIC src ${CMAKE_BINARY_DIR}/generated)
set_target_properties(aura_core PROPERTIES LINKER_LANGUAGE CXX)

if(HAVE_X11_BACKEND)
    target_compile_definitions(aura_core PRIVATE AURA_USE_X11)
    target_include_directories(aura_core PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(aura_core PUBLIC ${X11_LIBRARIES} ${XRANDR_LIB})
endif()

if(WIN32)
    target_link_libraries(aura_core PUBLIC gdi32 user32 Magnification)
endif()

# --- CLI executable ----------------------------------------------------------
add_executable(aura src/main.cpp)
target_link_libraries(aura PRIVATE aura_core)

# --- Qt GUI executable (optional; built only if Qt6 Widgets is found) -------
option(BUILD_GUI "Build the Qt GUI (requires Qt6 Widgets)" ON)

if(BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)

        add_executable(aura_gui
            src/main_gui.cpp
            src/ui/theme.h
            src/ui/icons.h
            src/ui/icons.cpp
            src/ui/sidebar_illustration.h
            src/ui/sidebar_illustration.cpp
            src/ui/main_window.h
            src/ui/main_window.cpp
            src/ui/bubble_slider.h
            src/ui/bubble_slider.cpp
            src/ui/toggle_switch.h
            src/ui/toggle_switch.cpp
            src/ui/app_icon.h
            src/ui/app_icon.cpp
        )
        target_link_libraries(aura_gui PRIVATE aura_core Qt6::Widgets)
        target_include_directories(aura_gui PRIVATE src)

        if(WIN32)
            set_target_properties(aura_gui PROPERTIES WIN32_EXECUTABLE TRUE)
            if(BUILD_TESTS)
                # Manual integration test requires an interactive Windows desktop.
                get_target_property(gui_sources aura_gui SOURCES)
                list(REMOVE_ITEM gui_sources src/main_gui.cpp)
                add_executable(aura_display_integration EXCLUDE_FROM_ALL
                    tests/test_display_integration.cpp ${gui_sources})
                target_link_libraries(aura_display_integration PRIVATE aura_core Qt6::Widgets)
            endif()
        endif()
    else()
        message(WARNING "Qt6 Widgets not found - skipping aura_gui target. Install qt6-base-dev (Linux) or the Qt6 SDK (Windows) to build the GUI.")
    endif()
endif()

# --- Tests --------------------------------------------------------------------
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
