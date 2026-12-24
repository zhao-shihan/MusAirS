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

# EPOS.LHC-R model runtime: its CRMC tables, env script, cross-section table
# and test environment wrapper. The generic CRMC helpers live in
# MusAirSCRMCRuntime.cmake; future models provide their own model module.

if(NOT MUSAIRS_USE_CRMC)
    return()
endif()

include_guard(GLOBAL)
include(MusAirSCRMCRuntime)

set(MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME "musairs-env-epos-lhc-r.sh")
set(MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR ${CMAKE_BINARY_DIR}/share/MusAirS/crmc)
set(MUSAIRS_EPOSLHCR_INSTALL_CRMC_DATA_DIR ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/crmc)
set(MUSAIRS_EPOSLHCR_CRMC_TABLES
    epos.inics epos.inics.nf epos.inidi epos.iniev epos.inirj
    epos.inirj.nf epos.initl idt.dt idresi.dt idky5.dt tables.dat)

# Discover the EPOS.LHC-R cross-section table relative to the repository root;
# model-specific data files carry the model name.
file(GLOB MUSAIRS_EPOSLHCR_TABLE_FILES CONFIGURE_DEPENDS
    RELATIVE ${PROJECT_SOURCE_DIR}
    ${MUSAIRS_DATA_DIR}/crmc/epos-lhc-r-*.csv)
list(LENGTH MUSAIRS_EPOSLHCR_TABLE_FILES _musairs_epos_table_count)
if(NOT _musairs_epos_table_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one EPOS.LHC-R cross-section table under data/crmc/, "
        "found ${_musairs_epos_table_count}: ${MUSAIRS_EPOSLHCR_TABLE_FILES}")
endif()
list(GET MUSAIRS_EPOSLHCR_TABLE_FILES 0 MUSAIRS_EPOSLHCR_TABLE_RELATIVE_PATH)
unset(_musairs_epos_table_count)

if(MUSAIRS_CRMC_FROM_SOURCE)
    file(MAKE_DIRECTORY ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR})
    foreach(table IN LISTS MUSAIRS_EPOSLHCR_CRMC_TABLES)
        configure_file(
            ${MUSAIRS_CRMC_SOURCE_DIR}/tabs/${table}
            ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR}/${table}
            COPYONLY)
    endforeach()
    set(CRMC_TABDIR ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR})
    configure_file(
        ${MUSAIRS_CRMC_SOURCE_DIR}/src/crmc.param.in
        ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR}/crmc.param
        @ONLY)
    configure_file(
        ${MUSAIRS_CRMC_SOURCE_DIR}/src/crmc.param.in
        ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR}/crmc.param.install.in
        COPYONLY)
    unset(CRMC_TABDIR)
    set(MUSAIRS_EPOSLHCR_INSTALL_PARAM_TEMPLATE ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR}/crmc.param.install.in)
else()
    message(STATUS "MusAirS will use the installed CRMC data at ${CRMC_DATA_DIR}.")
endif()

if(MUSAIRS_CRMC_FROM_SOURCE)
    set(MUSAIRS_EPOSLHCR_BUILD_PARAM_EXPR [["${_musairs_env_dir}/share/MusAirS/crmc/crmc.param"]])
    set(MUSAIRS_EPOSLHCR_BUILD_DATA_EXPR [["${_musairs_env_dir}/share/MusAirS/crmc"]])
    set(MUSAIRS_EPOSLHCR_INSTALL_PARAM_EXPR [["${_musairs_env_dir}/crmc/crmc.param"]])
    set(MUSAIRS_EPOSLHCR_INSTALL_DATA_EXPR [["${_musairs_env_dir}/crmc"]])
