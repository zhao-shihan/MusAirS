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

# This module finds Mustard and CRMC with CPM.cmake. CPMFindPackage first tries
# an installed package (find_package), and otherwise downloads the pinned tag
# into the CPM source cache (.cache/cpm by default), so later configures do not
# need the network. ROOT, Geant4, MPI, Eigen, fmt, ... are found by Mustard and
# propagated through Mustard::Mustard.

# Avoid reusing packages registered in the CMake user package registry (e.g. a
# build-tree Mustard left behind by a previous configure of another project).
set(CMAKE_FIND_PACKAGE_NO_PACKAGE_REGISTRY ON)

# CPM.cmake, for package management (same version as Mustard).
file(DOWNLOAD
    https://github.com/cpm-cmake/CPM.cmake/releases/download/v0.43.2/CPM.cmake
    ${MUSAIRS_CMAKE_MODULE_PATH}/CPM.cmake
    EXPECTED_HASH SHA256=49a3bef91ceb65bb66d57255e12d1ffd22abc2f6408fa9fe4534c544a2f232aa)
set(CPM_SOURCE_CACHE "${PROJECT_SOURCE_DIR}/.cache/cpm" CACHE PATH "CPM source cache directory")
include(CPM)

# =============================================================================
# Mustard
# =============================================================================

# OPTIONS only configure an in-tree build of Mustard; they are ignored when an
# installed Mustard is found, whose configuration is already fixed.
set(MUSAIRS_MUSTARD_MINIMUM_REQUIRED 0.26.1226)
CPMFindPackage(
    NAME Mustard
    GITHUB_REPOSITORY zhao-shihan/Mustard
    VERSION ${MUSAIRS_MUSTARD_MINIMUM_REQUIRED}
    EXCLUDE_FROM_ALL ON
    OPTIONS "MUSTARD_UNITY_BUILD ${MUSAIRS_UNITY_BUILD}"
            "MUSTARD_FULL_UNITY_BUILD ${MUSAIRS_FULL_UNITY_BUILD}"
            "MUSTARD_USE_FFTW OFF"
            "MUSTARD_USE_SHARED_MSVC_RT ${MUSAIRS_USE_SHARED_MSVC_RT}")

# Mustard's own Geant4 requirement is only 11.0, so check the version here.
find_package(Geant4 11.2 CONFIG REQUIRED)

if(NOT MUSAIRS_USE_CRMC)
    return()
endif()

# =============================================================================
# CRMC
# =============================================================================

# Keep CRMC last: its CMakeLists.txt installs its own module path, which is
# restored immediately after the package is resolved.
set(_musairs_cmake_module_path "${CMAKE_MODULE_PATH}")
list(REMOVE_ITEM _musairs_cmake_module_path "${MUSAIRS_CMAKE_MODULE_PATH}")
set(MUSAIRS_CRMC_MINIMUM_REQUIRED 2.2.1)
set(_musairs_crmc_patch_file
    "${MUSAIRS_CMAKE_MODULE_PATH}/patches/crmc-v${MUSAIRS_CRMC_MINIMUM_REQUIRED}-musairs.patch")
file(READ "${_musairs_crmc_patch_file}" _musairs_crmc_patch_text)
string(REGEX MATCH "#define[ \t]+CRMC_MUSAIRS_PATCH_VERSION[ \t]+([0-9]+)"
    _musairs_crmc_patch_version_match "${_musairs_crmc_patch_text}")
if(NOT _musairs_crmc_patch_version_match)
    message(FATAL_ERROR
        "Cannot determine the CRMC patch version from '${_musairs_crmc_patch_file}'.")
endif()
set(MUSAIRS_CRMC_PATCH_VERSION "${CMAKE_MATCH_1}")
unset(_musairs_crmc_patch_text)
unset(_musairs_crmc_patch_version_match)
# CPM's default source-cache key hashes the origin arguments, which include the
# patch file path passed through PATCH_COMMAND. Use a content-addressed patch
# path so the default key changes with the patch contents.
set(_musairs_crmc_patch_dir "${PROJECT_SOURCE_DIR}/.cache/musairs/patches")
file(MAKE_DIRECTORY "${_musairs_crmc_patch_dir}")
file(SHA256 "${_musairs_crmc_patch_file}" _musairs_crmc_patch_sha256)
set(_musairs_crmc_patch_copy "${_musairs_crmc_patch_dir}/${_musairs_crmc_patch_sha256}.patch")
configure_file("${_musairs_crmc_patch_file}" "${_musairs_crmc_patch_copy}" COPYONLY)
# Do not generate install rules for the CPM-built CRMC; MusAirS installs the
# CRMC raw data and cross-section tables itself.
if(DEFINED CMAKE_SKIP_INSTALL_RULES)
    set(_musairs_crmc_saved_skip_install_rules "${CMAKE_SKIP_INSTALL_RULES}")
endif()
set(CMAKE_SKIP_INSTALL_RULES ON)
CPMFindPackage(
    NAME CRMC
    VERSION ${MUSAIRS_CRMC_MINIMUM_REQUIRED}
    GIT_REPOSITORY https://gitlab.iap.kit.edu/AirShowerPhysics/crmc.git
    GIT_TAG v${MUSAIRS_CRMC_MINIMUM_REQUIRED}
    PATCHES ${_musairs_crmc_patch_copy}
    OPTIONS
        "CRMC_STATIC ON"
        "CRMC_PROG OFF"
        "CRMC_QGSJETIII ON"
        "CRMC_EXT_RNDM ON"
        "CRMC_ENABLE_HepMC OFF"
        "CRMC_ENABLE_HepMC3 OFF"
        "CRMC_ENABLE_Rivet OFF"
        "HepMC_HEPEVT_SIZE ${MUSAIRS_CRMC_HEPEVT_SIZE}"
        "BUILD_TESTING OFF"
        "CMAKE_DISABLE_FIND_PACKAGE_Fastjet ON"
    EXCLUDE_FROM_ALL ON)
