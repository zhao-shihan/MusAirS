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

#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/Geant4X/Utility/ScopedG4coutSilencer.h++"

namespace MusAirS {

auto RunManager::Initialize() -> void {
    Mustard::Geant4X::MPIRunManager::Initialize();
    // Some Geant4 lists (e.g. FTFP_BERT_HP) override SetCuts() and reset
    // the cuts to the default; reapply the MusAirS defaults after their SetCuts().
    Cut::Instance().ApplyDefaultCut();
}

auto RunManager::RunInitialization() -> void {
    // Mute some physics initialization output that cannot be turned off by Geant4 verbose parameter.
    Mustard::Geant4X::ScopedG4coutSilencer silencer{not Mustard::Env::VerboseLevelReach<'I'>()};
    Mustard::Geant4X::MPIRunManager::RunInitialization();
}

} // namespace MusAirS
