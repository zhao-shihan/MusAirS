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

# Run create_primary_cosmic_ray.cxx through ROOT and redirect its output to
# LOG_FILE. Called by CMakeLists.txt with the following -D variables:
# ROOT_EXECUTABLE, SCRIPT, DATA_DIR, OUTPUT_FILE, LOG_FILE.

foreach(variable IN ITEMS ROOT_EXECUTABLE SCRIPT DATA_DIR OUTPUT_FILE LOG_FILE)
    if(NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
        message(FATAL_ERROR "Missing required variable ${variable}.")
    endif()
endforeach()

get_filename_component(log_directory "${LOG_FILE}" DIRECTORY)
file(MAKE_DIRECTORY "${log_directory}")
file(REMOVE "${LOG_FILE}")

execute_process(
    COMMAND "${ROOT_EXECUTABLE}" -l -b -q "${SCRIPT}(\"${DATA_DIR}\", \"${OUTPUT_FILE}\")"
    RESULT_VARIABLE result
    OUTPUT_FILE "${LOG_FILE}"
    ERROR_FILE "${LOG_FILE}")

if(NOT result STREQUAL "0")
    message(FATAL_ERROR "create_primary_cosmic_ray failed (exit code ${result}). See log: ${LOG_FILE}")
endif()
