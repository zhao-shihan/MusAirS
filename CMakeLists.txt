# Copyright 2024-2026  Shihan Zhao
#
# This file is part of MusAirS, an air shower simulation tool.
#
# MusAirS is free software: you can redistribute it and/or modify it under the
# terms of the GNU General Public License as published by the Free Software
# Foundation, either version 3 of the License, or (at your option) any later
# version.
#
# MusAirS is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
# A PARTICULAR PURPOSE. See the GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License along with
# MusAirS. If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.27)

# Enable MSVC_RUNTIME_LIBRARY target property
# See https://cmake.org/cmake/help/latest/policy/CMP0091.html
cmake_policy(SET CMP0091 NEW)

set(MUSAIRS_VERSION_MAJOR 0)
set(MUSAIRS_VERSION_MINOR 26)
set(MUSAIRS_VERSION_PATCH 1210)
set(MUSAIRS_VERSION ${MUSAIRS_VERSION_MAJOR}.${MUSAIRS_VERSION_MINOR}.${MUSAIRS_VERSION_PATCH})

project(MusAirS
    VERSION ${MUSAIRS_VERSION}
    LANGUAGES CXX)

# =============================================================================
# Directories, options and installation path
# =============================================================================

set(MUSAIRS_CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
set(MUSAIRS_CMAKE_TEMPLATE_PATH ${MUSAIRS_CMAKE_MODULE_PATH}/templates)
list(APPEND CMAKE_MODULE_PATH ${MUSAIRS_CMAKE_MODULE_PATH})
set(MUSAIRS_SCRIPTS_DIR ${PROJECT_SOURCE_DIR}/scripts)
set(MUSAIRS_DATA_DIR ${PROJECT_SOURCE_DIR}/data)

include(CMakeDependentOption)
include(GNUInstallDirs)

option(MUSAIRS_BUILD_TESTING "Build MusAirS tests" OFF)
option(MUSAIRS_CRMC_SILENCE_WARNINGS "Suppress compiler warnings from source-built CRMC targets." ON)
option(MUSAIRS_CRMC_STRICT_ENERGY_CHECK "Enable extra CRMC model final-state energy diagnostics." OFF)
option(MUSAIRS_ENABLE_IPO "Build MusAirS with interprocedural optimization (LTO in Release)." ON)
option(MUSAIRS_FULL_UNITY_BUILD "Build MusAirS with unity build technique COMPLETELY." OFF)
option(MUSAIRS_SHOW_EVEN_MORE_COMPILER_WARNINGS "Add compiler flag to show even more compiler warnings (GCC: -Weffc++, Clang: -Weverything, MSVC: /Wall)." OFF)
option(MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R "Suppress the Geant4 had012 warning when the selected physics list contains EPOS.LHC-R." ON)
option(MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002 "Suppress the noisy Geant4 HAD_QGSPARTICIPANTS_002 negative projectile mass-squared warning." ON)
option(MUSAIRS_USE_CRMC "Enable CRMC support (Linux only)." ON)
option(MUSAIRS_USE_SHARED_MSVC_RT "Select the MSVC runtime library for use (MSVC only). ON for shared (.dll), OFF for static (.lib)." ON)
option(MUSAIRS_WERROR "Treat MusAirS compilation warnings as errors." OFF)
set(MUSAIRS_CRMC_HEPEVT_SIZE 10000 CACHE STRING "HEPEVT capacity when CRMC is built from source.")
cmake_dependent_option(MUSAIRS_UNITY_BUILD "Build MusAirS with unity build technique." OFF "NOT MUSAIRS_FULL_UNITY_BUILD" ON)

if(MUSAIRS_USE_CRMC AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR
        "CRMC support is only available on Linux. "
        "Configure with -DMUSAIRS_USE_CRMC=OFF to build MusAirS without it.")
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE ${PROJECT_SOURCE_DIR}/install)
    # An in-tree Mustard (and some of its dependencies) also redirects the
    # default install prefix to its own source tree. Clear this variable so that
    # only MusAirS chooses the default prefix.
    set(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT FALSE)
endif()
message(STATUS "MusAirS install path: ${CMAKE_INSTALL_PREFIX} (add -DCMAKE_INSTALL_PREFIX=<install_path> to the CMake command if you wish to change it)")

# =============================================================================
# Compiler check
# =============================================================================

# Keep in sync with Mustard (MUSTARD_MINIMUM_*_VERSION in Mustard's CMakeLists.txt).
set(MUSAIRS_MINIMUM_GCC_VERSION 13)
set(MUSAIRS_MINIMUM_CLANG_VERSION 19)
set(MUSAIRS_MINIMUM_INTELLLVM_VERSION 2025)
set(MUSAIRS_MINIMUM_MSVC_VERSION 19.50)

