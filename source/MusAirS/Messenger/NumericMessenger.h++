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

#pragma once

#include "Mustard/Geant4X/Interface/SingletonMessenger.h++"

#include <memory>

class G4UIcmdWithADoubleAndUnit;
class G4UIdirectory;

namespace MusAirS {

inline namespace Action {
class DetectorConstruction;
} // namespace Action

inline namespace Messenger {

class NumericMessenger final : public Mustard::Geant4X::SingletonMessenger<NumericMessenger,
                                                                           DetectorConstruction> {
    friend Mustard::Env::SingletonFactory;

private:
    NumericMessenger();
    ~NumericMessenger();

public:
    auto SetNewValue(G4UIcommand* command, G4String value) -> void override;

private:
    std::unique_ptr<G4UIdirectory> fDirectory;
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fDeltaChord;
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fDeltaIntersection;
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fDeltaOneStep;
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fMinDriverStep;
};

} // namespace Messenger

} // namespace MusAirS
