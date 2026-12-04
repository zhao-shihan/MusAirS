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

#include "MusAirS/ProductionCut.h++"

#include "Mustard/IO/PrettyLog.h++"

#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VUserPhysicsList.hh"

#include <stdexcept>

namespace MusAirS {

namespace {

constexpr auto defaultCut{1 * km};
constexpr auto protonCut{3 * m};
constexpr auto maximumCut{1 * pc};

auto FetchPhysicsListFromRunManager() -> auto& {
    const auto physicsList{G4RunManager::GetRunManager()->GetUserPhysicsList()};
    if (physicsList == nullptr) {
        Mustard::Throw<std::logic_error>("Physics list has not been set.");
    }
    return const_cast<G4VUserPhysicsList&>(*physicsList);
}

} // namespace

auto SetDefaultProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetDefaultCutValue(defaultCut);
    physicsList.SetCutValue(protonCut, "proton");
}

auto SetDefaultEMProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetCutValue(defaultCut, "e-");
    physicsList.SetCutValue(defaultCut, "e+");
    physicsList.SetCutValue(defaultCut, "gamma");
}

auto SetMaximumEMProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetCutValue(maximumCut, "e-");
    physicsList.SetCutValue(maximumCut, "e+");
    physicsList.SetCutValue(maximumCut, "gamma");
}

} // namespace MusAirS
