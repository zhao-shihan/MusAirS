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
target_compile_features(MusAirSTest PRIVATE cxx_std_20)
set_target_properties(MusAirSTest PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

# MusAirSTest links the application core object library. With IPO enabled the
# core contains LTO objects, so the test executable must use IPO for its link
# step as well.
if(MUSAIRS_ENABLE_IPO AND MUSAIRS_ENABLE_IPO_SUPPORTED)
    set_property(TARGET MusAirSTest PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

add_test(NAME MusAirS.TestIonID COMMAND MusAirSTest TestIonID)
add_test(NAME MusAirS.TestEPOSLHCRPolicy COMMAND MusAirSTest TestEPOSLHCRPolicy)
add_test(NAME MusAirS.TestCRMCConcept COMMAND MusAirSTest TestCRMCConcept)
add_test(NAME MusAirS.TestPhysicsListConfigurator COMMAND MusAirSTest TestPhysicsListConfigurator)
set_tests_properties(
    MusAirS.TestIonID
    MusAirS.TestEPOSLHCRPolicy
    MusAirS.TestCRMCConcept
    MusAirS.TestPhysicsListConfigurator
    PROPERTIES TIMEOUT 120)

if(UNIX)
    add_test(NAME MusAirS.Regression
        COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/run-tests.sh
            $<TARGET_FILE:MusAirS>
            ${MUSAIRS_USE_CRMC}
            ${CMAKE_CURRENT_BINARY_DIR}/regression)
    set_tests_properties(MusAirS.Regression PROPERTIES TIMEOUT 1200)
endif()
