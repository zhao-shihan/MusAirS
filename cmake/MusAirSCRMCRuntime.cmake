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

# Generic CRMC runtime helpers. Model modules declare their environment script,
# cross-section table and raw CRMC tables; this module owns the shared raw CRMC
# data directory, crmc.param generation and the common installation rules.

# Keep crmc.param, any source-built raw CRMC data and the cross-section tables
# together under data/crmc in both the build and installed trees.
set(MUSAIRS_CRMC_BUILD_DATA_DIR ${CMAKE_BINARY_DIR}/data/crmc)
set(MUSAIRS_CRMC_INSTALL_DATA_DIR ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS/data/crmc)
if(MUSAIRS_CRMC_FROM_SOURCE)
    set(MUSAIRS_CRMC_SOURCE_RAW_TABLES idt.dt idresi.dt idky5.dt tables.dat)
    set(MUSAIRS_CRMC_SOURCE_LZMA_TABLES "")
else()
    message(STATUS "MusAirS will use the installed CRMC data at ${MUSAIRS_CRMC_SYSTEM_DATA_DIR}.")
endif()

# Write a small wrapper that sources a build-tree model environment script and
# executes a command with those variables set.
function(musairs_crmc_write_test_env_wrapper output env_script)
    file(WRITE ${output}
        "#!/usr/bin/env bash\n"
        "source \"${env_script}\"\n"
        "exec \"\$@\"\n")
    file(CHMOD ${output} PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
endfunction()

# Configure one model's environment script and test wrapper. prefix receives
# the output variable prefix, for example MUSAIRS_QGSJETIII, producing
# <prefix>_BUILD_ENV_SCRIPT and <prefix>_TEST_ENV_WRAPPER. The script is also
# installed unchanged: it locates its own directory, and a source build keeps
# the CRMC raw data, crmc.param and cross-section tables together under data/crmc
# in both the build and installed trees.
function(musairs_crmc_configure_model_environment prefix env_script_name table_relative_path)
    # MusAirS always supplies its own crmc.param next to the tables; the
    # parameter file contains the absolute CRMC data paths.
    set(param_expr [["${_musairs_env_dir}/data/crmc/crmc.param"]])
    if(MUSAIRS_CRMC_CRMC_LIB_DIR)
        set(ld_suffix [[${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}]])
        set(ld_library_path_line "export LD_LIBRARY_PATH=\"${MUSAIRS_CRMC_CRMC_LIB_DIR}${ld_suffix}\"")
    else()
        set(ld_library_path_line "")
    endif()

    set(MUSAIRS_CRMC_PARAM_EXPR "${param_expr}")
    set(MUSAIRS_CRMC_TABLE_RELATIVE_PATH "${table_relative_path}")
    set(MUSAIRS_CRMC_LD_LIBRARY_PATH_LINE "${ld_library_path_line}")
    set(env_script ${CMAKE_BINARY_DIR}/${env_script_name})
    configure_file(
        ${MUSAIRS_CMAKE_TEMPLATE_PATH}/musairs-env.sh.in
        ${env_script}
        @ONLY)
    file(CHMOD ${env_script} PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)

    set(test_env_wrapper ${CMAKE_BINARY_DIR}/musairs-test-with-env-${env_script_name})
    musairs_crmc_write_test_env_wrapper(${test_env_wrapper} ${env_script})
    install(FILES ${env_script}
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/MusAirS
        PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)

    set(${prefix}_BUILD_ENV_SCRIPT ${env_script} PARENT_SCOPE)
    set(${prefix}_TEST_ENV_WRAPPER ${test_env_wrapper} PARENT_SCOPE)
endfunction()

# Copy the collected raw CRMC tables into the build data directory (source CRMC
# only), configure MusAirS's own crmc.param and install the parameter/data tree.
# Model modules append their tables to MUSAIRS_CRMC_SOURCE_RAW_TABLES or
# MUSAIRS_CRMC_SOURCE_LZMA_TABLES before this function is called.
function(musairs_crmc_prepare_data)
    set(_musairs_crmc_param_template ${MUSAIRS_CMAKE_TEMPLATE_PATH}/crmc.param.in)
    file(MAKE_DIRECTORY ${MUSAIRS_CRMC_BUILD_DATA_DIR})
    if(MUSAIRS_CRMC_FROM_SOURCE)
        foreach(table IN LISTS MUSAIRS_CRMC_SOURCE_RAW_TABLES)
            configure_file(
                ${MUSAIRS_CRMC_SOURCE_DIR}/tabs/${table}
                ${MUSAIRS_CRMC_BUILD_DATA_DIR}/${table}
                COPYONLY)
        endforeach()
        if(MUSAIRS_CRMC_SOURCE_LZMA_TABLES)
            find_program(MUSAIRS_UNLZMA_EXECUTABLE NAMES unlzma)
            if(NOT MUSAIRS_UNLZMA_EXECUTABLE)
                message(FATAL_ERROR "unlzma is required to unpack compressed CRMC tables.")
            endif()
            foreach(table IN LISTS MUSAIRS_CRMC_SOURCE_LZMA_TABLES)
                set(source ${MUSAIRS_CRMC_SOURCE_DIR}/tabs/${table}.lzma)
                set(target ${MUSAIRS_CRMC_BUILD_DATA_DIR}/${table})
                if(NOT EXISTS ${target} OR ${source} IS_NEWER_THAN ${target})
                    execute_process(
                        COMMAND ${MUSAIRS_UNLZMA_EXECUTABLE} -c ${source}
                        OUTPUT_FILE ${target}
                        RESULT_VARIABLE _musairs_unlzma_result)
                    if(NOT _musairs_unlzma_result EQUAL 0)
                        message(FATAL_ERROR "Failed to unpack CRMC table '${source}'.")
                    endif()
                endif()
            endforeach()
            unset(_musairs_unlzma_result)
        endif()
        set(CRMC_TABDIR ${MUSAIRS_CRMC_BUILD_DATA_DIR})
    else()
        set(CRMC_TABDIR ${MUSAIRS_CRMC_SYSTEM_DATA_DIR})
    endif()

    configure_file(
        ${_musairs_crmc_param_template}
        ${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param
        @ONLY)
    unset(CRMC_TABDIR)

    if(MUSAIRS_CRMC_FROM_SOURCE)
        configure_file(
            ${_musairs_crmc_param_template}
            ${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param.install.in
            COPYONLY)
        install(DIRECTORY ${MUSAIRS_CRMC_BUILD_DATA_DIR}/
            DESTINATION ${MUSAIRS_CRMC_INSTALL_DATA_DIR}
            PATTERN "crmc.param*" EXCLUDE
            PATTERN "*.csv" EXCLUDE)
        install(CODE "
            set(_musairs_crmc_data_dir \"${MUSAIRS_CRMC_INSTALL_DATA_DIR}\")
            if(IS_ABSOLUTE \"\${_musairs_crmc_data_dir}\")
                set(_musairs_crmc_install_root \"\${_musairs_crmc_data_dir}\")
            else()
                get_filename_component(_musairs_crmc_install_prefix \"\${CMAKE_INSTALL_PREFIX}\" ABSOLUTE)
                set(_musairs_crmc_install_root \"\${_musairs_crmc_install_prefix}/\${_musairs_crmc_data_dir}\")
            endif()
            set(_musairs_crmc_install_dir \"\$ENV{DESTDIR}\${_musairs_crmc_install_root}\")
            file(MAKE_DIRECTORY \"\${_musairs_crmc_install_dir}\")
            file(READ \"${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param.install.in\" _musairs_crmc_param)
            string(REPLACE \"@CRMC_TABDIR@\" \"\${_musairs_crmc_install_root}\" _musairs_crmc_param \"\${_musairs_crmc_param}\")
            file(WRITE \"\${_musairs_crmc_install_dir}/crmc.param\" \"\${_musairs_crmc_param}\")
        ")
    else()
        install(FILES ${MUSAIRS_CRMC_BUILD_DATA_DIR}/crmc.param
            DESTINATION ${MUSAIRS_CRMC_INSTALL_DATA_DIR})
    endif()
endfunction()
