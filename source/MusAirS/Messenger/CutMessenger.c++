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
#include "MusAirS/Messenger/CutMessenger.h++"

#include "G4ApplicationState.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"

namespace MusAirS::inline Messenger {

CutMessenger::CutMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fRestoreDefaultProductionCut{},
    fTrackingCut{},
    fKillEMShower{},
    fKillNeutrino{},
    fKillChargedPion{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/Cut/");
    fDirectory->SetGuidance("MusAirS cut controller.");

    fRestoreDefaultProductionCut = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Cut/RestoreDefaultProductionCut", this);
    fRestoreDefaultProductionCut->SetGuidance("Restore the MusAirS default production cuts.");
    fRestoreDefaultProductionCut->AvailableForStates(G4State_PreInit, G4State_Idle);

    fTrackingCut = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/Cut/TrackingCut", this);
    fTrackingCut->SetGuidance("Kill stable particles whose kinetic energy is below this value, at production and during tracking.");
    fTrackingCut->SetGuidance("Primaries are included; unstable particles are not cut. Default: 100 MeV; 0 MeV disables the cut.");
    fTrackingCut->SetParameterName("energy", false);
    fTrackingCut->SetUnitCategory("Energy");
    fTrackingCut->SetRange("energy >= 0");
    fTrackingCut->AvailableForStates(G4State_PreInit, G4State_Idle);

    fKillEMShower = std::make_unique<G4UIcmdWithABool>("/MusAirS/Cut/KillEMShower", this);
    fKillEMShower->SetGuidance("EM shower (e+, e-, gamma) will be killed at production if set.");
    fKillEMShower->SetGuidance("Also switches the EM production cuts. yes: set to the maximum cuts, no: reset to the default cuts.");
    fKillEMShower->SetParameterName("bool", false);
    fKillEMShower->AvailableForStates(G4State_Idle);

    fKillNeutrino = std::make_unique<G4UIcmdWithABool>("/MusAirS/Cut/KillNeutrino", this);
    fKillNeutrino->SetGuidance("Kill neutrinos at production if set. Otherwise they are transported and their ground hits are recorded.");
    fKillNeutrino->SetParameterName("bool", false);
    fKillNeutrino->AvailableForStates(G4State_PreInit, G4State_Idle);

    fKillChargedPion = std::make_unique<G4UIcmdWithABool>("/MusAirS/Cut/KillChargedPion", this);
    fKillChargedPion->SetGuidance("Charged pions will be killed at production if set.");
    fKillChargedPion->SetParameterName("bool", false);
    fKillChargedPion->AvailableForStates(G4State_PreInit, G4State_Idle);
}

CutMessenger::~CutMessenger() = default;

auto CutMessenger::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fRestoreDefaultProductionCut.get()) {
        Deliver<Cut>([](auto&& r) {
            r.ApplyDefaultProductionCut();
        });
    } else if (command == fTrackingCut.get()) {
        const auto cut{fTrackingCut->GetNewDoubleValue(value)};
        Deliver<Cut>([&](auto&& r) {
            r.TrackingCut(cut);
        });
    } else if (command == fKillEMShower.get()) {
        Deliver<Cut>([&](auto&& r) {
            r.KillEMShower(fKillEMShower->GetNewBoolValue(value));
        });
    } else if (command == fKillNeutrino.get()) {
        Deliver<Cut>([&](auto&& r) {
            r.KillNeutrino(fKillNeutrino->GetNewBoolValue(value));
        });
    } else if (command == fKillChargedPion.get()) {
        Deliver<Cut>([&](auto&& r) {
            r.KillChargedPion(fKillChargedPion->GetNewBoolValue(value));
        });
    }
}

} // namespace MusAirS::inline Messenger
