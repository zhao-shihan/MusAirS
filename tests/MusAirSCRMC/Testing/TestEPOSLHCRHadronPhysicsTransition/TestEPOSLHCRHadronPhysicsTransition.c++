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
#include "MusAirSCRMC/EPOSLHCR/PhysicsList.h++"
#include "MusAirSCRMC/EPOSLHCR/Variant.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRHadronPhysicsTransition/TestEPOSLHCRHadronPhysicsTransition.h++"
#include "MusAirSCRMC/Testing/TestHadronPhysicsTransition/HadronPhysicsTransitionChecks.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"

#include <cstdlib>

namespace MusAirS::Testing {

TestEPOSLHCRHadronPhysicsTransition::TestEPOSLHCRHadronPhysicsTransition() :
    Subprogram{"TestEPOSLHCRHadronPhysicsTransition", "Test the EPOS.LHC-R hadron-physics transition registration at runtime."} {}

auto TestEPOSLHCRHadronPhysicsTransition::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    return HadronPhysicsTransitionDetail::RunHadronPhysicsTransitionChecks<
        MusAirSCRMC::EPOSLHCR::Configuration,
        MusAirSCRMC::EPOSLHCR::PhysicsList<FTFP_BERT, MusAirSCRMC::EPOSLHCR::Variant::Full>>();
}

} // namespace MusAirS::Testing
