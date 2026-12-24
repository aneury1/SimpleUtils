cmake_minimum_required(VERSION 3.16)
project(SimpleUtils VERSION 1.3.0 LANGUAGES CXX)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
option(SIMPLEUTILS_BUILD_TESTS "Build GoogleTest suite" OFF)
option(SIMPLEUTILS_FETCH_GTEST "Download GoogleTest if not installed" OFF)
option(SIMPLEUTILS_BUILD_EXAMPLES "Build examples" OFF)
option(SIMPLEUTILS_BUILD_CURL "Build libcurl HTTP and mail clients" ON)
option(SIMPLEUTILS_BUILD_DOCUMENTS "Build XML and XLSX utilities (libxml2 and libarchive)" ON)
option(SIMPLEUTILS_SHARED "Compile library as shared object" OFF)
set(SIMPLEUTILS_LIBRARY_TYPE STATIC)
if(SIMPLEUTILS_SHARED)
    set(SIMPLEUTILS_LIBRARY_TYPE SHARED)
endif()
find_package(OpenSSL 1.1.1 REQUIRED COMPONENTS Crypto)
find_package(Threads REQUIRED)
add_library(simpleutils ${SIMPLEUTILS_LIBRARY_TYPE}
    src/fileUtils.cpp src/encodingUtils.cpp src/Pkcs12.cpp
    src/Search.cpp src/stringUtils.cpp src/encryptionUtils.cpp src/socketUtils.cpp
    src/httpUtils.cpp src/ipUtils.cpp src/sslHelper.cpp src/cmdUtils.cpp
    src/Money.cpp src/NumberUtils.cpp src/Message.cpp src/DateTime.cpp)
add_library(simpleutils::simpleutils ALIAS simpleutils)
target_compile_features(simpleutils PUBLIC cxx_std_17)
set_target_properties(simpleutils PROPERTIES POSITION_INDEPENDENT_CODE ON
    WINDOWS_EXPORT_ALL_SYMBOLS ON CXX_EXTENSIONS OFF VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR} EXPORT_NAME simpleutils)
target_include_directories(simpleutils PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(simpleutils PUBLIC OpenSSL::Crypto Threads::Threads)
if(WIN32)
    target_link_libraries(simpleutils PUBLIC ws2_32 iphlpapi)
endif()
if(MSVC)
    target_compile_options(simpleutils PRIVATE /W4 PUBLIC /utf-8)
else()
    target_compile_options(simpleutils PRIVATE -Wall -Wextra -Wpedantic)
endif()
set(SIMPLEUTILS_CONFIG_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/SimpleUtils")
function(simpleutils_add_component name export_set)
    set(target simpleutils_${name})
    add_library(${target} ${SIMPLEUTILS_LIBRARY_TYPE} ${ARGN})
    add_library(simpleutils::${name} ALIAS ${target})
    set_target_properties(${target} PROPERTIES EXPORT_NAME ${name}
        POSITION_INDEPENDENT_CODE ON WINDOWS_EXPORT_ALL_SYMBOLS ON CXX_EXTENSIONS OFF
        VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION_MAJOR})
    target_link_libraries(${target} PUBLIC simpleutils::simpleutils)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    # The base library is installed beside each component, even in a relocated SDK.
    if(SIMPLEUTILS_SHARED)
        if(APPLE)
            set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "@loader_path")
        elseif(UNIX)
            set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "$ORIGIN")
        endif()
    endif()
    install(TARGETS ${target} EXPORT ${export_set}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(EXPORT ${export_set} NAMESPACE simpleutils:: DESTINATION ${SIMPLEUTILS_CONFIG_DIR})
endfunction()

if(SIMPLEUTILS_BUILD_CURL)
    find_package(CURL 7.56 REQUIRED)
    simpleutils_add_component(curl SimpleUtilsCurlTargets
        src/CurlTransfer.cpp src/CurlClient.cpp src/MailClient.cpp src/MailMessage.cpp)
    target_link_libraries(simpleutils_curl PRIVATE CURL::libcurl)
    if(WIN32)
        target_compile_definitions(simpleutils_curl PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
endif()
if(SIMPLEUTILS_BUILD_DOCUMENTS)
    if(CMAKE_VERSION VERSION_LESS 3.17)
        message(FATAL_ERROR "SimpleUtils documents requires CMake 3.17+ for LibArchive::LibArchive")
    endif()
    find_package(LibXml2 REQUIRED)
    find_package(LibArchive REQUIRED)
    simpleutils_add_component(documents SimpleUtilsDocumentsTargets src/xmlUtils.cpp src/xlsxUtils.cpp)
    target_link_libraries(simpleutils_documents PUBLIC LibXml2::LibXml2 PRIVATE LibArchive::LibArchive)
endif()
if(SIMPLEUTILS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
if(SIMPLEUTILS_BUILD_EXAMPLES)
    add_executable(simpleutils_example examples/main.cpp)
    target_link_libraries(simpleutils_example PRIVATE simpleutils::simpleutils)
endif()
install(TARGETS simpleutils EXPORT SimpleUtilsTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT SimpleUtilsTargets FILE SimpleUtilsTargets.cmake
    NAMESPACE simpleutils:: DESTINATION ${SIMPLEUTILS_CONFIG_DIR})
configure_package_config_file(cmake/SimpleUtilsConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleUtilsConfig.cmake"
    INSTALL_DESTINATION ${SIMPLEUTILS_CONFIG_DIR})
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/SimpleUtilsConfigVersion.cmake"
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/SimpleUtilsConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleUtilsConfigVersion.cmake"
    DESTINATION ${SIMPLEUTILS_CONFIG_DIR})
