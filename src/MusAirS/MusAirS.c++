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

#include "MusAirS/Action/ActionInitialization.h++"
#include "MusAirS/Action/DetectorConstruction.h++"
#include "MusAirS/Analysis.h++"
#include "MusAirS/CLI/PhysicsListModule.h++"
#include "MusAirS/Cut.h++"
#include "MusAirS/DefaultMacro.h++"
#include "MusAirS/Physics/PhysicsListConfigurator.h++"
#include "MusAirS/RunManager.h++"
#include "MusAirS/Version.h++"

#include "Mustard/CLI/Geant4CLI.h++"
#include "Mustard/CLI/Module/DetectorDescriptionModule.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/Env/Geant4Env.h++"
#include "Mustard/Geant4X/Interface/MPIExecutive.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4GeometryManager.hh"
#if MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002
#    include "G4UImanager.hh"
#endif

#include "muc/utility"

#include "fmt/color.h"

auto main(int argc, char* argv[]) -> int {
    // Use the default Geant4 CLI and extend it with the detector description
    // and physics-list interfaces.
    Mustard::CLI::Geant4CLI<Mustard::CLI::DetectorDescriptionModule<MusAirS::DetectorConstruction::ProminentDescription>,
                            MusAirS::CLI::PhysicsListModule>
        cli;
    Mustard::Env::Geant4Env env{argc, argv, cli};

    Mustard::MasterPrint(fmt::emphasis::bold, R"(
--------------------------------------------------
 |\/|   _ /|.  (`  An air shower simulation tool
 |  |L|_\/-|||`_)  Version {}
 Copyright 2024-2026  Shihan Zhao
--------------------------------------------------
)",
                         MusAirS::versionString);

    // Set geometry tolerance
    using namespace Mustard::LiteralUnit::Length;
    G4GeometryManager::GetInstance()->SetWorldMaximumExtent(100_km); // just a scale
    // Initialize the run manager
    MusAirS::RunManager runManager;
    // Physics list
    const auto physicsList{cli.PhysicsList()};
    MusAirS::PhysicsListConfigurator::Apply(
        *physicsList, muc::to_underlying(Mustard::Env::BasicEnv::Instance().VerboseLevel()));
    runManager.SetUserInitialization(physicsList);
    // Construct Cut and its messenger before the UI session. RunManager applies
    // the default cuts after a Geant4 list's own SetCuts().
    MusAirS::Cut::EnsureInstantiation();
    // Register detector construction
    runManager.SetUserInitialization(new MusAirS::DetectorConstruction{env.VerboseLevelReach<'I'>()});
    // Register action initialization, including run action, event action, etc.
    runManager.SetUserInitialization(new MusAirS::ActionInitialization);
    // Instantiate analysis
    MusAirS::Analysis analysis;
#if MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002
    // Suppress the noisy negative projectile mass-squared warning emitted by
    // G4QGSParticipants. Geant4 clamps the small negative value to zero and
    // continues.
    const auto commandStatus{G4UImanager::GetUIpointer()->ApplyCommand(
        "/control/exception/maxExceptionWarning HAD_QGSPARTICIPANTS_002 0")};
    if (commandStatus != 0) [[unlikely]] {
        Mustard::MasterPrintLn<'W'>(
            "Cannot set the Geant4 HAD_QGSPARTICIPANTS_002 warning limit (UI command status {}).",
            commandStatus);
    }
#endif
    // Start UI session
    Mustard::Geant4X::MPIExecutive{}.StartSession(cli, MusAirS::defaultMacro);
    return EXIT_SUCCESS;
}
