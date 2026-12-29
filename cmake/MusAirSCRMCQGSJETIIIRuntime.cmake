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

# QGSJET-III model runtime: its env script, cross-section table and raw CRMC
# tables. Raw CRMC tables are shared through MusAirSCRMCRuntime.cmake.

if(NOT MUSAIRS_USE_CRMC)
    return()
endif()

include_guard(GLOBAL)
include(MusAirSCRMCRuntime)

set(musairs_qgsjet_iii_env_script_name "musairs-env-qgsjet-iii.sh")

file(GLOB musairs_qgsjet_iii_table_files CONFIGURE_DEPENDS
    RELATIVE ${PROJECT_SOURCE_DIR}
    ${MUSAIRS_DATA_DIR}/crmc/qgsjet-iii-*.csv)
list(LENGTH musairs_qgsjet_iii_table_files musairs_qgsjet_iii_table_count)
if(NOT musairs_qgsjet_iii_table_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one QGSJET-III cross-section table under data/crmc/, "
        "found ${musairs_qgsjet_iii_table_count}: ${musairs_qgsjet_iii_table_files}")
endif()
list(GET musairs_qgsjet_iii_table_files 0 musairs_qgsjet_iii_table_relative_path)
unset(musairs_qgsjet_iii_table_count)

list(APPEND MUSAIRS_CRMC_SOURCE_RAW_TABLES sectnu-III)
list(APPEND MUSAIRS_CRMC_SOURCE_LZMA_TABLES qgsdat-III)

musairs_crmc_configure_model_environment(
    MUSAIRS_QGSJETIII
    "${musairs_qgsjet_iii_env_script_name}"
    "${musairs_qgsjet_iii_table_relative_path}")
