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
HadronicInteraction<AConfiguration>::HadronicInteraction(CRMCService& service, G4HadronicInteraction* fallback) :
    G4HadronicInteraction{G4String{AConfiguration::name}},
    fService{service},
    fFallback{fallback},
    fFallbackMaxEnergy{fallback == nullptr ? 0. : fallback->GetMaxEnergy()},
    fFinalState{},
    fFinalStateList{},
    fUnknownDropped{false},
    fEnergyDeficit{false},
    fFallbackUsed{false},
    fUnknownCount{} {}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::ApplyYourself(const G4HadProjectile& projectile, G4Nucleus& target) -> G4HadFinalState* {
    fFinalState.Clear();
    fFinalState.SetStatusChange(stopAndKill);
    fUnknownDropped = false;
    fEnergyDeficit = false;
    fFallbackUsed = false;

    const auto& definition{*projectile.GetDefinition()};
    const auto projectileID{definition.GetPDGEncoding()};
    if (projectileID == 0 or not fService.ProjectileSupported(projectileID)) {
        const auto kineticEnergyPerNucleon{projectile.GetKineticEnergy() / Projectile::MassNumber(definition)};
        if (fFallback == nullptr or
            kineticEnergyPerNucleon <= fFallback->GetMaxEnergy() or
            kineticEnergyPerNucleon > fFallbackMaxEnergy) [[unlikely]] {
            Mustard::Geant4X::Exception<FatalException>(
                "MusAirS.HadronicInteraction.UnsupportedProjectile",
                fmt::format(
                    "{} was selected for the unsupported projectile '{}' at {:.6g} GeV per nucleon.",
                    AConfiguration::name, definition.GetParticleName(), kineticEnergyPerNucleon / CLHEP::GeV));
        }
        fFallbackUsed = true;
        return fFallback->ApplyYourself(projectile, target);
    }

    const Nuclide targetNuclide{target.GetZ_asInt(), target.GetA_asInt()};
    const auto targetID{Projectile::TargetPDGID(targetNuclide.z, targetNuclide.a)};
    const auto projectileMassNumber{Projectile::MassNumber(definition)};
    const auto pzPerNucleon{projectile.Get4Momentum().pz() / projectileMassNumber};
    fService.Generate(pzPerNucleon, projectileID, targetID, fFinalStateList);

    double knownFinalEnergy{};
    for (auto&& finalState : std::as_const(fFinalStateList)) {
        const auto particle{Projectile::ParticleDefinition(finalState.pdgID)};
        if (particle != nullptr) {
            fFinalState.AddSecondary(new G4DynamicParticle{particle, G4LorentzVector{finalState.momentum}});
            knownFinalEnergy += finalState.momentum.e();
            continue;
        }
        // If this is a nuclear cluster, expand it into its constituent nucleons
        // instead of dropping it, sharing the cluster energy and momentum equally.
        // Geant4 projects each nucleon onto its PDG mass shell, which can change the
        // total three-momentum and, for very soft nucleons, increase their energy.
        if (const auto composition{Projectile::DecomposeNucleus(finalState.pdgID)}) {
            const auto proton{Projectile::ParticleDefinition(composition->protonPDGID)};
            const auto neutron{Projectile::ParticleDefinition(composition->neutronPDGID)};
            if (proton != nullptr and neutron != nullptr) {
                const auto nucleonMomentum{finalState.momentum * (1. / (composition->protonCount + composition->neutronCount))};
                for (int j{}; j < composition->protonCount; ++j) {
                    fFinalState.AddSecondary(new G4DynamicParticle{proton, G4LorentzVector{nucleonMomentum}});
                }
                for (int j{}; j < composition->neutronCount; ++j) {
                    fFinalState.AddSecondary(new G4DynamicParticle{neutron, G4LorentzVector{nucleonMomentum}});
                }
                knownFinalEnergy += finalState.momentum.e();
                continue;
            }
        }
        fUnknownDropped = true;
        constexpr int maxUnknownWarningCount{5};
        if (fUnknownCount[finalState.pdgID]++ < maxUnknownWarningCount) {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.HadronicInteraction.UnmappedFinalStateParticle",
                fmt::format(
                    "Cannot map {} final-state particle with PDG ID {} to a Geant4 particle; "
                    "dropping it and depositing its energy {:g} GeV locally.",
                    AConfiguration::name, finalState.pdgID, finalState.momentum.e() / CLHEP::GeV));
        }
    }
    const auto initialEnergy{projectile.Get4Momentum().e() +
                             G4NucleiProperties::GetNuclearMass(targetNuclide.a, targetNuclide.z)};
    const auto localEnergyDeposit{std::max(0., initialEnergy - knownFinalEnergy)};
    if (localEnergyDeposit > 0) {
        fFinalState.SetLocalEnergyDeposit(localEnergyDeposit);
        fEnergyDeficit = localEnergyDeposit > 1.e-6 * initialEnergy;
    }

#if MUSAIRS_CRMC_STRICT_ENERGY_CHECK
    // Dropped unknown particles are already included in localEnergyDeposit.
    const auto finalEnergy{localEnergyDeposit + knownFinalEnergy};
    if (std::abs(finalEnergy - initialEnergy) > 1e-3 * initialEnergy) [[unlikely]] {
        Mustard::Geant4X::Exception<JustWarning>(
            "MusAirS.HadronicInteraction.FinalStateEnergyMismatch",
            fmt::format(
                "{} final-state energy {:.6g} GeV differs from the initial energy {:.6g} GeV.",
                AConfiguration::name, finalEnergy / CLHEP::GeV, initialEnergy / CLHEP::GeV));
    }
#endif

    return &fFinalState;
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::IsApplicable(const G4HadProjectile& projectile, G4Nucleus&) -> bool {
    const auto& definition{*projectile.GetDefinition()};
    const auto pdgID{definition.GetPDGEncoding()};
    if (pdgID == 0) [[unlikely]] {
        return false; // GenericIon placeholder; an actual ion has its own PDG ID.
    }
    if (fService.ProjectileSupported(pdgID)) {
        return true;
    }
    if (fFallback == nullptr) {
        return false;
    }
    const auto kineticEnergyPerNucleon{projectile.GetKineticEnergy() / Projectile::MassNumber(definition)};
    return kineticEnergyPerNucleon > fFallback->GetMaxEnergy() and
           kineticEnergyPerNucleon <= fFallbackMaxEnergy;
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::GetFatalEnergyCheckLevels() const -> const std::pair<double, double> {
    if (fFallbackUsed and fFallback != nullptr) {
        return fFallback->GetFatalEnergyCheckLevels();
    }
    if (fUnknownDropped or fEnergyDeficit) {
        return {1., 1.e30 * CLHEP::GeV};
    }
    return G4HadronicInteraction::GetFatalEnergyCheckLevels();
}

template<CRMCConfiguration AConfiguration>
auto HadronicInteraction<AConfiguration>::GetEnergyMomentumCheckLevels() const -> std::pair<double, double> {
    if (fFallbackUsed and fFallback != nullptr) {
        return fFallback->GetEnergyMomentumCheckLevels();
    }
    return G4HadronicInteraction::GetEnergyMomentumCheckLevels();
}

} // namespace MusAirSCRMC
