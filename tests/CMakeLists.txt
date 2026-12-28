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
    ${CMAKE_CURRENT_SOURCE_DIR}/MusAirS/Testing/*/*.c++)

add_executable(MusAirSTest
    ${CMAKE_CURRENT_SOURCE_DIR}/MusAirS/Testing/MusAirSTest.c++
    ${MUSAIRS_TEST_SRC})
target_include_directories(MusAirSTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MusAirSTest PRIVATE MusAirS::Core)
add_dependencies(MusAirSTest MusAirSCopyResources)
musairs_apply_build_settings(MusAirSTest)

add_test(NAME MusAirS.TestPhysicsListConfigurator COMMAND MusAirSTest TestPhysicsListConfigurator)
set_tests_properties(MusAirS.TestPhysicsListConfigurator PROPERTIES
    TIMEOUT 120
    PASS_REGULAR_EXPRESSION "checks passed")

if(MUSAIRS_USE_CRMC)
    file(GLOB_RECURSE MUSAIRS_CRMC_TEST_SRC CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/MusAirSCRMC/Testing/*/*.c++)

    add_executable(MusAirSCRMCTest
        ${CMAKE_CURRENT_SOURCE_DIR}/MusAirSCRMC/Testing/MusAirSCRMCTest.c++
        ${MUSAIRS_CRMC_TEST_SRC})
    target_include_directories(MusAirSCRMCTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(MusAirSCRMCTest PRIVATE MusAirS::Core)
    target_compile_definitions(MusAirSCRMCTest PRIVATE
        "MUSAIRS_TEST_BUILD_DATA_DIR=\"${CMAKE_BINARY_DIR}/data\"")
    add_dependencies(MusAirSCRMCTest MusAirSCopyResources)
    musairs_apply_build_settings(MusAirSCRMCTest)

    add_test(NAME MusAirSCRMC.TestNuclide COMMAND MusAirSCRMCTest TestNuclide)
    add_test(NAME MusAirSCRMC.TestProjectile COMMAND MusAirSCRMCTest TestProjectile)
    add_test(NAME MusAirSCRMC.TestCRMCUnifiedRNG COMMAND MusAirSCRMCTest TestCRMCUnifiedRNG)
    add_test(NAME MusAirSCRMC.TestCrossSectionTable COMMAND MusAirSCRMCTest TestCrossSectionTable)
    add_test(NAME MusAirSCRMC.TestXSTableWriter COMMAND MusAirSCRMCTest TestXSTableWriter)
    add_test(NAME MusAirSCRMC.TestProductionCrossSectionTables COMMAND MusAirSCRMCTest TestProductionCrossSectionTables)
    add_test(NAME MusAirSCRMC.TestQGSJETIIIConfiguration COMMAND MusAirSCRMCTest TestQGSJETIIIConfiguration)
    add_test(NAME MusAirSCRMC.TestInelasticCrossSectionDataSet COMMAND MusAirSCRMCTest TestInelasticCrossSectionDataSet)
    add_test(NAME MusAirSCRMC.TestIonInelasticCrossSectionDataSet
        COMMAND bash ${MUSAIRS_QGSJETIII_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestIonInelasticCrossSectionDataSet)
    add_test(NAME MusAirSCRMC.TestQGSJETIIICrossSection
        COMMAND bash ${MUSAIRS_QGSJETIII_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestQGSJETIIICrossSection)
    add_test(NAME MusAirSCRMC.TestHadronPhysicsTransition
        COMMAND bash ${MUSAIRS_QGSJETIII_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestHadronPhysicsTransition)
    add_test(NAME MusAirSCRMC.TestEPOSLHCRConfiguration COMMAND MusAirSCRMCTest TestEPOSLHCRConfiguration)
    add_test(NAME MusAirSCRMC.TestEPOSLHCRCrossSection
        COMMAND bash ${MUSAIRS_EPOSLHCR_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestEPOSLHCRCrossSection)
    add_test(NAME MusAirSCRMC.TestEPOSLHCRHadronPhysicsTransition
        COMMAND bash ${MUSAIRS_EPOSLHCR_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestEPOSLHCRHadronPhysicsTransition)
    add_test(NAME MusAirSCRMC.TestCRMCQuiet
        COMMAND bash ${MUSAIRS_EPOSLHCR_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestCRMCQuiet)
    add_test(NAME MusAirSCRMC.TestCRMCVerbose
        COMMAND bash ${MUSAIRS_EPOSLHCR_TEST_ENV_WRAPPER} $<TARGET_FILE:MusAirSCRMCTest> TestCRMCQuiet)
    set_tests_properties(MusAirSCRMC.TestCRMCQuiet PROPERTIES
        ENVIRONMENT "MUSAIRS_CRMC_VERBOSE=0"
        TIMEOUT 120)
    set_tests_properties(MusAirSCRMC.TestCRMCVerbose PROPERTIES
        ENVIRONMENT "MUSAIRS_CRMC_VERBOSE=1"
        TIMEOUT 120)
    add_test(NAME MusAirSCRMC.TestCrossSectionTableMPI
        COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} 2 ${MPIEXEC_PREFLAGS} $<TARGET_FILE:MusAirSCRMCTest> TestCrossSectionTable ${MPIEXEC_POSTFLAGS})
    set_tests_properties(MusAirSCRMC.TestCrossSectionTableMPI PROPERTIES
        ENVIRONMENT "OMPI_ALLOW_RUN_AS_ROOT=1;OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1;OMPI_MCA_rmaps_base_oversubscribe=1"
        TIMEOUT 120)
    set_tests_properties(
        MusAirSCRMC.TestNuclide
        MusAirSCRMC.TestProjectile
        MusAirSCRMC.TestCRMCUnifiedRNG
        MusAirSCRMC.TestCrossSectionTable
        MusAirSCRMC.TestXSTableWriter
        MusAirSCRMC.TestProductionCrossSectionTables
        MusAirSCRMC.TestQGSJETIIIConfiguration
        MusAirSCRMC.TestInelasticCrossSectionDataSet
        MusAirSCRMC.TestIonInelasticCrossSectionDataSet
        MusAirSCRMC.TestEPOSLHCRConfiguration
        PROPERTIES TIMEOUT 120)
    set_tests_properties(
        MusAirSCRMC.TestQGSJETIIICrossSection
        MusAirSCRMC.TestEPOSLHCRCrossSection
        MusAirSCRMC.TestHadronPhysicsTransition
        MusAirSCRMC.TestEPOSLHCRHadronPhysicsTransition
        PROPERTIES TIMEOUT 300)
    # CRMC turns fatal Fortran errors into process exits with status 0. Require
    # each test to print its completion line so an early exit cannot pass CTest.
    set_tests_properties(
        MusAirSCRMC.TestNuclide
        MusAirSCRMC.TestProjectile
        MusAirSCRMC.TestCRMCUnifiedRNG
        MusAirSCRMC.TestCrossSectionTable
        MusAirSCRMC.TestXSTableWriter
        MusAirSCRMC.TestProductionCrossSectionTables
        MusAirSCRMC.TestQGSJETIIIConfiguration
        MusAirSCRMC.TestQGSJETIIICrossSection
        MusAirSCRMC.TestHadronPhysicsTransition
        MusAirSCRMC.TestEPOSLHCRHadronPhysicsTransition
        MusAirSCRMC.TestInelasticCrossSectionDataSet
        MusAirSCRMC.TestIonInelasticCrossSectionDataSet
        MusAirSCRMC.TestEPOSLHCRConfiguration
        MusAirSCRMC.TestEPOSLHCRCrossSection
        MusAirSCRMC.TestCRMCQuiet
        MusAirSCRMC.TestCRMCVerbose
        MusAirSCRMC.TestCrossSectionTableMPI
        PROPERTIES PASS_REGULAR_EXPRESSION "checks passed")
endif()

if(UNIX)
    add_test(NAME MusAirS.Regression
        COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/run-tests.sh
            $<TARGET_FILE:MusAirS>
            ${MUSAIRS_USE_CRMC}
            ${CMAKE_CURRENT_BINARY_DIR}/regression
            ${MUSAIRS_QGSJETIII_BUILD_ENV_SCRIPT}
            ${MUSAIRS_EPOSLHCR_BUILD_ENV_SCRIPT})
    set_tests_properties(MusAirS.Regression PROPERTIES
        TIMEOUT 1200
        PASS_REGULAR_EXPRESSION "All simulation regression tests passed")
endif()
