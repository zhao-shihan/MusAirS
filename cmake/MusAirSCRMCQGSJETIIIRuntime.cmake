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

set(MUSAIRS_QGSJETIII_ENV_SCRIPT_NAME "musairs-env-qgsjet-iii.sh")

file(GLOB MUSAIRS_QGSJETIII_TABLE_FILES CONFIGURE_DEPENDS
    RELATIVE ${PROJECT_SOURCE_DIR}
    ${MUSAIRS_DATA_DIR}/crmc/qgsjet-iii-*.csv)
list(LENGTH MUSAIRS_QGSJETIII_TABLE_FILES _musairs_qgsjet_iii_table_count)
if(NOT _musairs_qgsjet_iii_table_count EQUAL 1)
    message(FATAL_ERROR
        "Expected exactly one QGSJET-III cross-section table under data/crmc/, "
        "found ${_musairs_qgsjet_iii_table_count}: ${MUSAIRS_QGSJETIII_TABLE_FILES}")
endif()
list(GET MUSAIRS_QGSJETIII_TABLE_FILES 0 MUSAIRS_QGSJETIII_TABLE_RELATIVE_PATH)
unset(_musairs_qgsjet_iii_table_count)

list(APPEND MUSAIRS_CRMC_SOURCE_RAW_TABLES sectnu-III)
list(APPEND MUSAIRS_CRMC_SOURCE_LZMA_TABLES qgsdat-III)

musairs_crmc_configure_model_environment(
    MUSAIRS_QGSJETIII
    "${MUSAIRS_QGSJETIII_ENV_SCRIPT_NAME}"
    "${MUSAIRS_QGSJETIII_TABLE_RELATIVE_PATH}")
