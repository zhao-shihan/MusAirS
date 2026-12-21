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

cmake_minimum_required(VERSION 3.25)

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
# Dirs
# =============================================================================

set(MUSAIRS_CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
list(APPEND CMAKE_MODULE_PATH ${MUSAIRS_CMAKE_MODULE_PATH})

# =============================================================================
# Options
# =============================================================================

include(CMakeDependentOption)

# Options (ON/OFF)
option(MUSAIRS_BUILD_TESTING "Build MusAirS tests" OFF)
option(MUSAIRS_CRMC_STRICT_ENERGY_CHECK "Enable extra CRMC model final-state energy diagnostics." OFF)
option(MUSAIRS_ENABLE_IPO "Build MusAirS with interprocedural optimization (LTO in Release)." ON)
option(MUSAIRS_FULL_UNITY_BUILD "Build MusAirS with unity build technique COMPLETELY." OFF)
option(MUSAIRS_SHOW_EVEN_MORE_COMPILER_WARNINGS "Add compiler flag to show even more compiler warnings (GCC: -Weffc++, Clang: -Weverything, MSVC: /Wall)." OFF)
option(MUSAIRS_USE_CRMC "Enable CRMC support (Linux only)." ON)
option(MUSAIRS_USE_SHARED_MSVC_RT "Select the MSVC runtime library for use (MSVC only). ON for shared (.dll), OFF for static (.lib)." ON)
option(MUSAIRS_WERROR "Treat MusAirS compilation warnings as errors." OFF)
set(MUSAIRS_CRMC_HEPEVT_SIZE 10000 CACHE STRING "HEPEVT capacity when CRMC is built from source.")
cmake_dependent_option(MUSAIRS_UNITY_BUILD "Build MusAirS with unity build technique." OFF "NOT MUSAIRS_FULL_UNITY_BUILD" ON)

# =============================================================================
# Check system
# =============================================================================

if(MUSAIRS_USE_CRMC AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR
        "CRMC support is only available on Linux. "
        "Configure with -DMUSAIRS_USE_CRMC=OFF to build MusAirS without it.")
endif()

# =============================================================================
# Check compiler
# =============================================================================

# Keep in sync with Mustard (MUSTARD_MINIMUM_*_VERSION in Mustard's CMakeLists.txt).
# MusAirS must not be built with a compiler Mustard rejects.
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
# Installation path
# =============================================================================

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE ${PROJECT_SOURCE_DIR}/install)
    # An in-tree Mustard (and some of its dependencies) also redirects the
    # default install prefix to its own source tree. Clear this variable so that
    # only MusAirS chooses the default prefix.
    set(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT FALSE)
endif()
message(STATUS "MusAirS install path: ${CMAKE_INSTALL_PREFIX} (add -DCMAKE_INSTALL_PREFIX=<install_path> to the CMake command if you wish to change it)")

# =============================================================================
# Compile configs and dependencies
# =============================================================================

include(GNUInstallDirs)

# Global compile configs, before finding dependencies.
include(MusAirSGlobalCompileConfig)
# Dependencies are built in-tree but never installed, so they must be static.
set(BUILD_SHARED_LIBS OFF)
# Find Mustard with CPM (an installed Mustard is preferred). ROOT, Geant4, MPI,
# Eigen, fmt, ... are all found by Mustard and propagated through the
# Mustard::Mustard usage requirements.
include(MusAirSLookForPackage)
# Compile configs for MusAirS itself, after dependencies are available.
include(MusAirSCompileConfig)

# =============================================================================
# Let's dive in...
# =============================================================================

# Generate the version header (same convention as Mustard's Version.inl).
configure_file(
    ${PROJECT_SOURCE_DIR}/source/MusAirS/Version.h++.in
    ${PROJECT_SOURCE_DIR}/source/MusAirS/Version.h++
    @ONLY)

