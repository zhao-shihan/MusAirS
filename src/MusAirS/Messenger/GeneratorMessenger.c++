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
#include "MusAirS/Messenger/GeneratorMessenger.h++"

#include "G4ApplicationState.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"

namespace MusAirS::inline Messenger {

GeneratorMessenger::GeneratorMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fSwitchToPCR{},
    fSwitchToGPSX{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/Generator/");
    fDirectory->SetGuidance("MusAirS generator controller.");

    fSwitchToPCR = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Generator/SwitchToPCR", this);
    fSwitchToPCR->SetGuidance("Switch to MusAirS::PrimaryCosmicRayGenerator in primary generator action.");
    fSwitchToPCR->AvailableForStates(G4State_Idle);

    fSwitchToGPSX = std::make_unique<G4UIcmdWithoutParameter>("/MusAirS/Generator/SwitchToGPSX", this);
    fSwitchToGPSX->SetGuidance("Switch to extended general particle source in primary generator action.");
    fSwitchToGPSX->AvailableForStates(G4State_Idle);
}

GeneratorMessenger::~GeneratorMessenger() = default;

auto GeneratorMessenger::SetNewValue(G4UIcommand* command, G4String) -> void {
    if (command == fSwitchToPCR.get()) {
        Deliver<PrimaryGeneratorAction>([&](auto&& r) {
            r.SwitchToPCR();
        });
    } else if (command == fSwitchToGPSX.get()) {
        Deliver<PrimaryGeneratorAction>([&](auto&& r) {
            r.SwitchToGPSX();
        });
    }
}

} // namespace MusAirS::inline Messenger
