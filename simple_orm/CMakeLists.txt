cmake_minimum_required(VERSION 3.20)

project(simple_orm VERSION 1.0.0 LANGUAGES C CXX)

include(GNUInstallDirs)

option(SIMPLE_ORM_BUILD_SHARED "Build shared library" ON)
option(SIMPLE_ORM_BUILD_EXAMPLES "Build examples" ${PROJECT_IS_TOP_LEVEL})

set(SIMPLE_ORM_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/output"
    CACHE PATH "Output directory"
)

set(LIBRARY_TYPE STATIC)

if(SIMPLE_ORM_BUILD_SHARED)
    set(LIBRARY_TYPE SHARED)
endif()

# Dependencies
add_subdirectory(thirdparty/sqlite)

# Library
add_library(simple_orm ${LIBRARY_TYPE}
    src/DatabaseFramework.cpp
)

add_library(simple_orm::simple_orm ALIAS simple_orm)

target_include_directories(simple_orm
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>

    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/sqlite"
)

target_include_directories(simple_orm
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>

    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/sqlite"
)

target_link_libraries(simple_orm
    PRIVATE sqlite3
)

target_compile_features(simple_orm
    PUBLIC cxx_std_17
)

target_compile_definitions(simple_orm
    PRIVATE DatabaseFramework_BUILD
)

set_target_properties(simple_orm PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}

    RUNTIME_OUTPUT_DIRECTORY "${SIMPLE_ORM_OUTPUT_DIRECTORY}"
    LIBRARY_OUTPUT_DIRECTORY "${SIMPLE_ORM_OUTPUT_DIRECTORY}"
    ARCHIVE_OUTPUT_DIRECTORY "${SIMPLE_ORM_OUTPUT_DIRECTORY}"
)

if(APPLE)
    set_target_properties(simple_orm PROPERTIES
        INSTALL_RPATH "@loader_path"
    )
elseif(UNIX)
    set_target_properties(simple_orm PROPERTIES
        BUILD_RPATH_USE_ORIGIN TRUE
        INSTALL_RPATH "$ORIGIN"
    )
endif()

# Examples
if(SIMPLE_ORM_BUILD_EXAMPLES)

    add_executable(Sample
        examples/ArticuloExample.cpp
    )

    target_link_libraries(Sample
        PRIVATE simple_orm::simple_orm
    )

    set_target_properties(Sample PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${SIMPLE_ORM_OUTPUT_DIRECTORY}"
    )

endif()

# Installation
install(TARGETS simple_orm
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
