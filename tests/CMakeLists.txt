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

file(GLOB_RECURSE MUSAIRS_TEST_SRC CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/MusAirS/Testing/*.c++)

add_executable(MusAirSTest
    MusAirSTest.c++
    ${MUSAIRS_TEST_SRC})
target_include_directories(MusAirSTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MusAirSTest PRIVATE MusAirS::Core)
musairs_apply_build_settings(MusAirSTest)

add_test(NAME MusAirS.TestNuclide COMMAND MusAirSTest TestNuclide)
add_test(NAME MusAirS.TestProjectile COMMAND MusAirSTest TestProjectile)
add_test(NAME MusAirS.TestEPOSLHCRConfiguration COMMAND MusAirSTest TestEPOSLHCRConfiguration)
add_test(NAME MusAirS.TestPhysicsListConfigurator COMMAND MusAirSTest TestPhysicsListConfigurator)
add_test(NAME MusAirS.TestCrossSectionTable COMMAND MusAirSTest TestCrossSectionTable)
if(MUSAIRS_USE_CRMC)
    add_test(NAME MusAirS.TestEPOSLHCRCrossSection
        COMMAND bash ${MUSAIRS_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSTest> TestEPOSLHCRCrossSection)
endif()
if(MPIEXEC_EXECUTABLE)
    add_test(NAME MusAirS.TestCrossSectionTableMPI
        COMMAND
            ${MPIEXEC_EXECUTABLE}
            ${MPIEXEC_NUMPROC_FLAG} 2
            ${MPIEXEC_PREFLAGS}
            $<TARGET_FILE:MusAirSTest> TestCrossSectionTable
            ${MPIEXEC_POSTFLAGS})
    set_tests_properties(MusAirS.TestCrossSectionTableMPI PROPERTIES
        ENVIRONMENT "OMPI_ALLOW_RUN_AS_ROOT=1;OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1;OMPI_MCA_rmaps_base_oversubscribe=1"
        TIMEOUT 120)
endif()
set_tests_properties(
    MusAirS.TestNuclide
    MusAirS.TestProjectile
    MusAirS.TestEPOSLHCRConfiguration
    MusAirS.TestPhysicsListConfigurator
    MusAirS.TestCrossSectionTable
    PROPERTIES TIMEOUT 120)
if(MUSAIRS_USE_CRMC)
    set_tests_properties(MusAirS.TestEPOSLHCRCrossSection PROPERTIES TIMEOUT 240)
endif()

if(UNIX)
    add_test(NAME MusAirS.Regression
        COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/run-tests.sh
            $<TARGET_FILE:MusAirS>
            ${MUSAIRS_USE_CRMC}
            ${CMAKE_CURRENT_BINARY_DIR}/regression)
    set_tests_properties(MusAirS.Regression PROPERTIES TIMEOUT 1200)
endif()
