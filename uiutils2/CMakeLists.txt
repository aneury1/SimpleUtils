cmake_minimum_required(VERSION 3.28)

project(uiutils VERSION 0.1.1 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(FetchContent)

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

# Build options
option(UIUTILS_BUILD_SHARED "Build shared library" OFF)
option(UIUTILS_BUILD_EXAMPLES "Build examples" ON)
option(UIUTILS_BUILD_TESTS "Build tests" ${BUILD_TESTING})
option(UIUTILS_FETCH_WXWIDGETS "Download wxWidgets if not installed" ON)
option(UIUTILS_FORCE_FETCH_WXWIDGETS "Always download wxWidgets from GitHub" OFF)

set(UIUTILS_WXWIDGETS_VERSION "v3.2.6" CACHE STRING "wxWidgets Git version")
set(UIUTILS_BACKENDUTILS_DIR "${CMAKE_CURRENT_LIST_DIR}/../backendutils"
    CACHE PATH "Path to backendutils")

set(UIUTILS_LIBRARY_TYPE STATIC)
if(UIUTILS_BUILD_SHARED)
    set(UIUTILS_LIBRARY_TYPE SHARED)
endif()

# SimpleUtils backend
if(NOT TARGET simpleutils::simpleutils)
    if(TARGET simpleutils)
        add_library(simpleutils::simpleutils ALIAS simpleutils)
    elseif(EXISTS "${UIUTILS_BACKENDUTILS_DIR}/CMakeLists.txt")
        add_subdirectory(
            "${UIUTILS_BACKENDUTILS_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/backendutils"
        )
    else()
        find_package(SimpleUtils 1.0 CONFIG REQUIRED)
    endif()
else()
    message(STATUS "uiutils: Reusing existing simpleutils target")
endif()

if(NOT TARGET simpleutils::simpleutils)
    message(FATAL_ERROR "Required target simpleutils::simpleutils not found")
endif()

# wxWidgets dependency: reuse installed or previously defined targets,
# otherwise fetch the configured Git tag.
if(NOT UIUTILS_FORCE_FETCH_WXWIDGETS
   AND NOT TARGET wx::core
   AND NOT TARGET wxWidgets::wxWidgets)
    find_package(wxWidgets 3.2 QUIET COMPONENTS core base)
endif()

if(TARGET wx::core AND TARGET wx::base)
    set(UIUTILS_WX_TARGETS wx::core wx::base)
    set(UIUTILS_WX_FIND_MODE CONFIG)

elseif(TARGET wxWidgets::wxWidgets AND NOT UIUTILS_FORCE_FETCH_WXWIDGETS)
    message(STATUS "uiutils: Using installed wxWidgets")
    set(UIUTILS_WX_TARGETS wxWidgets::wxWidgets)
    set(UIUTILS_WX_FIND_MODE MODULE)

elseif(UIUTILS_FETCH_WXWIDGETS OR UIUTILS_FORCE_FETCH_WXWIDGETS)
    message(STATUS "uiutils: Fetching wxWidgets ${UIUTILS_WXWIDGETS_VERSION}")

    set(wxBUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    set(wxBUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(wxBUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(wxBUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(wxBUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(wxBUILD_INSTALL ON CACHE BOOL "" FORCE)
    set(wxUSE_GUI ON CACHE BOOL "" FORCE)
    set(wxUSE_WEBVIEW OFF CACHE BOOL "" FORCE)
    set(wxUSE_MEDIACTRL OFF CACHE BOOL "" FORCE)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)

    FetchContent_Declare(
        wxWidgets
        GIT_REPOSITORY https://github.com/wxWidgets/wxWidgets.git
        GIT_TAG ${UIUTILS_WXWIDGETS_VERSION}
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        GIT_SUBMODULES_RECURSE TRUE
    )

    FetchContent_MakeAvailable(wxWidgets)

    if(NOT TARGET wx::core OR NOT TARGET wx::base)
        message(FATAL_ERROR "Fetched wxWidgets did not provide wx::core and wx::base")
    endif()

    set(UIUTILS_WX_TARGETS wx::core wx::base)
    set(UIUTILS_WX_FIND_MODE CONFIG)
else()
    message(FATAL_ERROR "wxWidgets not found. Enable UIUTILS_FETCH_WXWIDGETS.")
endif()

# Discover every source translation unit, including core, components,
# wxWidgets renderers, shared backend infrastructure and platform services.
file(GLOB_RECURSE UIUTILS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# Public headers are installed; private headers are listed for IDE navigation
# but remain internal to uiutils.
file(GLOB_RECURSE UIUTILS_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

file(GLOB_RECURSE UIUTILS_PRIVATE_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
)

set(UIUTILS_HEADERS
    ${UIUTILS_PUBLIC_HEADERS}
    ${UIUTILS_PRIVATE_HEADERS}
)

add_library(uiutils ${UIUTILS_LIBRARY_TYPE}
    ${UIUTILS_SOURCES}
    ${UIUTILS_HEADERS}
)

add_library(uiutils::uiutils ALIAS uiutils)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES
    ${UIUTILS_SOURCES}
    ${UIUTILS_HEADERS}
)

target_compile_features(uiutils PUBLIC cxx_std_17)

set_target_properties(uiutils PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    VERSION ${PROJECT_VERSION}
    SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
    EXPORT_NAME uiutils
    CXX_EXTENSIONS OFF
)

if(UIUTILS_BUILD_SHARED)
    target_compile_definitions(uiutils
        PUBLIC UIUTILS_SHARED
        PRIVATE UIUTILS_BUILDING
    )
endif()

target_include_directories(uiutils
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

if(MSVC)
    target_compile_options(uiutils PUBLIC /utf-8 PRIVATE /W4)
    target_compile_definitions(uiutils PRIVATE NOMINMAX)
else()
    target_compile_options(uiutils PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(uiutils
    PUBLIC
        simpleutils::simpleutils
        ${UIUTILS_WX_TARGETS}
)

# Examples
if(UIUTILS_BUILD_EXAMPLES)
    add_subdirectory(examples/ComposeCounter)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples/ComposeGallery.cpp")
        add_executable(ComposeGallery examples/ComposeGallery.cpp)
        target_link_libraries(ComposeGallery PRIVATE uiutils::uiutils)
        install(TARGETS ComposeGallery RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    add_executable(ThemeGallery examples/ThemeGallery.cpp)
    target_link_libraries(ThemeGallery PRIVATE uiutils::uiutils)

    add_executable(TimerGallery examples/TimerGallery.cpp)
    target_link_libraries(TimerGallery PRIVATE uiutils::uiutils)

    add_executable(BackendTimer examples/BackendTimer.cpp)
    target_link_libraries(BackendTimer PRIVATE uiutils::uiutils)

    add_subdirectory(examples/ClockAlarm)

    install(TARGETS ThemeGallery TimerGallery BackendTimer ClockAlarm
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# Tests: keep separate executables because each test suite has its own main().
if(UIUTILS_BUILD_TESTS)
    enable_testing()

    function(uiutils_add_test target test_name source)
        add_executable(${target} "${source}")
        target_link_libraries(${target} PRIVATE uiutils::uiutils)

        # The regression suite uses assert(); keep assertions enabled even in
        # Release builds so CTest verifies actual conditions.
        if(MSVC)
            target_compile_options(${target} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${target} PRIVATE -UNDEBUG)
        endif()

        add_test(NAME "${test_name}" COMMAND ${target})
    endfunction()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ComposeTests.cpp")
        uiutils_add_test(uiutilsTests uiutils.ComposeTests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/ComposeTests.cpp")
    else()
        message(STATUS "uiutils: Original ComposeTests.cpp not present")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ComponentSeparationTests.cpp")
        uiutils_add_test(uiutilsComponentTests uiutils.ComponentSeparationTests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/ComponentSeparationTests.cpp")
    else()
        message(STATUS "uiutils: ComponentSeparationTests.cpp not present")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ThemeTests.cpp")
        uiutils_add_test(uiutilsThemeTests uiutils.ThemeTests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/ThemeTests.cpp")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ImageTests.cpp")
        uiutils_add_test(uiutilsImageTests uiutils.ImageTests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/ImageTests.cpp")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/TimerTests.cpp")
        uiutils_add_test(uiutilsTimerTests uiutils.TimerTests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/TimerTests.cpp")
    endif()

    uiutils_add_test(uiutilsDesktopRetainedTests uiutils.DesktopRetainedTests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/DesktopRetainedTests.cpp")

    if(NOT TARGET uiutilsTests AND NOT TARGET uiutilsComponentTests AND NOT TARGET uiutilsThemeTests
       AND NOT TARGET uiutilsImageTests AND NOT TARGET uiutilsTimerTests AND NOT TARGET uiutilsDesktopRetainedTests)
        message(FATAL_ERROR "UIUTILS_BUILD_TESTS is ON, but no test sources were found")
    endif()
endif()

# Installation and export
set(UIUTILS_CONFIG_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/uiutils")

install(TARGETS uiutils EXPORT uiutilsTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT uiutilsTargets
    FILE uiutilsTargets.cmake
    NAMESPACE uiutils::
    DESTINATION ${UIUTILS_CONFIG_DIR}
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/uiutilsConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/uiutilsConfig.cmake"
    INSTALL_DESTINATION ${UIUTILS_CONFIG_DIR}
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/uiutilsConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMinorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/uiutilsConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/uiutilsConfigVersion.cmake"
    DESTINATION ${UIUTILS_CONFIG_DIR}
)

list(LENGTH UIUTILS_SOURCES UIUTILS_SOURCE_COUNT)
list(LENGTH UIUTILS_PUBLIC_HEADERS UIUTILS_PUBLIC_HEADER_COUNT)
list(LENGTH UIUTILS_PRIVATE_HEADERS UIUTILS_PRIVATE_HEADER_COUNT)

message(STATUS "uiutils: ${UIUTILS_LIBRARY_TYPE}; backend=simpleutils::simpleutils; wx=${UIUTILS_WX_TARGETS}")
message(STATUS "uiutils modules: ${UIUTILS_SOURCE_COUNT} sources, ${UIUTILS_PUBLIC_HEADER_COUNT} public headers, ${UIUTILS_PRIVATE_HEADER_COUNT} private headers")