set(MUSAIRS_COMPILER_OKAY TRUE)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS ${MUSAIRS_MINIMUM_GCC_VERSION})
        set(MUSAIRS_COMPILER_OKAY FALSE)
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS ${MUSAIRS_MINIMUM_CLANG_VERSION})
        set(MUSAIRS_COMPILER_OKAY FALSE)
    endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "IntelLLVM")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS ${MUSAIRS_MINIMUM_INTELLLVM_VERSION})
        set(MUSAIRS_COMPILER_OKAY FALSE)
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS ${MUSAIRS_MINIMUM_MSVC_VERSION})
        set(MUSAIRS_COMPILER_OKAY FALSE)
    endif()
endif()
if(NOT MUSAIRS_COMPILER_OKAY)
    message(FATAL_ERROR
        "MusAirS cannot be built with ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}.\n"
        "  Recommended compilers:\n"
        "    GNU Compiler (at least GCC ${MUSAIRS_MINIMUM_GCC_VERSION})\n"
        "    LLVM Clang (at least Clang ${MUSAIRS_MINIMUM_CLANG_VERSION})\n"
        "    Intel oneAPI DPC++/C++ Compiler (at least IntelLLVM ${MUSAIRS_MINIMUM_INTELLLVM_VERSION})\n"
        "    Microsoft Visual C++ (at least MSVC ${MUSAIRS_MINIMUM_MSVC_VERSION})")
endif()

# =============================================================================
# Dependencies and common target settings
# =============================================================================

# Global compile configs, before finding dependencies.
include(MusAirSGlobalCompileConfig)
# Dependencies are built in-tree but never installed, so they must be static.
set(BUILD_SHARED_LIBS OFF)
# Find Mustard with CPM and CRMC with FindCRMC/CPM; Mustard propagates ROOT,
# Geant4, MPI, Eigen, fmt, ...
include(MusAirSLookForPackage)
# Compile configs for MusAirS itself, after dependencies are available.
include(MusAirSCompileConfig)

# Shared CRMC libraries resolve the external RNG entry points from the
# executable that loads them.
if(MUSAIRS_USE_CRMC AND NOT MUSAIRS_CRMC_STATIC)
    set(CMAKE_EXECUTABLE_ENABLE_EXPORTS ON)
endif()

# Common usage requirements for every MusAirS target. Keeping them on one
# interface target avoids repeating compile options, features and feature macros
# on the application, CRMC library, generator and tests.
add_library(MusAirSOptions INTERFACE)
target_compile_features(MusAirSOptions INTERFACE cxx_std_20)
target_include_directories(MusAirSOptions INTERFACE ${PROJECT_SOURCE_DIR}/src)
target_compile_options(MusAirSOptions INTERFACE ${MUSAIRS_COMPILE_OPTIONS})
target_compile_definitions(MusAirSOptions INTERFACE
    ${MUSAIRS_COMPILE_DEFINITIONS}
    MUSAIRS_USE_CRMC=$<BOOL:${MUSAIRS_USE_CRMC}>
    MUSAIRS_CRMC_STRICT_ENERGY_CHECK=$<BOOL:${MUSAIRS_CRMC_STRICT_ENERGY_CHECK}>)

