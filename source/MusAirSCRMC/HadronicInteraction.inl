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
HadronicInteraction<AConfiguration>::HadronicInteraction(typename AConfiguration::Service& service) :
    G4HadronicInteraction{G4String{AConfiguration::name}},
    fService{service},
    fFinalState{},
    fFinalStateList{},
    fUnknownDropped{false},
    fEnergyDeficit{false},
    fUnknownCount{} {}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::ApplyYourself(const G4HadProjectile& projectile, G4Nucleus& target) -> G4HadFinalState* {
    fFinalState.Clear();
    fFinalState.SetStatusChange(stopAndKill);
    fUnknownDropped = false;
    fEnergyDeficit = false;

    const auto& definition{*projectile.GetDefinition()};
    const Nuclide targetNuclide{target.GetZ_asInt(), target.GetA_asInt()};
    const auto projectileID{Projectile::CRMCID(definition)};
    const auto projectileMassNumber{Projectile::MassNumber(definition)};
    const auto pzPerNucleon{projectile.Get4Momentum().pz() / projectileMassNumber};
    fService.Generate(pzPerNucleon, projectileID, targetNuclide.CRMCID(), fFinalStateList);

    constexpr int maxUnknownWarningCount{5};
    double knownFinalEnergy{};
    for (auto&& finalState : std::as_const(fFinalStateList)) {
        const auto particle{ParticleDefinition(finalState.pdgID)};
        if (particle == nullptr) {
            fUnknownDropped = true;
            if (fUnknownCount[finalState.pdgID]++ < maxUnknownWarningCount) {
                Mustard::Geant4X::Exception<JustWarning>(fmt::format(
                    "Cannot map {} final-state particle with PDG ID {} to a Geant4 particle; "
                    "dropping it and depositing its energy {:g} GeV locally.",
                    AConfiguration::name, finalState.pdgID, finalState.momentum.e() / CLHEP::GeV));
            }
            continue;
        }
        fFinalState.AddSecondary(new G4DynamicParticle{particle, G4LorentzVector{finalState.momentum}});
        knownFinalEnergy += finalState.momentum.e();
    }
    const auto initialEnergy{projectile.Get4Momentum().e() +
                             G4NucleiProperties::GetNuclearMass(targetNuclide.a, targetNuclide.z)};
    const auto localEnergyDeposit{std::max(0., initialEnergy - knownFinalEnergy)};
    if (localEnergyDeposit > 0) {
        fFinalState.SetLocalEnergyDeposit(localEnergyDeposit);
        fEnergyDeficit = localEnergyDeposit > 1.e-6 * initialEnergy;
    }

#if MUSAIRS_CRMC_STRICT_ENERGY_CHECK
    auto finalEnergy{localEnergyDeposit};
    for (auto&& finalState : std::as_const(fFinalStateList)) {
        finalEnergy += finalState.momentum.e();
    }
    if (std::abs(finalEnergy - initialEnergy) > 1e-3 * initialEnergy) {
        Mustard::Geant4X::Exception<JustWarning>(fmt::format(
            "{} final-state energy {:.6g} GeV differs from the initial energy {:.6g} GeV.",
            AConfiguration::name, finalEnergy / CLHEP::GeV, initialEnergy / CLHEP::GeV));
    }
#endif

    return &fFinalState;
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::IsApplicable(const G4HadProjectile& projectile, G4Nucleus&) -> bool {
    const auto pdgID{projectile.GetDefinition()->GetPDGEncoding()};
    if (pdgID == 0) [[unlikely]] {
        return false; // GenericIon placeholder; an actual ion has its own PDG ID.
    }
    return fService.ProjectileSupported(pdgID);
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::GetFatalEnergyCheckLevels() const -> const std::pair<double, double> {
    if (fUnknownDropped or fEnergyDeficit) {
        return {1., 1.e30 * CLHEP::GeV};
    }
    return G4HadronicInteraction::GetFatalEnergyCheckLevels();
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::ParticleDefinition(int pdgID) -> G4ParticleDefinition* {
    const auto particleTable{G4ParticleTable::GetParticleTable()};
    if (const auto particle{particleTable->FindParticle(pdgID)}) {
        return particle;
    }
    if (pdgID > Nuclide::PDGIonBase()) {
        const auto nuclide{Nuclide::FromPDGID(pdgID)};
        if (nuclide.z > 0 and nuclide.a > 0) {
            const auto ionTable{particleTable->GetIonTable()};
            return ionTable->GetIon(nuclide.z, nuclide.a);
        }
    }
    return nullptr;
}

} // namespace MusAirSCRMC
