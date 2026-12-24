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

namespace MusAirSCRMC {

template<CRMCConfiguration AConfiguration>
TransitionMessenger<AConfiguration>::TransitionMessenger(HadronPhysics<AConfiguration>& physics) :
    G4UImessenger{},
    fPhysics{physics},
    fDirectory{},
    fTransitionMin{},
    fTransitionMax{} {
    fDirectory = std::make_unique<G4UIdirectory>(G4String{AConfiguration::commandDirectory});
    fDirectory->SetGuidance(fmt::format("{} transition range controller.", AConfiguration::name).c_str());

    fTransitionMin = std::make_unique<G4UIcmdWithADoubleAndUnit>(
        fmt::format("{}TransitionMin", AConfiguration::commandDirectory).c_str(), this);
    fTransitionMin->SetGuidance(
        fmt::format("Lower edge of the {} and high-energy string transition region, and of the "
                    "reference/CRMC cross-section blend. Default: {:.6g} GeV. The value must be "
                    "at least {:.6g} GeV, strictly above the lower-energy model limits, within the "
                    "loaded cross-section table range, and below the transition upper edge. "
                    "Values set before /run/initialize are checked during run initialization; "
                    "values set in the Idle state are checked immediately. Invalid values are fatal.",
                    AConfiguration::name, fPhysics.TransitionMin() / CLHEP::GeV,
                    AConfiguration::minTransitionEnergy / CLHEP::GeV)
            .c_str());
    fTransitionMin->SetParameterName("energy", false);
    fTransitionMin->SetUnitCategory("Energy");
    fTransitionMin->SetRange("energy > 0");
    fTransitionMin->AvailableForStates(G4State_PreInit, G4State_Idle);

    fTransitionMax = std::make_unique<G4UIcmdWithADoubleAndUnit>(
        fmt::format("{}TransitionMax", AConfiguration::commandDirectory).c_str(), this);
    fTransitionMax->SetGuidance(
        fmt::format("Upper edge of the {} and high-energy string transition region, and of the "
                    "reference/CRMC cross-section blend. Default: {:.6g} GeV. The value must be "
                    "above the transition lower edge, below the {} maximum and the high-energy "
                    "model maximum, and must be covered by the cross-section table. "
                    "Values set before /run/initialize are checked during run initialization; "
                    "values set in the Idle state are checked immediately. Invalid values are fatal.",
                    AConfiguration::name, fPhysics.TransitionMax() / CLHEP::GeV, AConfiguration::name)
            .c_str());
    fTransitionMax->SetParameterName("energy", false);
    fTransitionMax->SetUnitCategory("Energy");
    fTransitionMax->SetRange("energy > 0");
    fTransitionMax->AvailableForStates(G4State_PreInit, G4State_Idle);
}

template<CRMCConfiguration AConfiguration>
auto TransitionMessenger<AConfiguration>::SetNewValue(G4UIcommand* command, G4String value) -> void {
    if (command == fTransitionMin.get()) {
        fPhysics.TransitionMin(fTransitionMin->GetNewDoubleValue(value));
    } else if (command == fTransitionMax.get()) {
        fPhysics.TransitionMax(fTransitionMax->GetNewDoubleValue(value));
    }
}

} // namespace MusAirSCRMC