else()
    set(MUSAIRS_EPOSLHCR_BUILD_PARAM_EXPR "\"${MUSAIRS_CRMC_SYSTEM_PARAM_FILE}\"")
    set(MUSAIRS_EPOSLHCR_BUILD_DATA_EXPR "\"${MUSAIRS_CRMC_SYSTEM_DATA_DIR}\"")
    set(MUSAIRS_EPOSLHCR_INSTALL_PARAM_EXPR "\"${MUSAIRS_CRMC_SYSTEM_PARAM_FILE}\"")
    set(MUSAIRS_EPOSLHCR_INSTALL_DATA_EXPR "\"${MUSAIRS_CRMC_SYSTEM_DATA_DIR}\"")
endif()
if(MUSAIRS_CRMC_CRMC_LIB_DIR)
    set(_musairs_epos_ld_suffix [[${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}]])
    set(MUSAIRS_EPOSLHCR_LD_LIBRARY_PATH_LINE
        "export LD_LIBRARY_PATH=\"${MUSAIRS_CRMC_CRMC_LIB_DIR}${_musairs_epos_ld_suffix}\"")
    unset(_musairs_epos_ld_suffix)
else()
    set(MUSAIRS_EPOSLHCR_LD_LIBRARY_PATH_LINE "")
endif()

set(MUSAIRS_EPOSLHCR_BUILD_ENV_SCRIPT ${CMAKE_BINARY_DIR}/${MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME})
set(MUSAIRS_EPOSLHCR_INSTALL_ENV_SCRIPT ${CMAKE_BINARY_DIR}/${MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME}.install.sh)
musairs_crmc_configure_env_script(${MUSAIRS_EPOSLHCR_BUILD_ENV_SCRIPT}
    "${MUSAIRS_EPOSLHCR_BUILD_PARAM_EXPR}" "${MUSAIRS_EPOSLHCR_BUILD_DATA_EXPR}"
    "${MUSAIRS_EPOSLHCR_TABLE_RELATIVE_PATH}" "${MUSAIRS_EPOSLHCR_LD_LIBRARY_PATH_LINE}")
musairs_crmc_configure_env_script(${MUSAIRS_EPOSLHCR_INSTALL_ENV_SCRIPT}
    "${MUSAIRS_EPOSLHCR_INSTALL_PARAM_EXPR}" "${MUSAIRS_EPOSLHCR_INSTALL_DATA_EXPR}"
    "${MUSAIRS_EPOSLHCR_TABLE_RELATIVE_PATH}" "${MUSAIRS_EPOSLHCR_LD_LIBRARY_PATH_LINE}")

set(MUSAIRS_TEST_ENV_WRAPPER ${CMAKE_BINARY_DIR}/musairs-test-with-env.sh)
musairs_crmc_write_test_env_wrapper(${MUSAIRS_TEST_ENV_WRAPPER} ${MUSAIRS_EPOSLHCR_BUILD_ENV_SCRIPT})

install(FILES ${MUSAIRS_EPOSLHCR_INSTALL_ENV_SCRIPT}
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS
    RENAME ${MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME}
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)

if(MUSAIRS_CRMC_FROM_SOURCE)
    install(DIRECTORY ${MUSAIRS_EPOSLHCR_BUILD_CRMC_DATA_DIR}/
        DESTINATION ${MUSAIRS_EPOSLHCR_INSTALL_CRMC_DATA_DIR}
        PATTERN "crmc.param*" EXCLUDE)
    install(CODE "
        set(_musairs_crmc_install_dir \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${MUSAIRS_EPOSLHCR_INSTALL_CRMC_DATA_DIR}\")
        file(MAKE_DIRECTORY \"\${_musairs_crmc_install_dir}\")
        file(READ \"${MUSAIRS_EPOSLHCR_INSTALL_PARAM_TEMPLATE}\" _musairs_crmc_param)
        string(REPLACE \"@CRMC_TABDIR@\" \"\${CMAKE_INSTALL_PREFIX}/${MUSAIRS_EPOSLHCR_INSTALL_CRMC_DATA_DIR}\" _musairs_crmc_param \"\${_musairs_crmc_param}\")
        file(WRITE \"\${_musairs_crmc_install_dir}/crmc.param\" \"\${_musairs_crmc_param}\")
    ")
endif()
