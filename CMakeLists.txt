cmake_minimum_required(VERSION 3.16)
project(xeryon VERSION 1.88.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(XERYON_BUILD_EXAMPLES "Build example executables" OFF)

# Library target
add_library(xeryon
    Xeryon.cpp
)

# Add an alias for consistent usage
add_library(xeryon::xeryon ALIAS xeryon)

# Public headers
target_include_directories(xeryon
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/xeryon>
)

# Link libraries (for now, assumes Windows; you'll need to adapt for Linux/ESP32)
if(WIN32)
    # Windows serial communication
    # Note: This won't work on Linux/ESP32 - needs to be abstracted
endif()

# Installation
include(GNUInstallDirs)

# Install library
install(TARGETS xeryon
    EXPORT xeryonTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install headers
install(FILES Xeryon.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/xeryon
)

# Generate and install CMake config files
install(EXPORT xeryonTargets
    FILE xeryonTargets.cmake
    NAMESPACE xeryon::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xeryon
)

# Create package config file
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/xeryonConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/xeryonConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/xeryonConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xeryon
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/xeryonConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/xeryonConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xeryon
)

# Optional: Build example
if(XERYON_BUILD_EXAMPLES)
    add_executable(xeryon_example
        main.cpp
    )
    target_link_libraries(xeryon_example PRIVATE xeryon)
endif()