# Add sources. The main translation unit is compiled separately in the MusAirS
# executable; the remaining objects form MusAirSCore so tests can link the same
# compiled application code without hard-coding individual source files.
file(GLOB_RECURSE MUSAIRS_SRC CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/source/MusAirS/*.c++)
set(MUSAIRS_MAIN_SRC ${PROJECT_SOURCE_DIR}/source/MusAirS/MusAirS.c++)
list(REMOVE_ITEM MUSAIRS_SRC ${MUSAIRS_MAIN_SRC})
set(MUSAIRS_CRMC_PHYSICS_DIR ${PROJECT_SOURCE_DIR}/source/MusAirS/Physics/CRMC)
file(GLOB_RECURSE MUSAIRS_CRMC_SRC CONFIGURE_DEPENDS ${MUSAIRS_CRMC_PHYSICS_DIR}/*.c++)
if(NOT MUSAIRS_USE_CRMC)
    list(REMOVE_ITEM MUSAIRS_SRC ${MUSAIRS_CRMC_SRC})
endif()

add_library(MusAirSCore OBJECT ${MUSAIRS_SRC})
add_library(MusAirS::Core ALIAS MusAirSCore)
add_executable(MusAirS ${MUSAIRS_MAIN_SRC})
add_executable(MusAirS::MusAirS ALIAS MusAirS)
target_include_directories(MusAirSCore PUBLIC ${PROJECT_SOURCE_DIR}/source)
target_link_libraries(MusAirSCore PUBLIC Mustard::Mustard)
if(MUSAIRS_USE_CRMC)
    target_link_libraries(MusAirSCore PUBLIC ${MUSAIRS_CRMC_LINK_LIBRARIES})
    if(MUSAIRS_CRMC_INCLUDE_DIRECTORIES)
        target_include_directories(MusAirSCore SYSTEM PRIVATE ${MUSAIRS_CRMC_INCLUDE_DIRECTORIES})
    endif()
    target_compile_definitions(MusAirSCore PRIVATE ${MUSAIRS_CRMC_COMPILE_DEFINITIONS})
endif()
target_compile_options(MusAirSCore PUBLIC ${MUSAIRS_COMPILE_OPTIONS})
target_compile_definitions(MusAirSCore PUBLIC
    ${MUSAIRS_COMPILE_DEFINITIONS}
    MUSAIRS_USE_CRMC=$<BOOL:${MUSAIRS_USE_CRMC}>
    MUSAIRS_CRMC_STRICT_ENERGY_CHECK=$<BOOL:${MUSAIRS_CRMC_STRICT_ENERGY_CHECK}>)
set_target_properties(MusAirSCore PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

# Unity build: apply it to the application core only. An in-tree Mustard gets
# the same setting through MUSTARD_UNITY_BUILD / MUSTARD_FULL_UNITY_BUILD
# (forwarded in MusAirSLookForPackage). Setting CMAKE_UNITY_BUILD globally here
# would also enable unity build for the Mustard targets.
set_target_properties(MusAirSCore PROPERTIES UNITY_BUILD ${MUSAIRS_UNITY_BUILD})
if(MUSAIRS_UNITY_BUILD)
    if(MUSAIRS_FULL_UNITY_BUILD)
        set_target_properties(MusAirSCore PROPERTIES UNITY_BUILD_BATCH_SIZE 0)
        message(STATUS "Unity build enabled for MusAirS (batch size: unlimited)")
    else()
        set_target_properties(MusAirSCore PROPERTIES UNITY_BUILD_BATCH_SIZE 8)
        message(STATUS "Unity build enabled for MusAirS (batch size: 8)")
    endif()
endif()

# The executable only contains main; its usage requirements (include paths,
# Mustard, CRMC, and feature definitions) come from the core object library.
target_link_libraries(MusAirS PRIVATE MusAirSCore)
set_target_properties(MusAirS PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

# IPO/LTO: same reasoning as for unity build, scope it to the MusAirS core and
# executable so an in-tree Mustard keeps its own MUSTARD_ENABLE_IPO policy.
if(MUSAIRS_ENABLE_IPO AND MUSAIRS_ENABLE_IPO_SUPPORTED)
    set_property(TARGET MusAirSCore PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    set_property(TARGET MusAirS PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

# EPOS.LHC-R data for a source-built CRMC.
if(MUSAIRS_USE_CRMC AND MUSAIRS_CRMC_FROM_SOURCE)
    set(MUSAIRS_CRMC_BUILD_DATA_DIR ${CMAKE_BINARY_DIR}/share/MusAirS/crmc)
    set(MUSAIRS_CRMC_EPOSLHCR_TABLES
        epos.inics epos.inics.nf epos.inidi epos.iniev epos.inirj
        epos.inirj.nf epos.initl idt.dt idresi.dt idky5.dt tables.dat)
    file(MAKE_DIRECTORY ${MUSAIRS_CRMC_BUILD_DATA_DIR})
    set(MUSAIRS_CRMC_BUILD_DATA_FILES "")
    foreach(table IN LISTS MUSAIRS_CRMC_EPOSLHCR_TABLES)
        configure_file(
            ${MUSAIRS_CRMC_SOURCE_DIR}/tabs/${table}
            ${MUSAIRS_CRMC_BUILD_DATA_DIR}/${table}
            COPYONLY)
        list(APPEND MUSAIRS_CRMC_BUILD_DATA_FILES ${MUSAIRS_CRMC_BUILD_DATA_DIR}/${table})
    endforeach()
    set(CRMC_TABDIR ${MUSAIRS_CRMC_BUILD_DATA_DIR})
    configure_file(
        ${MUSAIRS_CRMC_SOURCE_DIR}/src/crmc.param.in
        ${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param
        @ONLY)
    unset(CRMC_TABDIR)

    file(RELATIVE_PATH MUSAIRS_CRMC_BUILD_PARAM_RELATIVE
        "${CMAKE_CURRENT_BINARY_DIR}"
        "${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param")
    file(RELATIVE_PATH MUSAIRS_CRMC_INSTALL_PARAM_RELATIVE
        "${CMAKE_INSTALL_FULL_BINDIR}"
        "${CMAKE_INSTALL_FULL_DATAROOTDIR}/MusAirS/crmc/crmc.param")
    target_compile_definitions(MusAirSCore PRIVATE
        "MUSAIRS_CRMC_BUILD_PARAM_RELATIVE=\"${MUSAIRS_CRMC_BUILD_PARAM_RELATIVE}\""
        "MUSAIRS_CRMC_INSTALL_PARAM_RELATIVE=\"${MUSAIRS_CRMC_INSTALL_PARAM_RELATIVE}\"")
elseif(MUSAIRS_USE_CRMC)
    # System CRMC: the installed share/crmc and etc/crmc.param are used directly.
    message(STATUS "MusAirS will use the installed CRMC data at ${CRMC_DATA_DIR}.")
endif()

# Copy the whole scripts directory to the build directory at build time, so a
# newly added macro, script or data file is picked up without re-configuring.
# The macros and the primary-spectrum builder land at the build root; the
# numerical tables land in data/, relative to the build directory, where the
# builder reads them.
add_custom_target(MusAirSCopyScripts ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/scripts ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Copying MusAirS scripts to the build directory")

if(MUSAIRS_BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# =============================================================================
# Install
# =============================================================================

include(GNUInstallDirs)
install(TARGETS MusAirS RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${PROJECT_SOURCE_DIR}/scripts/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS)
install(FILES ${PROJECT_SOURCE_DIR}/COPYING DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/MusAirS)
install(FILES ${PROJECT_SOURCE_DIR}/README.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/MusAirS)
if(MUSAIRS_USE_CRMC AND MUSAIRS_CRMC_FROM_SOURCE)
    install(FILES ${MUSAIRS_CRMC_BUILD_DATA_FILES}
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/crmc)
    install(CODE "
        file(READ \"${MUSAIRS_CRMC_SOURCE_DIR}/src/crmc.param.in\" _musairs_crmc_param)
        string(REPLACE \"@CRMC_TABDIR@\" \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/crmc\" _musairs_crmc_param \"\${_musairs_crmc_param}\")
        file(WRITE \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/crmc/crmc.param\" \"\${_musairs_crmc_param}\")
    ")
endif()