if(DEFINED _musairs_crmc_saved_skip_install_rules)
    set(CMAKE_SKIP_INSTALL_RULES "${_musairs_crmc_saved_skip_install_rules}")
    unset(_musairs_crmc_saved_skip_install_rules)
else()
    unset(CMAKE_SKIP_INSTALL_RULES)
endif()

# The patched CRMC release keeps its upstream version fields; the CPM package
# version carries the patched version instead.
if(CPM_PACKAGE_CRMC_VERSION)
    set(MUSAIRS_CRMC_VERSION "${CPM_PACKAGE_CRMC_VERSION}")
else()
    set(MUSAIRS_CRMC_VERSION "${MUSAIRS_CRMC_MINIMUM_REQUIRED}")
endif()
message(STATUS "MusAirS will use CRMC v${MUSAIRS_CRMC_VERSION}.")

if(DEFINED CRMC_SOURCE_DIR)
    list(REMOVE_ITEM _musairs_cmake_module_path "${CRMC_SOURCE_DIR}/CMakeModules")
endif()
set(CMAKE_MODULE_PATH ${_musairs_cmake_module_path} ${MUSAIRS_CMAKE_MODULE_PATH})
set(CMAKE_MODULE_PATH "${_musairs_cmake_module_path}" CACHE PATH "Module Path" FORCE)

if(TARGET Crmc)
    set(MUSAIRS_CRMC_FROM_SOURCE TRUE)
    set(MUSAIRS_CRMC_SOURCE_DIR ${CRMC_SOURCE_DIR})
    set(_musairs_crmc_static TRUE)
    set(_musairs_crmc_crmc Crmc)
    set(_musairs_crmc_basic CrmcBasic)
    # QgsjetIII is a separate static archive; Epos is compiled into Crmc/CrmcBasic.
    set(_musairs_crmc_qgsjetiii QgsjetIII)
    set(MUSAIRS_CRMC_INCLUDE_DIRECTORIES ${CRMC_SOURCE_DIR}/src ${CRMC_BINARY_DIR}/src)
    set(MUSAIRS_CRMC_CRMC_LIB_DIR "")
    if(MUSAIRS_CRMC_SILENCE_WARNINGS)
        # CRMC is third-party legacy code; silence its diagnostics without
        # weakening the warnings for MusAirS and Mustard targets.
        foreach(_musairs_crmc_target IN ITEMS Crmc CrmcBasic QgsjetIII)
            if(TARGET ${_musairs_crmc_target})
                target_compile_options(${_musairs_crmc_target} PRIVATE
                    "$<$<COMPILE_LANGUAGE:C>:-w>"
                    "$<$<COMPILE_LANGUAGE:CXX>:-w>"
                    "$<$<COMPILE_LANGUAGE:Fortran>:-w>")
            endif()
        endforeach()
        unset(_musairs_crmc_target)
    endif()
    message(STATUS "MusAirS will use the CPM-built static CRMC v${MUSAIRS_CRMC_VERSION}.")
else()
    set(MUSAIRS_CRMC_FROM_SOURCE FALSE)
    get_target_property(_musairs_crmc_static CRMC::CRMC CRMC_STATIC)
    if(_musairs_crmc_static STREQUAL "_musairs_crmc_static-NOTFOUND")
        message(FATAL_ERROR "The CRMC package did not report whether it is static or shared.")
    endif()
    set(MUSAIRS_CRMC_SYSTEM_DATA_DIR "${CRMC_DATA_DIR}")
    if(_musairs_crmc_static)
        set(_musairs_crmc_crmc CRMC::Crmc)
        set(_musairs_crmc_basic CRMC::CrmcBasic)
        set(_musairs_crmc_qgsjetiii CRMC::QgsjetIII)
        set(MUSAIRS_CRMC_INCLUDE_DIRECTORIES ${CRMC_INCLUDE_DIR})
        set(MUSAIRS_CRMC_CRMC_LIB_DIR "")
    else()
        set(MUSAIRS_CRMC_INCLUDE_DIRECTORIES "")
        get_filename_component(MUSAIRS_CRMC_CRMC_LIB_DIR "${CRMC_CRMCLIB}" DIRECTORY)
    endif()
    message(STATUS "MusAirS will use the installed CRMC at ${CRMC_INCLUDE_DIR}.")
endif()

if(_musairs_crmc_static)
    # CRMC enables Fortran inside its own CMake project, but CMake does not
    # propagate CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES from that subdirectory to
    # MusAirS. Enable it in the parent and link the static archives as a group.
    enable_language(Fortran)
    set(MUSAIRS_CRMC_LINK_LIBRARIES
        "$<LINK_GROUP:RESCAN,${_musairs_crmc_crmc},${_musairs_crmc_basic},${_musairs_crmc_qgsjetiii}>"
        ${CMAKE_DL_LIBS}
        ${CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES})
else()
    set(MUSAIRS_CRMC_LINK_LIBRARIES CRMC::CRMC)
endif()

set(MUSAIRS_CRMC_STATIC ${_musairs_crmc_static})
