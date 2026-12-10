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

#include "MusAirS/Action/SteppingAction.h++"
#include "MusAirS/Messenger/PhysicsMessenger.h++"
#include "MusAirS/ProductionCut.h++"

#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4ApplicationState.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"

namespace MusAirS::inline Messenger {

PhysicsMessenger::PhysicsMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fRestoreDefaultProductionCut{},
    fTrackingCut{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/Physics/");
    fDirectory->SetGuidance("MusAirS physics controller.");

    fRestoreDefaultProductionCut = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Physics/RestoreDefaultProductionCut", this);
    fRestoreDefaultProductionCut->SetGuidance("Restore the MusAirS default production cuts.");
    fRestoreDefaultProductionCut->AvailableForStates(G4State_PreInit, G4State_Idle);

    fTrackingCut = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Physics/TrackingCut", this);
    fTrackingCut->SetGuidance("Kill stable particles whose kinetic energy is below this value, at production and during tracking.");
    fTrackingCut->SetGuidance("Primaries are included; unstable particles are not cut. Default: 100 MeV; 0 MeV disables the cut.");
    fTrackingCut->SetParameterName("energy", false);
    fTrackingCut->SetUnitCategory("Energy");
    fTrackingCut->SetRange("energy >= 0");
    fTrackingCut->AvailableForStates(G4State_PreInit, G4State_Idle);
}

PhysicsMessenger::~PhysicsMessenger() = default;

auto PhysicsMessenger::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fRestoreDefaultProductionCut.get()) {
        SetDefaultProductionCut();
    } else if (command == fTrackingCut.get()) {
        const auto cut{fTrackingCut->GetNewDoubleValue(value)};
        Deliver<SteppingAction>([&](auto&& r) {
            r.TrackingCut(cut);
        });
    }
}

} // namespace MusAirS::inline Messenger
