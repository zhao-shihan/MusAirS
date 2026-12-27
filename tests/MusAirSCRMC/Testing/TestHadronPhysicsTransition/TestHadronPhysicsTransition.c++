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

#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSCRMC/QGSJETIII/PhysicsList.h++"
#include "MusAirSCRMC/Testing/TestHadronPhysicsTransition/HadronPhysicsTransitionChecks.h++"
#include "MusAirSCRMC/Testing/TestHadronPhysicsTransition/TestHadronPhysicsTransition.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"

#include <cstdlib>

namespace MusAirS::Testing {

TestHadronPhysicsTransition::TestHadronPhysicsTransition() :
    Subprogram{"TestHadronPhysicsTransition", "Test the QGSJET-III hadron-physics transition registration at runtime."} {}

auto TestHadronPhysicsTransition::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    return HadronPhysicsTransitionDetail::RunHadronPhysicsTransitionChecks<
        MusAirSCRMC::QGSJETIII::Configuration,
        MusAirSCRMC::QGSJETIII::PhysicsList<FTFP_BERT>>();
}

} // namespace MusAirS::Testing
