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

#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRConfiguration/TestEPOSLHCRConfiguration.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include <cstdlib>

namespace MusAirS::Testing {

namespace EPOSLHCR = MusAirSCRMC::EPOSLHCR;

using namespace Mustard::LiteralUnit;

static_assert(MusAirSCRMC::CRMCConfiguration<EPOSLHCR::Configuration>);
static_assert(MusAirSCRMC::CRMCVariantConfiguration<EPOSLHCR::Configuration>);
static_assert(not MusAirSCRMC::CRMCVariantlessConfiguration<EPOSLHCR::Configuration>);
static_assert(EPOSLHCR::Configuration::name == "EPOS.LHC-R");
static_assert(EPOSLHCR::Configuration::commandDirectory == "/MusAirS/Physics/CRMC/EPOS.LHC-R/");
static_assert(EPOSLHCR::Configuration::environmentScriptName == "musairs-env-epos-lhc-r.sh");
static_assert(EPOSLHCR::Configuration::maxEnergy == 1'000'000_GeV);
static_assert(EPOSLHCR::Configuration::minTransitionEnergy == 50_GeV);
static_assert(EPOSLHCR::Configuration::defaultTransitionMin == 100_GeV);
static_assert(EPOSLHCR::Configuration::defaultTransitionMax == 300_GeV);
static_assert(EPOSLHCR::Configuration::maxNucleusMassNumber == 210);
static_assert(EPOSLHCR::Configuration::tableProjectiles.size() == 12);
static_assert(EPOSLHCR::Configuration::defaultPointCount == 431);
static_assert(EPOSLHCR::Configuration::defaultEnergyMin == 50_GeV);
static_assert(EPOSLHCR::Configuration::defaultEnergyMax == 1'000'000_GeV);

TestEPOSLHCRConfiguration::TestEPOSLHCRConfiguration() :
    Subprogram{"TestEPOSLHCRConfiguration", "Test EPOS.LHC-R configuration and CRMC configuration concepts."} {}

auto TestEPOSLHCRConfiguration::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("EPOS.LHC-R configuration checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
