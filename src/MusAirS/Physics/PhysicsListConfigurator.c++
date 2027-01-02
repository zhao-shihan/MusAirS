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

#include "MusAirS/Physics/PhysicsListConfigurator.h++"

#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/Geant4X/Physics/HadronDecayMakeSpinPhysics.h++"
#include "Mustard/Geant4X/Physics/HadronTauDecayPhysics.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4EmExtraPhysics.hh"
#include "G4EmParameters.hh"
#include "G4EmStandardPhysics_option1.hh"
#include "G4HadronicParameters.hh"
#include "G4SpinDecayPhysics.hh"
#include "G4VModularPhysicsList.hh"

namespace MusAirS::inline Physics {

auto PhysicsListConfigurator::Apply(G4VModularPhysicsList& physicsList, int verbose) -> void {
    if (physicsList.GetPhysics("G4EmStandard_opt1") == nullptr) {
        physicsList.ReplacePhysics(new G4EmStandardPhysics_option1{verbose});
    }
    if (physicsList.GetPhysics("SpinDecay") == nullptr) {
        physicsList.RegisterPhysics(new G4SpinDecayPhysics{verbose});
    }
    if (physicsList.GetPhysics("HadronTauDecayPhysics") == nullptr) {
        physicsList.RegisterPhysics(new Mustard::Geant4X::HadronTauDecayPhysics{verbose});
    }
    if (physicsList.GetPhysics("HadronDecayMakeSpinPhysics") == nullptr) {
        physicsList.RegisterPhysics(new Mustard::Geant4X::HadronDecayMakeSpinPhysics{verbose});
    }

    if (const auto emExtra{const_cast<G4EmExtraPhysics*>(dynamic_cast<const G4EmExtraPhysics*>(
            physicsList.GetPhysics("G4GammaLeptoNuclearPhys")))}) {
        emExtra->GammaToMuMu(true);
        emExtra->MuonToMuMu(true);
        emExtra->PositronToMuMu(true);
        emExtra->PositronToHadrons(true);
    } else {
        Mustard::Geant4X::MasterException<JustWarning>(
            "MusAirS.PhysicsListConfigurator.MissingLeptoNuclearPhysics",
            "The physics list has no 'G4GammaLeptoNuclearPhys' physics constructor; the extra conversion processes are not enabled.");
    }

    using namespace Mustard::LiteralUnit::Energy;
    G4HadronicParameters::Instance()->SetMaxEnergy(1_PeV);
    G4EmParameters::Instance()->SetMaxEnergy(1_PeV);
}

} // namespace MusAirS::inline Physics
