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

set(musairs_epos_lhc_r_env_script_name "musairs-env-epos-lhc-r.sh")

file(GLOB musairs_epos_lhc_r_table_files CONFIGURE_DEPENDS
    RELATIVE ${PROJECT_SOURCE_DIR}
    ${MUSAIRS_DATA_DIR}/crmc/epos-lhc-r-*.csv)
list(LENGTH musairs_epos_lhc_r_table_files musairs_epos_lhc_r_table_count)
if(NOT musairs_epos_lhc_r_table_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one EPOS.LHC-R cross-section table under data/crmc/, "
        "found ${musairs_epos_lhc_r_table_count}: ${musairs_epos_lhc_r_table_files}")
endif()
list(GET musairs_epos_lhc_r_table_files 0 musairs_epos_lhc_r_table_relative_path)
unset(musairs_epos_lhc_r_table_count)

list(APPEND MUSAIRS_CRMC_SOURCE_RAW_TABLES
    epos.inics epos.inics.nf epos.inidi epos.iniev epos.inirj
    epos.inirj.nf epos.initl)

musairs_crmc_configure_model_environment(
    MUSAIRS_EPOSLHCR
    "${musairs_epos_lhc_r_env_script_name}"
    "${musairs_epos_lhc_r_table_relative_path}")
