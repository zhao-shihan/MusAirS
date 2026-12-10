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
#include "MusAirS/DefaultMacro.h++"
#include "MusAirS/ProductionCut.h++"
#include "MusAirS/Version.h++"

#include "Mustard/CLI/Geant4CLI.h++"
#include "Mustard/CLI/Module/DetectorDescriptionModule.h++"
#include "Mustard/CLI/Module/Geant4ReferencePhysicsListModule.h++"
#include "Mustard/Env/Geant4Env.h++"
#include "Mustard/Geant4X/Interface/MPIExecutive.h++"
#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/Geant4X/Physics/MesonDecayMakeSpinPhysics.h++"
#include "Mustard/Geant4X/Physics/PDGHadronDecayPhysics.h++"
#include "Mustard/Geant4X/Run/MPIRunManager.h++"
#include "Mustard/Geant4X/Utility/ScopedG4coutSilencer.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4EmExtraPhysics.hh"
#include "G4EmParameters.hh"
#include "G4EmStandardPhysics_option1.hh"
#include "G4GeometryManager.hh"
#include "G4HadronicParameters.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4SpinDecayPhysics.hh"

#include "muc/utility"

#include "fmt/color.h"

#include <algorithm>

auto main(int argc, char* argv[]) -> int {
    // Use default Geant4 CLI and extends it with detector description interface
    // and reference physics list interface
    Mustard::CLI::Geant4CLI<Mustard::CLI::DetectorDescriptionModule<MusAirS::DetectorConstruction::ProminentDescription>,
                            Mustard::CLI::Geant4ReferencePhysicsListModule<"FTFP_BERT">>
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
    using namespace Mustard::LiteralUnit;
    G4GeometryManager::GetInstance()->SetWorldMaximumExtent(100_km); // just a scale

    // Mutually exclusive random seeds are distributed to all processes upon each BeamOn.
    class : public Mustard::Geant4X::MPIRunManager {
    public:
        // Mute the physics-table build G4cout below the informative verbosity level. This also
        // mutes UserRunAction::BeginOfRunAction, which currently writes nothing to G4cout.
        auto RunInitialization() -> void override {
            Mustard::Geant4X::ScopedG4coutSilencer silencer{not Mustard::Env::VerboseLevelReach<'I'>()};
            Mustard::Geant4X::MPIRunManager::RunInitialization();
        }
    } runManager;

    // Physics list
    const auto physicsList{cli.PhysicsList()};
    physicsList->ReplacePhysics(new G4EmStandardPhysics_option1{muc::to_underlying(env.VerboseLevel())}); // force to EMV
    physicsList->RegisterPhysics(new G4SpinDecayPhysics{muc::to_underlying(env.VerboseLevel())});
    // Extend decay-make-spin to more mesons.
    physicsList->RegisterPhysics(new Mustard::Geant4X::MesonDecayMakeSpinPhysics{muc::to_underlying(env.VerboseLevel())});
    // PDG hadron decay tables.
    physicsList->RegisterPhysics(new Mustard::Geant4X::PDGHadronDecayPhysics{muc::to_underlying(env.VerboseLevel())});
    // The default 10 us neutron tracking cut would kill every neutron in an air shower; use 10 ms instead
    if (const auto neutronTrackingCut{const_cast<G4NeutronTrackingCut*>(dynamic_cast<const G4NeutronTrackingCut*>(
            physicsList->GetPhysics("neutronTrackingCut")))}) [[likely]] {
        neutronTrackingCut->SetTimeLimit(10_ms);
        neutronTrackingCut->SetKineticEnergyLimit(300_MeV);
    } else {
        Mustard::Geant4X::MasterException<JustWarning>(
            "The physics list has no 'neutronTrackingCut'; the neutron tracking cut is not replaced.");
    }
    // Enable the extra processes of G4EmExtraPhysics.
    if (const auto emExtra{const_cast<G4EmExtraPhysics*>(dynamic_cast<const G4EmExtraPhysics*>(
            physicsList->GetPhysics("G4GammaLeptoNuclearPhys")))}) [[likely]] {
        emExtra->GammaToMuMu(true);
        emExtra->MuonToMuMu(true);
        emExtra->PositronToMuMu(true);
        emExtra->PositronToHadrons(true);
    } else {
        Mustard::Geant4X::MasterException<JustWarning>(
            "The physics list has no 'G4EmExtraPhysics'; the extra conversion processes are not enabled.");
    }
    // Raise max energy
    G4HadronicParameters::Instance()->SetMaxEnergy(1_PeV);
    G4EmParameters::Instance()->SetMaxEnergy(1_PeV);
    // Register Physics list
    runManager.SetUserInitialization(physicsList);
    // Default production cuts: gamma 2.5 km, e- 340 m, e+ 360 m, proton 1 m.
    MusAirS::SetDefaultProductionCut();

    // Register detector construction
    runManager.SetUserInitialization(new MusAirS::DetectorConstruction{env.VerboseLevelReach<'I'>()});

    // Register action initialization, including run action, event action, etc.
    runManager.SetUserInitialization(new MusAirS::ActionInitialization);

    // Instantiate analysis
    MusAirS::Analysis analysis;

    // Start UI session
    Mustard::Geant4X::MPIExecutive{}.StartSession(cli, MusAirS::defaultMacro);

    return EXIT_SUCCESS;
}
