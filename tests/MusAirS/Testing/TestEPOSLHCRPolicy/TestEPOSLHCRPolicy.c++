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

#include "MusAirS/Physics/CRMC/EPOSLHCR/EPOSLHCRPolicy.h++"
#include "MusAirS/Testing/TestEPOSLHCRPolicy/TestEPOSLHCRPolicy.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <cstdlib>

namespace MusAirS::Testing {

static_assert(CRMC::CRMCPolicy<CRMC::EPOSLHCRPolicy>);
static_assert(CRMC::EPOSLHCRPolicy{}.name == "EPOS.LHC-R");
static_assert(CRMC::EPOSLHCRPolicy{}.commandDirectory == "/MusAirS/Physics/CRMC/EPOSLHCR/");
static_assert(CRMC::EPOSLHCRPolicy{}.maxEnergy == 1e8 * CLHEP::GeV);
static_assert(CRMC::EPOSLHCRPolicy{}.defaultTransitionMin == 300. * CLHEP::GeV);
static_assert(CRMC::EPOSLHCRPolicy{}.defaultTransitionMax == 500. * CLHEP::GeV);

TestEPOSLHCRPolicy::TestEPOSLHCRPolicy() :
    Subprogram{"TestEPOSLHCRPolicy", "Test EPOS.LHC-R policy data and CRMC policy concept."} {}

auto TestEPOSLHCRPolicy::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("EPOS.LHC-R policy checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
