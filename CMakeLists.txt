cmake_minimum_required(VERSION 3.20)

project(protdsl_emulator 
    VERSION 2.0.0
    LANGUAGES CXX
    DESCRIPTION "Modular ISA Emulator Library"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#==============================================================================
# Library: sim_base (Header-only emulator infrastructure)
#==============================================================================
add_library(sim_base INTERFACE)
target_include_directories(sim_base INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(sim_base INTERFACE cxx_std_20)

# Alias for use in subdirectories
add_library(sim::base ALIAS sim_base)

#==============================================================================
# Executable: emulator (Example RV32IM emulator using the library)
#==============================================================================
add_executable(emulator
    translator/main.cpp
)

target_link_libraries(emulator PRIVATE sim_base)

#==============================================================================
# Custom target for DSL code generation
#==============================================================================
add_custom_target(generate_emulator
    COMMAND ruby ${CMAKE_CURRENT_SOURCE_DIR}/ProtDSL/main.rb rv32im
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating ISA implementation from DSL..."
)

#==============================================================================
# Installation
#==============================================================================
include(GNUInstallDirs)

#==============================================================================
# Examples (optional, build with -DBUILD_EXAMPLES=ON)
#==============================================================================
option(BUILD_EXAMPLES "Build example programs" OFF)

if(BUILD_EXAMPLES)
    add_executable(test_rv32im examples/test_rv32im.cpp)
    target_link_libraries(test_rv32im PRIVATE sim_base)
endif()

# Install the library headers
install(DIRECTORY include/sim
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install the emulator executable
install(TARGETS emulator
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Install the library target for use by other projects
install(TARGETS sim_base
    EXPORT sim_baseTargets
)

install(EXPORT sim_baseTargets
    FILE sim_baseTargets.cmake
    NAMESPACE sim::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sim_base
)

# Generate package config files
include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/sim_baseConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/sim_baseConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sim_base
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/sim_baseConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/sim_baseConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/sim_baseConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sim_base
)

#==============================================================================
# Tests (optional, build with -DBUILD_TESTING=ON)
#==============================================================================
option(BUILD_TESTING "Build tests" OFF)

enable_testing()
add_subdirectory(tests)