# Apply C++20 mode, unity build and IPO to one target. Mustard's targets keep
# their own build settings; only MusAirS targets call this function.
function(musairs_apply_build_settings target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    if(MUSAIRS_UNITY_BUILD)
        set_target_properties(${target} PROPERTIES UNITY_BUILD ON)
        if(MUSAIRS_FULL_UNITY_BUILD)
            set_target_properties(${target} PROPERTIES UNITY_BUILD_BATCH_SIZE 0)
        else()
            set_target_properties(${target} PROPERTIES UNITY_BUILD_BATCH_SIZE 8)
        endif()
    endif()
    if(MUSAIRS_ENABLE_IPO AND MUSAIRS_ENABLE_IPO_SUPPORTED)
        set_property(TARGET ${target} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    endif()
endfunction()

if(MUSAIRS_UNITY_BUILD)
    if(MUSAIRS_FULL_UNITY_BUILD)
        message(STATUS "Unity build enabled for MusAirS (batch size: unlimited)")
    else()
        message(STATUS "Unity build enabled for MusAirS (batch size: 8)")
    endif()
endif()

# =============================================================================
# Version header
# =============================================================================

configure_file(
    ${PROJECT_SOURCE_DIR}/src/MusAirS/Version.h++.in
    ${PROJECT_SOURCE_DIR}/src/MusAirS/Version.h++
    @ONLY)

# =============================================================================
# MusAirSCRMC library
# =============================================================================

# The CRMC model layer is built only when CRMC support is enabled.
if(MUSAIRS_USE_CRMC)
    file(GLOB_RECURSE MUSAIRS_CRMC_RNG_LIB_SRC CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/src/MusAirSCRMCRNG/*.c++)
    add_library(MusAirSCRMCRNG STATIC ${MUSAIRS_CRMC_RNG_LIB_SRC})
    target_link_libraries(MusAirSCRMCRNG PUBLIC MusAirSOptions Mustard::Mustard)
    musairs_apply_build_settings(MusAirSCRMCRNG)

    file(GLOB_RECURSE MUSAIRS_CRMC_LIB_SRC CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/src/MusAirSCRMC/*.c++)
    add_library(MusAirSCRMC STATIC ${MUSAIRS_CRMC_LIB_SRC})
    add_library(MusAirS::CRMC ALIAS MusAirSCRMC)
    target_link_libraries(MusAirSCRMC PUBLIC MusAirSOptions Mustard::Mustard)
    target_link_libraries(MusAirSCRMC PUBLIC ${MUSAIRS_CRMC_LINK_LIBRARIES} "$<LINK_LIBRARY:WHOLE_ARCHIVE,MusAirSCRMCRNG>")
    if(MUSAIRS_CRMC_INCLUDE_DIRECTORIES)
        target_include_directories(MusAirSCRMC SYSTEM PRIVATE ${MUSAIRS_CRMC_INCLUDE_DIRECTORIES})
    endif()
    target_compile_definitions(MusAirSCRMC PUBLIC
        "MUSAIRS_CRMC_VERSION=\"${MUSAIRS_CRMC_VERSION}\""
        "MUSAIRS_CRMC_PATCH_VERSION=${MUSAIRS_CRMC_PATCH_VERSION}")
    musairs_apply_build_settings(MusAirSCRMC)
endif()

# =============================================================================
# MusAirS application
# =============================================================================

# The main translation unit is compiled separately; the remaining application
# sources form MusAirSCore so tests share the same compiled application code.
file(GLOB_RECURSE MUSAIRS_APP_SRC CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/src/MusAirS/*.c++)
set(MUSAIRS_MAIN_SRC ${PROJECT_SOURCE_DIR}/src/MusAirS/MusAirS.c++)
list(REMOVE_ITEM MUSAIRS_APP_SRC ${MUSAIRS_MAIN_SRC})

add_library(MusAirSCore OBJECT ${MUSAIRS_APP_SRC})
add_library(MusAirS::Core ALIAS MusAirSCore)
target_link_libraries(MusAirSCore PUBLIC MusAirSOptions Mustard::Mustard)
if(MUSAIRS_USE_CRMC)
    # CRMC model physics lists and their G4 registration live in the CRMC
    # static library. The whole archive keeps those registration objects in the
    # app and test binaries; the offline generator links the archive normally.
    target_link_libraries(MusAirSCore PUBLIC "$<LINK_LIBRARY:WHOLE_ARCHIVE,MusAirS::CRMC>")
endif()
target_compile_definitions(MusAirSCore PRIVATE
    MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R=$<BOOL:${MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R}>
    MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002=$<BOOL:${MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002}>)
musairs_apply_build_settings(MusAirSCore)

add_executable(MusAirS ${MUSAIRS_MAIN_SRC})
add_executable(MusAirS::MusAirS ALIAS MusAirS)
target_link_libraries(MusAirS PRIVATE MusAirSCore)
musairs_apply_build_settings(MusAirS)

# =============================================================================
# Offline cross-section table generator
# =============================================================================

if(MUSAIRS_USE_CRMC)
    file(GLOB MUSAIRS_GENERATOR_SRC CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/src/MusAirSGenCRMCXSTable/*.c++)
    add_executable(MusAirSGenCRMCXSTable ${MUSAIRS_GENERATOR_SRC})
    add_executable(MusAirS::GenCRMCXSTable ALIAS MusAirSGenCRMCXSTable)
    target_link_libraries(MusAirSGenCRMCXSTable PRIVATE MusAirS::CRMC)
    musairs_apply_build_settings(MusAirSGenCRMCXSTable)
endif()

# =============================================================================
# CRMC model runtime: data, environment scripts and model-specific install rules
# =============================================================================

if(MUSAIRS_USE_CRMC)
    include(MusAirSCRMCQGSJETIIIRuntime)
    include(MusAirSCRMCEPOSLHCRRuntime)
    musairs_crmc_prepare_data()
endif()

# =============================================================================
# Runtime resources
# =============================================================================

# Copy the scripts (macros, builder, Python tools) and data/ to the build root
# at build time, so the build tree mirrors the installed layout and a newly
# added file is picked up without re-configuring.
add_custom_target(MusAirSCopyResources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${MUSAIRS_SCRIPTS_DIR} ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${MUSAIRS_DATA_DIR} ${CMAKE_BINARY_DIR}/data
    COMMENT "Copying MusAirS scripts and data to the build directory")
add_dependencies(MusAirS MusAirSCopyResources)
if(MUSAIRS_USE_CRMC)
    add_dependencies(MusAirSGenCRMCXSTable MusAirSCopyResources)
endif()

# Build the example primary cosmic-ray spectra and install the resulting ROOT
# file next to the example macros. The builder requires explicit input and
# output paths; the build system supplies them here.
set(MUSAIRS_PRIMARY_COSMIC_RAY_ROOT ${CMAKE_BINARY_DIR}/primary-cosmic-ray.root)
set(MUSAIRS_PRIMARY_COSMIC_RAY_SCRIPT ${MUSAIRS_SCRIPTS_DIR}/create_primary_cosmic_ray.cxx)
set(MUSAIRS_PRIMARY_COSMIC_RAY_DATA_DIR ${MUSAIRS_DATA_DIR}/primary-cosmic-ray)
set(MUSAIRS_PRIMARY_COSMIC_RAY_LOG ${CMAKE_BINARY_DIR}/logs/primary-cosmic-ray.log)
set(MUSAIRS_PRIMARY_COSMIC_RAY_BUILDER ${MUSAIRS_CMAKE_MODULE_PATH}/GeneratePrimaryCosmicRay.cmake)
if(DEFINED ROOT_root_CMD)
    set(MUSAIRS_ROOT_EXECUTABLE "${ROOT_root_CMD}")
else()
    find_program(MUSAIRS_ROOT_EXECUTABLE NAMES root REQUIRED)
endif()
file(GLOB MUSAIRS_PRIMARY_COSMIC_RAY_DATA_FILES CONFIGURE_DEPENDS
    "${MUSAIRS_PRIMARY_COSMIC_RAY_DATA_DIR}/*.csv")
add_custom_command(
    OUTPUT ${MUSAIRS_PRIMARY_COSMIC_RAY_ROOT}
    COMMAND ${CMAKE_COMMAND} -E rm -f ${MUSAIRS_PRIMARY_COSMIC_RAY_ROOT}
    COMMAND ${CMAKE_COMMAND}
            -DROOT_EXECUTABLE=${MUSAIRS_ROOT_EXECUTABLE}
            -DSCRIPT=${MUSAIRS_PRIMARY_COSMIC_RAY_SCRIPT}
            -DDATA_DIR=${MUSAIRS_PRIMARY_COSMIC_RAY_DATA_DIR}
            -DOUTPUT_FILE=${MUSAIRS_PRIMARY_COSMIC_RAY_ROOT}
            -DLOG_FILE=${MUSAIRS_PRIMARY_COSMIC_RAY_LOG}
            -P ${MUSAIRS_PRIMARY_COSMIC_RAY_BUILDER}
    DEPENDS ${MUSAIRS_PRIMARY_COSMIC_RAY_SCRIPT} ${MUSAIRS_PRIMARY_COSMIC_RAY_DATA_FILES} ${MUSAIRS_PRIMARY_COSMIC_RAY_BUILDER}
    BYPRODUCTS ${MUSAIRS_PRIMARY_COSMIC_RAY_LOG}
    COMMENT "Generating primary-cosmic-ray.root"
    VERBATIM)
add_custom_target(MusAirSPrimaryCosmicRay ALL DEPENDS ${MUSAIRS_PRIMARY_COSMIC_RAY_ROOT})
add_dependencies(MusAirS MusAirSPrimaryCosmicRay)

# =============================================================================
# Tests
# =============================================================================

if(MUSAIRS_BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# Install
# =============================================================================

install(TARGETS MusAirS RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${MUSAIRS_SCRIPTS_DIR}/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS)
install(FILES ${MUSAIRS_PRIMARY_COSMIC_RAY_ROOT}
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS)
if(MUSAIRS_USE_CRMC)
    install(TARGETS MusAirSGenCRMCXSTable RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY ${MUSAIRS_DATA_DIR}/
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/data)
else()
    install(DIRECTORY ${MUSAIRS_DATA_DIR}/
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/data
        PATTERN "crmc" EXCLUDE)
endif()
install(FILES ${PROJECT_SOURCE_DIR}/COPYING DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/MusAirS)
install(FILES ${PROJECT_SOURCE_DIR}/README.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/MusAirS)
