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

#include "MusAirS/Action/PrimaryGeneratorAction.h++"
#include "MusAirS/Action/StackingAction.h++"
#include "MusAirS/Messenger/ActionMessenger.h++"
#include "MusAirS/ProductionCut.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4ApplicationState.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"

namespace MusAirS::inline Messenger {

ActionMessenger::ActionMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fSwitchToPCR{},
    fSwitchToGPSX{},
    fKillEMShower{},
    fKillNeutrino{},
    fKillChargedPion{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/Action/");
    fDirectory->SetGuidance("MusAirS user action controller.");

    fSwitchToPCR = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Action/SwitchToPCR", this);
    fSwitchToPCR->SetGuidance("Switch to MusAirS::PrimaryCosmicRayGenerator in primary generator action.");
    fSwitchToPCR->AvailableForStates(G4State_Idle);

    fSwitchToGPSX = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Action/SwitchToGPSX", this);
    fSwitchToGPSX->SetGuidance("Switch to extended general particle source in primary generator action.");
    fSwitchToGPSX->AvailableForStates(G4State_Idle);

    fKillEMShower = std::make_unique<G4UIcmdWithABool>("/MusAirS/Action/KillEMShower", this);
    fKillEMShower->SetGuidance("EM shower (e+, e-, gamma) will be killed at generation if set.");
    fKillEMShower->SetGuidance("Also switches the EM production cuts. yes: set to the maximum cuts, no: reset to the default cuts.");
    fKillEMShower->SetParameterName("bool", false);
    fKillEMShower->AvailableForStates(G4State_Idle);

    fKillNeutrino = std::make_unique<G4UIcmdWithABool>("/MusAirS/Action/KillNeutrino", this);
    fKillNeutrino->SetGuidance("Kill neutrinos at generation if set. Otherwise they are transported and their ground hits are recorded.");
    fKillNeutrino->SetParameterName("bool", false);
    fKillNeutrino->AvailableForStates(G4State_Idle);

    fKillChargedPion = std::make_unique<G4UIcmdWithABool>("/MusAirS/Action/KillChargedPion", this);
    fKillChargedPion->SetGuidance("Charged pions will be killed at generation if set.");
    fKillChargedPion->SetParameterName("bool", false);
    fKillChargedPion->AvailableForStates(G4State_Idle);
}

ActionMessenger::~ActionMessenger() = default;

auto ActionMessenger::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fSwitchToPCR.get()) {
        Deliver<PrimaryGeneratorAction>([&](auto&& r) {
            r.SwitchToPCR();
        });
    } else if (command == fSwitchToGPSX.get()) {
        Deliver<PrimaryGeneratorAction>([&](auto&& r) {
            r.SwitchToGPSX();
        });
    } else if (command == fKillEMShower.get()) {
        const auto killEMShower{fKillEMShower->GetNewBoolValue(value)};
        Deliver<StackingAction>([&](auto&& r) {
            r.KillEMShower(killEMShower);
        });
        if (killEMShower) {
            SetMaximumEMProductionCut();
        } else {
            SetDefaultEMProductionCut();
            Mustard::Geant4X::MasterException<JustWarning>(
                "EM-shower killing is disabled; the default EM production cuts have been restored.");
        }
    } else if (command == fKillNeutrino.get()) {
        Deliver<StackingAction>([&](auto&& r) {
            r.KillNeutrino(fKillNeutrino->GetNewBoolValue(value));
        });
    } else if (command == fKillChargedPion.get()) {
        const auto kill{fKillChargedPion->GetNewBoolValue(value)};
        Deliver<StackingAction>([&](auto&& r) {
            r.KillChargedPion(kill);
        });
    }
}

} // namespace MusAirS::inline Messenger
