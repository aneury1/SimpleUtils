cmake_minimum_required(VERSION 3.28)
project(ClockAlarm LANGUAGES CXX)

# Works both inside uiutils and as a separate installed-SDK example.
if(NOT TARGET uiutils::uiutils)
    find_package(uiutils 0.1 CONFIG REQUIRED)
endif()

add_executable(ClockAlarm main.cpp)
target_compile_features(ClockAlarm PRIVATE cxx_std_17)
target_link_libraries(ClockAlarm PRIVATE uiutils::uiutils)
if(PROJECT_IS_TOP_LEVEL)
    set_target_properties(ClockAlarm PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
