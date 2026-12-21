cmake_minimum_required(VERSION 3.28)

project(ComposeCounter LANGUAGES CXX)

# Resolve uiutils when building independently.
if(NOT TARGET uiutils::uiutils)

    if(UNIX AND DEFINED ENV{HOME})
        list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
    endif()

    find_package(uiutils 0.1 CONFIG REQUIRED)

endif()

# Application
add_executable(ComposeCounter
    ComposeCounter.cpp
)

target_compile_features(ComposeCounter PRIVATE cxx_std_17)

target_link_libraries(ComposeCounter
    PRIVATE uiutils::uiutils
)