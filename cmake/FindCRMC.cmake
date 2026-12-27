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

# Find an installed, patched CRMC of the required version. CPMFindPackage uses
# this module first and builds CRMC from source if no usable package is found.
# The installed CRMCinterface.h is the source of truth for the static/shared
# mode, so a prefix must contain headers and libraries of one mode only. CRMC's
# own version fields are not bumped for the patched release, hence the patch
# version and patch base version markers; CRMCconfig.h records CRMC_EXT_RNDM.

include(FindPackageHandleStandardArgs)

if(NOT DEFINED MUSAIRS_CRMC_PATCH_VERSION)
    if(NOT DEFINED CRMC_FIND_VERSION)
        set(CRMC_FIND_VERSION 2.2.1)
    endif()
    set(_musairs_crmc_patch_file
        "${CMAKE_CURRENT_LIST_DIR}/patches/crmc-v${CRMC_FIND_VERSION}-musairs.patch")
    if(NOT EXISTS "${_musairs_crmc_patch_file}")
        set(CRMC_FOUND FALSE)
        return()
    endif()
    file(READ "${_musairs_crmc_patch_file}" _musairs_crmc_patch_text)
    string(REGEX MATCH "#define[ \t]+CRMC_MUSAIRS_PATCH_VERSION[ \t]+([0-9]+)"
        _musairs_crmc_patch_version_match "${_musairs_crmc_patch_text}")
    if(NOT _musairs_crmc_patch_version_match)
        set(CRMC_FOUND FALSE)
        return()
    endif()
    set(MUSAIRS_CRMC_PATCH_VERSION "${CMAKE_MATCH_1}")
endif()

find_path(CRMC_INCLUDE_DIR
    NAMES CRMCinterface.h
    PATH_SUFFIXES include/crmc)

if(NOT CRMC_INCLUDE_DIR)
    set(CRMC_FOUND FALSE)
    return()
endif()

string(REPLACE "." "\\." _crmc_version_regex "${CRMC_FIND_VERSION}")
file(STRINGS "${CRMC_INCLUDE_DIR}/CRMCinterface.h" _crmc_interface_lines)
list(FILTER _crmc_interface_lines INCLUDE
    REGEX "^#define[ \t]+CRMC_MUSAIRS_PATCH_VERSION[ \t]+${MUSAIRS_CRMC_PATCH_VERSION}[ \t]*$")
list(LENGTH _crmc_interface_lines _crmc_patch_version_matches)
file(STRINGS "${CRMC_INCLUDE_DIR}/CRMCinterface.h" _crmc_interface_base_lines)
list(FILTER _crmc_interface_base_lines INCLUDE
    REGEX "^#define[ \t]+CRMC_MUSAIRS_PATCH_BASE_VERSION[ \t]+\"${_crmc_version_regex}\"[ \t]*$")
list(LENGTH _crmc_interface_base_lines _crmc_base_version_matches)
if(_crmc_patch_version_matches EQUAL 0 OR _crmc_base_version_matches EQUAL 0)
    message(STATUS
        "Ignoring the CRMC installation at '${CRMC_INCLUDE_DIR}': it is not the patched v${CRMC_FIND_VERSION} source.")
    set(CRMC_FOUND FALSE)
    return()
endif()

if(NOT EXISTS "${CRMC_INCLUDE_DIR}/CRMCconfig.h")
    message(STATUS
        "Ignoring the CRMC installation at '${CRMC_INCLUDE_DIR}': CRMCconfig.h is missing.")
    set(CRMC_FOUND FALSE)
    return()
endif()

file(STRINGS "${CRMC_INCLUDE_DIR}/CRMCconfig.h" _crmc_config_lines)
list(FILTER _crmc_config_lines INCLUDE REGEX "^#define[ \t]+CRMC_EXT_RNDM[ \t]*$")
list(LENGTH _crmc_config_lines _crmc_ext_rndm_matches)
if(_crmc_ext_rndm_matches EQUAL 0)
    message(STATUS
        "Ignoring the CRMC installation at '${CRMC_INCLUDE_DIR}': it was not built with CRMC_EXT_RNDM=ON.")
    set(CRMC_FOUND FALSE)
    return()
endif()

file(STRINGS "${CRMC_INCLUDE_DIR}/CRMCconfig.h" _crmc_config_static_lines)
list(FILTER _crmc_config_static_lines INCLUDE REGEX "^#define[ \t]+CRMC_STATIC[ \t]*$")
list(LENGTH _crmc_config_static_lines _crmc_static_matches)
if(_crmc_static_matches GREATER 0)
    set(CRMC_STATIC TRUE)
    set(_crmc_lib_suffix lib/static)
    set(_crmc_crmc_name libCrmc.a)
    set(_crmc_basic_name libCrmcBasic.a)
