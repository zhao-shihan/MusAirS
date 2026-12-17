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

#include "MusAirS/Action/DetectorConstruction.h++"
#include "MusAirS/Messenger/NumericMessenger.h++"

#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIdirectory.hh"

namespace MusAirS::inline Messenger {

NumericMessenger::NumericMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fDeltaChord{},
    fDeltaIntersection{},
    fDeltaOneStep{},
    fMinDriverStep{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/Numeric/");
    fDirectory->SetGuidance("MusAirS numeric controller.");

    fDeltaChord = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Numeric/DeltaChord", this);
    fDeltaChord->SetGuidance("Set delta chord.");
    fDeltaChord->SetParameterName("delta", false);
    fDeltaChord->SetUnitCategory("Length");
    fDeltaChord->AvailableForStates(G4State_PreInit);

    fDeltaIntersection = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Numeric/DeltaIntersection", this);
    fDeltaIntersection->SetGuidance("Set delta intersection.");
    fDeltaIntersection->SetParameterName("delta", false);
    fDeltaIntersection->SetUnitCategory("Length");
    fDeltaIntersection->AvailableForStates(G4State_PreInit);

    fDeltaOneStep = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Numeric/DeltaOneStep", this);
    fDeltaOneStep->SetGuidance("Set delta one step.");
    fDeltaOneStep->SetParameterName("delta", false);
    fDeltaOneStep->SetUnitCategory("Length");
    fDeltaOneStep->AvailableForStates(G4State_PreInit);

    fMinDriverStep = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Numeric/MinDriverStep", this);
    fMinDriverStep->SetGuidance("Set h_min for particle stepper driver in field.");
    fMinDriverStep->SetParameterName("hMin", false);
    fMinDriverStep->SetUnitCategory("Length");
    fMinDriverStep->AvailableForStates(G4State_PreInit);
}

NumericMessenger::~NumericMessenger() = default;

auto NumericMessenger::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fDeltaChord.get()) {
        Deliver<DetectorConstruction>([&](auto&& r) {
            r.DeltaChord(fDeltaChord->GetNewDoubleValue(value));
        });
    } else if (command == fDeltaIntersection.get()) {
        Deliver<DetectorConstruction>([&](auto&& r) {
            r.DeltaIntersection(fDeltaIntersection->GetNewDoubleValue(value));
        });
    } else if (command == fDeltaOneStep.get()) {
        Deliver<DetectorConstruction>([&](auto&& r) {
            r.DeltaOneStep(fDeltaOneStep->GetNewDoubleValue(value));
        });
    } else if (command == fMinDriverStep.get()) {
        Deliver<DetectorConstruction>([&](auto&& r) {
            r.MinDriverStep(fMinDriverStep->GetNewDoubleValue(value));
        });
    }
}

} // namespace MusAirS::inline Messenger
