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

# EPOS.LHC-R model runtime: its env script and cross-section table. Raw CRMC
# tables are shared through MusAirSCRMCRuntime.cmake.

if(NOT MUSAIRS_USE_CRMC)
    return()
endif()

include_guard(GLOBAL)
include(MusAirSCRMCRuntime)

set(MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME "musairs-env-epos-lhc-r.sh")

file(GLOB MUSAIRS_EPOSLHCR_TABLE_FILES CONFIGURE_DEPENDS
    RELATIVE ${PROJECT_SOURCE_DIR}
    ${MUSAIRS_DATA_DIR}/crmc/epos-lhc-r-*.csv)
list(LENGTH MUSAIRS_EPOSLHCR_TABLE_FILES _musairs_epos_lhc_r_table_count)
if(NOT _musairs_epos_lhc_r_table_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one EPOS.LHC-R cross-section table under data/crmc/, "
        "found ${_musairs_epos_lhc_r_table_count}: ${MUSAIRS_EPOSLHCR_TABLE_FILES}")
endif()
list(GET MUSAIRS_EPOSLHCR_TABLE_FILES 0 MUSAIRS_EPOSLHCR_TABLE_RELATIVE_PATH)
unset(_musairs_epos_lhc_r_table_count)

list(APPEND MUSAIRS_CRMC_SOURCE_RAW_TABLES
    epos.inics epos.inics.nf epos.inidi epos.iniev epos.inirj
    epos.inirj.nf epos.initl)

musairs_crmc_configure_model_environment(
    MUSAIRS_EPOSLHCR
    "${MUSAIRS_EPOSLHCR_ENV_SCRIPT_NAME}"
    "${MUSAIRS_EPOSLHCR_TABLE_RELATIVE_PATH}")