else()
    set(CRMC_STATIC FALSE)
    set(_crmc_lib_suffix lib)
    set(_crmc_crmc_name libCrmc.so)
    set(_crmc_basic_name libCrmcBasic.so)
endif()
set(CRMC_VERSION "${CRMC_FIND_VERSION}")

find_path(CRMC_DATA_DIR
    NAMES tables.dat
    PATH_SUFFIXES share/crmc)
find_file(CRMC_CRMCLIB
    NAMES ${_crmc_crmc_name}
    PATH_SUFFIXES ${_crmc_lib_suffix})
find_file(CRMC_CRMCLIBBASIC
    NAMES ${_crmc_basic_name}
    PATH_SUFFIXES ${_crmc_lib_suffix})
if(CRMC_STATIC)
    find_file(CRMC_QGSJETLIB
        NAMES libQgsjetIII.a
        PATH_SUFFIXES ${_crmc_lib_suffix})
else()
    find_file(CRMC_QGSJETLIB
        NAMES libQgsjetIII.so
        PATH_SUFFIXES ${_crmc_lib_suffix})
endif()
if(NOT CRMC_STATIC)
    find_file(CRMC_EPOSLIB
        NAMES libEpos.so
        PATH_SUFFIXES ${_crmc_lib_suffix})
endif()

if(CRMC_DATA_DIR)
    set(_crmc_missing_data "")
    foreach(_crmc_data
        qgsdat-III sectnu-III idt.dt idresi.dt idky5.dt tables.dat
        epos.inics epos.inics.nf epos.inidi epos.iniev epos.inirj epos.inirj.nf epos.initl)
        if(NOT EXISTS "${CRMC_DATA_DIR}/${_crmc_data}")
            list(APPEND _crmc_missing_data "${_crmc_data}")
        endif()
    endforeach()
    if(_crmc_missing_data)
        message(STATUS
            "Ignoring the CRMC installation at '${CRMC_INCLUDE_DIR}': CRMC data are missing: ${_crmc_missing_data}.")
        set(CRMC_FOUND FALSE)
        return()
    endif()
    unset(_crmc_data)
    unset(_crmc_missing_data)
endif()

if(CRMC_STATIC)
    # QgsjetIII is a separate archive; Epos is compiled into Crmc/CrmcBasic.
    set(_crmc_required_vars
        CRMC_INCLUDE_DIR CRMC_DATA_DIR CRMC_CRMCLIB CRMC_CRMCLIBBASIC CRMC_QGSJETLIB)
else()
    set(_crmc_required_vars
        CRMC_INCLUDE_DIR CRMC_DATA_DIR CRMC_CRMCLIB CRMC_CRMCLIBBASIC CRMC_QGSJETLIB CRMC_EPOSLIB)
endif()

find_package_handle_standard_args(CRMC
    REQUIRED_VARS ${_crmc_required_vars}
    VERSION_VAR CRMC_VERSION)

if(NOT CRMC_FOUND)
    return()
endif()

add_library(CRMC::Crmc UNKNOWN IMPORTED)
set_target_properties(CRMC::Crmc PROPERTIES
    IMPORTED_LOCATION "${CRMC_CRMCLIB}")

add_library(CRMC::CRMC INTERFACE IMPORTED)
set_target_properties(CRMC::CRMC PROPERTIES
    CRMC_STATIC ${CRMC_STATIC}
    INTERFACE_INCLUDE_DIRECTORIES "${CRMC_INCLUDE_DIR}")

if(CRMC_STATIC)
    add_library(CRMC::CrmcBasic UNKNOWN IMPORTED)
    set_target_properties(CRMC::CrmcBasic PROPERTIES
        IMPORTED_LOCATION "${CRMC_CRMCLIBBASIC}")
    add_library(CRMC::QgsjetIII UNKNOWN IMPORTED)
    set_target_properties(CRMC::QgsjetIII PROPERTIES
        IMPORTED_LOCATION "${CRMC_QGSJETLIB}")
    target_link_libraries(CRMC::CRMC INTERFACE
        "$<LINK_GROUP:RESCAN,CRMC::Crmc,CRMC::CrmcBasic,CRMC::QgsjetIII>"
        ${CMAKE_DL_LIBS})
else()
    # CRMCinterface loads the selected model library with dlopen. Linking all
    # model libraries directly would make their duplicated Fortran model
    # dispatchers contend for the same symbol, so link only libCrmc and let
    # CRMC open QgsjetIII or Epos at runtime.
    target_link_libraries(CRMC::CRMC INTERFACE
        CRMC::Crmc
        ${CMAKE_DL_LIBS})
    get_filename_component(_crmc_lib_dir "${CRMC_CRMCLIB}" DIRECTORY)
    target_link_options(CRMC::CRMC INTERFACE "-Wl,-rpath,${_crmc_lib_dir}")
endif()
