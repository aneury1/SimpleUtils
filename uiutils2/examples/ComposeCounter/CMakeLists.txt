cmake_minimum_required(VERSION 3.28)

project(ComposeCounter VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

# Discover the installed SDK; no add_subdirectory or FetchContent required.
if(NOT TARGET uiutils::uiutils)
    find_package(uiutils 0.1 CONFIG REQUIRED)
endif()

add_executable(ComposeCounter
    src/main.cpp
    src/CounterScreen.cpp
)

target_compile_features(ComposeCounter PRIVATE cxx_std_17)
target_link_libraries(ComposeCounter PRIVATE uiutils::uiutils)
set_target_properties(ComposeCounter PROPERTIES
    CXX_EXTENSIONS OFF
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(BUILD_TESTING AND (PROJECT_IS_TOP_LEVEL OR UIUTILS_BUILD_TESTS))
    add_executable(ComposeCounterTests
        tests/CounterTests.cpp
        src/CounterScreen.cpp
    )
    target_include_directories(ComposeCounterTests PRIVATE src)
    target_compile_features(ComposeCounterTests PRIVATE cxx_std_17)
    target_link_libraries(ComposeCounterTests PRIVATE uiutils::uiutils)
    set_target_properties(ComposeCounterTests PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME ComposeCounter.State COMMAND ComposeCounterTests)
endif()

install(TARGETS ComposeCounter
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
