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

# Find an installed, patched CRMC of the required version. CPMFindPackage uses this module first
# and builds CRMC from source if the module does not find a usable package. The
# installed CRMCinterface.h is the source of truth for the static/shared mode,
# so a prefix must contain the headers and libraries of one mode only. CRMC's
# own version fields are not sufficient because the patch release still reports the older patch version,
# hence the additional patch markers.

include(FindPackageHandleStandardArgs)

find_path(CRMC_INCLUDE_DIR
    NAMES CRMCinterface.h
    PATH_SUFFIXES include/crmc)

if(NOT CRMC_INCLUDE_DIR)
    set(CRMC_FOUND FALSE)
    return()
endif()

file(READ "${CRMC_INCLUDE_DIR}/CRMCinterface.h" _crmc_interface_header)
string(REPLACE "." "\\." _crmc_version_regex "${CRMC_FIND_VERSION}")
if(NOT _crmc_interface_header MATCHES "#define[ \t]+CRMC_MUSAIRS_RESEED_API_VERSION[ \t]+1" OR
   NOT _crmc_interface_header MATCHES "#define[ \t]+CRMC_MUSAIRS_PATCH_BASE_VERSION[ \t]+\"${_crmc_version_regex}\"")
    message(STATUS
        "Ignoring the CRMC installation at '${CRMC_INCLUDE_DIR}': it is not the patched v${CRMC_FIND_VERSION} source.")
    set(CRMC_FOUND FALSE)
    return()
endif()

file(READ "${CRMC_INCLUDE_DIR}/CRMCconfig.h" _crmc_config_header)
if(_crmc_config_header MATCHES "#define[ \t]+CRMC_STATIC")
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
find_file(CRMC_PARAM_FILE
    NAMES crmc.param
    PATH_SUFFIXES etc)
find_file(CRMC_CRMCLIB
    NAMES ${_crmc_crmc_name}
    PATH_SUFFIXES ${_crmc_lib_suffix})
find_file(CRMC_CRMCLIBBASIC
    NAMES ${_crmc_basic_name}
    PATH_SUFFIXES ${_crmc_lib_suffix})
if(NOT CRMC_STATIC)
    find_file(CRMC_EPOSLIB
        NAMES libEpos.so
        PATH_SUFFIXES ${_crmc_lib_suffix})
endif()

if(CRMC_STATIC)
    set(_crmc_required_vars
        CRMC_INCLUDE_DIR CRMC_DATA_DIR CRMC_PARAM_FILE CRMC_CRMCLIB CRMC_CRMCLIBBASIC)
else()
    set(_crmc_required_vars
        CRMC_INCLUDE_DIR CRMC_DATA_DIR CRMC_PARAM_FILE CRMC_CRMCLIB CRMC_CRMCLIBBASIC CRMC_EPOSLIB)
endif()

find_package_handle_standard_args(CRMC
    REQUIRED_VARS ${_crmc_required_vars}
    VERSION_VAR CRMC_VERSION)

if(NOT CRMC_FOUND)
    return()
endif()

if(CRMC_STATIC)
    find_package(Boost 1.35 REQUIRED
        COMPONENTS filesystem iostreams system program_options)
    set(CRMC_BOOST_LIBRARIES
        Boost::filesystem Boost::iostreams Boost::system Boost::program_options)
endif()


add_library(CRMC::Crmc UNKNOWN IMPORTED)
set_target_properties(CRMC::Crmc PROPERTIES
    IMPORTED_LOCATION "${CRMC_CRMCLIB}")
add_library(CRMC::CrmcBasic UNKNOWN IMPORTED)
set_target_properties(CRMC::CrmcBasic PROPERTIES
    IMPORTED_LOCATION "${CRMC_CRMCLIBBASIC}")
if(NOT CRMC_STATIC)
    add_library(CRMC::Epos UNKNOWN IMPORTED)
    set_target_properties(CRMC::Epos PROPERTIES
        IMPORTED_LOCATION "${CRMC_EPOSLIB}")
endif()

add_library(CRMC::CRMC INTERFACE IMPORTED)
set_target_properties(CRMC::CRMC PROPERTIES
    CRMC_STATIC ${CRMC_STATIC}
    INTERFACE_INCLUDE_DIRECTORIES "${CRMC_INCLUDE_DIR}")

if(CRMC_STATIC)
    target_link_libraries(CRMC::CRMC INTERFACE
        "$<LINK_GROUP:RESCAN,CRMC::Crmc,CRMC::CrmcBasic>"
        ${CRMC_BOOST_LIBRARIES}
        ${CMAKE_DL_LIBS})
else()
    target_link_libraries(CRMC::CRMC INTERFACE
        CRMC::Crmc CRMC::CrmcBasic CRMC::Epos
        ${CMAKE_DL_LIBS})
    get_filename_component(_crmc_lib_dir "${CRMC_CRMCLIB}" DIRECTORY)
    target_link_options(CRMC::CRMC INTERFACE "-Wl,-rpath,${_crmc_lib_dir}")
endif()
