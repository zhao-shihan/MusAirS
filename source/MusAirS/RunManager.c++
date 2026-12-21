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

#include "MusAirS/Cut.h++"
#include "MusAirS/RunManager.h++"

#if MUSAIRS_USE_CRMC
#    include "MusAirS/Physics/CRMC/ReseedHook.h++"
#endif

#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/Geant4X/Utility/ScopedG4coutSilencer.h++"

namespace MusAirS {

auto RunManager::Initialize() -> void {
    Mustard::Geant4X::MPIRunManager::Initialize();
    // Some reference lists (e.g. FTFP_BERT_HP) override SetCuts() and reset
    // the cuts to the default; reapply the MusAirS defaults after their SetCuts().
    Cut::Instance().ApplyDefaultCut();
}

// Mute the physics-table build G4cout below the informative verbosity level.
// This also mutes UserRunAction::BeginOfRunAction, which currently writes
// nothing to G4cout.
auto RunManager::RunInitialization() -> void {
    Mustard::Geant4X::ScopedG4coutSilencer silencer{not Mustard::Env::VerboseLevelReach<'I'>()};
#if MUSAIRS_USE_CRMC
    CRMC::ReseedHook::Run();
#endif
    Mustard::Geant4X::MPIRunManager::RunInitialization();
}

} // namespace MusAirS
