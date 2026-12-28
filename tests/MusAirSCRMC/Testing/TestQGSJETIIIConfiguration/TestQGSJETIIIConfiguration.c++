// -*- C++ -*-
//
// Copyright 2024-2026  Shihan Zhao
//
// This file is part of MusAirS, an air shower simulation tool.
//
// MusAirS is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// MusAirS is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
// A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// MusAirS. If not, see <https://www.gnu.org/licenses/>.

#include "MusAirSCRMC/HadronPhysics.h++"
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSCRMC/Testing/TestQGSJETIIIConfiguration/TestQGSJETIIIConfiguration.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include <cstdlib>
#include <type_traits>

namespace MusAirS::Testing {

namespace QGSJETIII = MusAirSCRMC::QGSJETIII;

using namespace Mustard::LiteralUnit;

static_assert(MusAirSCRMC::CRMCConfiguration<QGSJETIII::Configuration>);
static_assert(MusAirSCRMC::CRMCVariantlessConfiguration<QGSJETIII::Configuration>);
static_assert(not MusAirSCRMC::CRMCVariantConfiguration<QGSJETIII::Configuration>);
static_assert(std::is_constructible_v<MusAirSCRMC::HadronPhysics<QGSJETIII::Configuration>>);
static_assert(QGSJETIII::Configuration::name == "QGSJET-III");
static_assert(QGSJETIII::Configuration::commandDirectory == "/MusAirS/Physics/CRMC/QGSJET-III/");
static_assert(QGSJETIII::Configuration::environmentScriptName == "musairs-env-qgsjet-iii.sh");
static_assert(QGSJETIII::Configuration::maxEnergy == 1_PeV);
static_assert(QGSJETIII::Configuration::minTransitionEnergy == 50_GeV);
static_assert(QGSJETIII::Configuration::defaultTransitionMin == 100_GeV);
static_assert(QGSJETIII::Configuration::defaultTransitionMax == 300_GeV);
static_assert(QGSJETIII::Configuration::maxSupportedNucleusMassNumber == 208);
static_assert(QGSJETIII::Configuration::projectilesWithCRMCXS.size() == 14);
static_assert(QGSJETIII::Configuration::projectilesWithCRMCXS[10] == 1000010020);
static_assert(QGSJETIII::Configuration::supportedHadronProjectiles.size() == 10);
static_assert(QGSJETIII::Configuration::supportedHadronProjectiles.front() == -2212);
static_assert(QGSJETIII::Configuration::defaultPointCount == 431);
static_assert(QGSJETIII::Configuration::defaultEnergyMin == 50_GeV);
static_assert(QGSJETIII::Configuration::defaultEnergyMax == 1_PeV);

TestQGSJETIIIConfiguration::TestQGSJETIIIConfiguration() :
    Subprogram{"TestQGSJETIIIConfiguration", "Test QGSJET-III configuration and CRMC configuration concepts."} {}

auto TestQGSJETIIIConfiguration::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("QGSJET-III configuration checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
