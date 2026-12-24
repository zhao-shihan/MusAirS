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

include_guard(GLOBAL)

# Generic CRMC runtime helpers. Model-specific runtime data, environment
# scripts and table paths live in a model module such as
# MusAirSCRMCEPOSLHCRRuntime.cmake; this module only provides shared helpers.

# Configure one build-tree or install-tree CRMC environment script. The template
# locates its own directory; the caller supplies the model-specific CRMC
# parameter/data expressions and the table path relative to the script.
function(musairs_crmc_configure_env_script output param_expr data_expr table_relative_path ld_library_path_line)
    set(MUSAIRS_CRMC_PARAM_EXPR "${param_expr}")
    set(MUSAIRS_CRMC_DATA_EXPR "${data_expr}")
    set(MUSAIRS_CRMC_TABLE_RELATIVE_PATH "${table_relative_path}")
    set(MUSAIRS_CRMC_LD_LIBRARY_PATH_LINE "${ld_library_path_line}")
    configure_file(
        ${MUSAIRS_CMAKE_MODULE_PATH}/musairs-env.sh.in
        ${output}
        @ONLY)
    file(CHMOD ${output} PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
endfunction()

# Write a small wrapper that sources a build-tree model environment script and
# executes a command with those variables set.
function(musairs_crmc_write_test_env_wrapper output env_script)
    file(WRITE ${output}
        "#!/usr/bin/env bash\n"
        "source \"${env_script}\"\n"
        "exec \"\$@\"\n")
    file(CHMOD ${output} PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
endfunction()
