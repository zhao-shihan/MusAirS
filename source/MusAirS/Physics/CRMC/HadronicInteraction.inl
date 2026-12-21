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
HadronicInteraction<APolicy>::HadronicInteraction(const APolicy& policy, typename APolicy::Service& service) :
    G4HadronicInteraction{G4String{policy.name}},
    fPolicy{policy},
    fService{service},
    fFinalState{},
    fFinalStateData{},
    fUnknownDropped{false},
    fUnknownCount{} {}

template<CRMCPolicy APolicy>
auto HadronicInteraction<APolicy>::ApplyYourself(const G4HadProjectile& projectile, G4Nucleus& target) -> G4HadFinalState* {
    fFinalState.Clear();
    fFinalState.SetStatusChange(stopAndKill);
    fUnknownDropped = false;

    const auto& definition{*projectile.GetDefinition()};
    const auto targetA{target.GetA_asInt()};
    const auto targetZ{target.GetZ_asInt()};
    const auto targetID{IonID::Encode(targetZ, targetA)};
    const auto projectileID{ProjectileID(definition)};
    const auto projectileMassNumber{std::max(1, definition.GetAtomicMass())};
    const auto pzPerNucleon{projectile.Get4Momentum().pz() / CLHEP::GeV / projectileMassNumber};
    fService.Generate(pzPerNucleon, projectileID, targetID, fFinalStateData);

    constexpr auto maxUnknownWarningCount{5};
    double unknownEnergy{};
    for (auto&& finalState : std::as_const(fFinalStateData)) {
        const auto particle{ParticleDefinition(finalState.pdgID)};
        if (particle == nullptr) {
            unknownEnergy += finalState.momentum.e();
            fUnknownDropped = true;
            if (fUnknownCount[finalState.pdgID]++ < maxUnknownWarningCount) {
                Mustard::Geant4X::Exception<JustWarning>(fmt::format(
                    "Cannot map {} final-state particle with PDG ID {} to a Geant4 particle; "
                    "dropping it and depositing its energy {:g} GeV locally.",
                    fPolicy.name, finalState.pdgID, finalState.momentum.e()));
            }
            continue;
        }
        fFinalState.AddSecondary(new G4DynamicParticle{particle, G4LorentzVector{finalState.momentum * CLHEP::GeV}});
    }
    if (unknownEnergy > 0) {
        fFinalState.SetLocalEnergyDeposit(unknownEnergy * CLHEP::GeV);
    }

#if MUSAIRS_CRMC_STRICT_ENERGY_CHECK
    const auto initialEnergy{projectile.Get4Momentum().e() + G4NucleiProperties::GetNuclearMass(targetA, targetZ)};
    double finalEnergy{};
    for (auto&& finalState : std::as_const(fFinalStateData)) {
        finalEnergy += finalState.momentum.e() * CLHEP::GeV;
    }
    if (std::abs(finalEnergy - initialEnergy) > 1e-3 * initialEnergy) {
        Mustard::Geant4X::Exception<JustWarning>(fmt::format(
            "{} final-state energy {:.6g} GeV differs from the initial energy {:.6g} GeV.",
            fPolicy.name, finalEnergy / CLHEP::GeV, initialEnergy / CLHEP::GeV));
    }
#endif

    return &fFinalState;
}

template<CRMCPolicy APolicy>
auto HadronicInteraction<APolicy>::IsApplicable(const G4HadProjectile& projectile, G4Nucleus&) -> bool {
    const auto pdgID{projectile.GetDefinition()->GetPDGEncoding()};
    if (pdgID == 0) {
        return false; // GenericIon placeholder; an actual ion has its own PDG ID.
    }
    return fService.ProjectileSupported(pdgID);
}

template<CRMCPolicy APolicy>
auto HadronicInteraction<APolicy>::GetFatalEnergyCheckLevels() const -> const std::pair<double, double> {
    if (fUnknownDropped) {
        return {1., 1.e30 * CLHEP::GeV};
    }
    return G4HadronicInteraction::GetFatalEnergyCheckLevels();
}

template<CRMCPolicy APolicy>
auto HadronicInteraction<APolicy>::ParticleDefinition(int pdgID) -> G4ParticleDefinition* {
    const auto particleTable{G4ParticleTable::GetParticleTable()};
    if (const auto particle{particleTable->FindParticle(pdgID)}) {
        return particle;
    }
    if (pdgID > IonID::Base()) {
        const auto [z, a]{IonID::DecodePDG(pdgID)};
        if (z > 0 and a > 0) {
            const auto ionTable{particleTable->GetIonTable()};
            return ionTable->GetIon(z, a);
        }
    }
    return nullptr;
}

template<CRMCPolicy APolicy>
auto HadronicInteraction<APolicy>::ProjectileID(const G4ParticleDefinition& projectile) -> int {
    const auto pdgID{projectile.GetPDGEncoding()};
    if (std::abs(pdgID) > IonID::Base()) {
        return IonID::Encode(projectile.GetAtomicNumber(), projectile.GetAtomicMass());
    }
    return pdgID;
}

} // namespace MusAirS::inline Physics::CRMC
