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

#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "G4Neutron.hh"
#include "G4NeutronKiller.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4ProcessManager.hh"
#include "G4RunManager.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VUserPhysicsList.hh"

#include <stdexcept>

namespace MusAirS {

Cut::Cut() :
    Singleton{},
    fTrackingCut{fgDefaultTrackingCut},
    fNeutronTrackingTime{fgDefaultNeutronTrackingTimeCut},
    fKillEMShower{false},
    fKillNeutrino{true},
    fCutMessengerRegister{this} {}

auto Cut::ApplyDefaultCut() -> void {
    ApplyDefaultProductionCut();
    ApplyNeutronTrackingCut();
}

auto Cut::ApplyDefaultProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetDefaultCutValue(fgDefaultProductionCut);
    ApplyDefaultEMProductionCut();
    physicsList.SetCutValue(fgDefaultERNProductionCut, "proton");
}

auto Cut::ApplyDefaultEMProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetCutValue(fgDefaultElectronProductionCut, "e-");
    physicsList.SetCutValue(fgDefaultPositronProductionCut, "e+");
    physicsList.SetCutValue(fgDefaultGammaProductionCut, "gamma");
}

auto Cut::ApplyMaximumEMProductionCut() -> void {
    auto& physicsList{FetchPhysicsListFromRunManager()};
    physicsList.SetCutValue(fgMaximumProductionCut, "e-");
    physicsList.SetCutValue(fgMaximumProductionCut, "e+");
    physicsList.SetCutValue(fgMaximumProductionCut, "gamma");
}

auto Cut::TrackingCut(double val) -> void {
    fTrackingCut = val;
    ApplyNeutronTrackingCut();
}

auto Cut::NeutronTrackingTimeCut(double val) -> void {
    fNeutronTrackingTime = val;
    ApplyNeutronTrackingCut();
}

auto Cut::KillEMShower(bool val) -> void {
    fKillEMShower = val;
    if (val) {
        ApplyMaximumEMProductionCut();
    } else {
        ApplyDefaultEMProductionCut();
        Mustard::Geant4X::MasterException<JustWarning>(
            "MusAirS.Cut.EmShowerKillingDisabled",
            "EM-shower killing is disabled; the default EM production cuts have been restored.");
    }
}

auto Cut::ApplyNeutronTrackingCut() -> void {
    if (const auto neutronTrackingCut{FetchNeutronTrackingCut()}) {
        neutronTrackingCut->SetTimeLimit(fNeutronTrackingTime);
        neutronTrackingCut->SetKineticEnergyLimit(fTrackingCut);
    } else {
        Mustard::Geant4X::MasterException<JustWarning>(
            "MusAirS.Cut.MissingNeutronTrackingCut",
            "The physics list has no 'neutronTrackingCut'; the neutron tracking cut is not replaced.");
    }
    if (const auto neutronKiller{FetchNeutronKiller()}) {
        neutronKiller->SetTimeLimit(fNeutronTrackingTime);
        neutronKiller->SetKinEnergyLimit(fTrackingCut);
    }
}

auto Cut::FetchPhysicsListFromRunManager() -> G4VUserPhysicsList& {
    const auto physicsList{G4RunManager::GetRunManager()->GetUserPhysicsList()};
    if (physicsList == nullptr) {
        Mustard::Throw<std::logic_error>("Physics list has not been set.");
    }
    return const_cast<G4VUserPhysicsList&>(*physicsList);
}

auto Cut::FetchNeutronTrackingCut() -> G4NeutronTrackingCut* {
    const auto physicsList{G4RunManager::GetRunManager()->GetUserPhysicsList()};
    const auto modularPhysicsList{physicsList ? dynamic_cast<const G4VModularPhysicsList*>(physicsList) : nullptr};
    return modularPhysicsList ? const_cast<G4NeutronTrackingCut*>(dynamic_cast<const G4NeutronTrackingCut*>(
                                    modularPhysicsList->GetPhysics("neutronTrackingCut"))) :
                                nullptr;
}

auto Cut::FetchNeutronKiller() -> G4NeutronKiller* {
    const auto processManager{G4Neutron::Neutron()->GetProcessManager()};
    return processManager ? dynamic_cast<G4NeutronKiller*>(processManager->GetProcess("nKiller")) : nullptr;
}

} // namespace MusAirS
