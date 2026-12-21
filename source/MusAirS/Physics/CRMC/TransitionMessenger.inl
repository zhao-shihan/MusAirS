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

namespace MusAirS::inline Physics::CRMC {

template<CRMCPolicy APolicy>
TransitionMessenger<APolicy>::TransitionMessenger(HadronPhysics<APolicy>& physics) :
    G4UImessenger{},
    fPhysics{physics},
    fDirectory{},
    fTransitionMin{},
    fTransitionMax{} {
    const auto& policy{fPhysics.Policy()};
    fDirectory = std::make_unique<G4UIdirectory>(G4String{policy.commandDirectory});
    fDirectory->SetGuidance(fmt::format("{} transition range controller.", policy.name).c_str());

    fTransitionMin = std::make_unique<G4UIcmdWithADoubleAndUnit>(
        fmt::format("{}TransitionMin", policy.commandDirectory).c_str(), this);
    fTransitionMin->SetGuidance(
        fmt::format("Lower edge of the {} and high-energy string transition region. Default: {:.6g} GeV.",
                    policy.name, fPhysics.TransitionMin() / CLHEP::GeV)
            .c_str());
    fTransitionMin->SetGuidance("The value must be positive and below the transition upper edge.");
    fTransitionMin->SetParameterName("energy", false);
    fTransitionMin->SetUnitCategory("Energy");
    fTransitionMin->SetRange("energy > 0");
    fTransitionMin->AvailableForStates(G4State_PreInit, G4State_Idle);

    fTransitionMax = std::make_unique<G4UIcmdWithADoubleAndUnit>(
        fmt::format("{}TransitionMax", policy.commandDirectory).c_str(), this);
    fTransitionMax->SetGuidance(
        fmt::format("Upper edge of the {} and high-energy string transition region. Default: {:.6g} GeV.",
                    policy.name, fPhysics.TransitionMax() / CLHEP::GeV)
            .c_str());
    fTransitionMax->SetGuidance(
        fmt::format("The value must be above the transition lower edge and not above the {} maximum.", policy.name)
            .c_str());
    fTransitionMax->SetParameterName("energy", false);
    fTransitionMax->SetUnitCategory("Energy");
    fTransitionMax->SetRange("energy > 0");
    fTransitionMax->AvailableForStates(G4State_PreInit, G4State_Idle);
}

template<CRMCPolicy APolicy>
auto TransitionMessenger<APolicy>::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fTransitionMin.get()) {
        fPhysics.TransitionMin(fTransitionMin->GetNewDoubleValue(value));
    } else if (command == fTransitionMax.get()) {
        fPhysics.TransitionMax(fTransitionMax->GetNewDoubleValue(value));
    }
}

} // namespace MusAirS::inline Physics::CRMC
