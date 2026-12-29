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
IonInelasticCrossSectionDataSet<AConfiguration>::IonInelasticCrossSectionDataSet(
    const InelasticCrossSectionTable& table, CRMCService& service,
    std::unique_ptr<G4CrossSectionDataStore> geant4Store,
    double transitionMin, double transitionMax) :
    G4VCrossSectionDataSet{fmt::format("{} inelastic cross section (ions)", AConfiguration::name)},
    fTable{table},
    fService{service},
    fGeant4Store{std::move(geant4Store)},
    fGeant4Last{},
    fTransitionMin{transitionMin},
    fTransitionMax{transitionMax} {
    if (fGeant4Store == nullptr or fGeant4Store->GetDataSetList().empty()) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.IonInelasticCrossSectionDataSet.MissingGeant4CrossSection",
            fmt::format(
                "{} has no Geant4 cross section for the shared ion inelastic process.",
                AConfiguration::name));
    }
    fGeant4Last = fGeant4Store->GetDataSetList().back();
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::IsElementApplicable(
    const G4DynamicParticle* projectile, int z, const G4Material* material) -> bool {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->IsElementApplicable(projectile, z, material);
    }
    return false;
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::IsIsoApplicable(
    const G4DynamicParticle* projectile, int z, int a,
    const G4Element* element, const G4Material* material) -> bool {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->IsIsoApplicable(projectile, z, a, element, material);
    }
    return energy <= fTable.EnergyMax() and
           ProjectileApplicable(projectile->GetDefinition()->GetPDGEncoding()) and
           fTable.TargetHasCRMCXS(Projectile::TargetPDGID(z, a));
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::GetElementCrossSection(
    const G4DynamicParticle* projectile, int z, const G4Material* material) -> double {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->GetElementCrossSection(projectile, z, material);
    }
    const auto element{FindElement(z, material)};
    if (element == nullptr) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.IonInelasticCrossSectionDataSet.TargetElementNotFound",
            fmt::format(
                "Cannot find the target element with Z={} for the {} cross-section blend.",
                z, AConfiguration::name));
    }
    if (not ProjectileApplicable(projectile->GetDefinition()->GetPDGEncoding())) {
        return fGeant4Store->GetCrossSection(projectile, element, material);
    }
    const auto abundance{element->GetRelativeAbundanceVector()};
    const auto isotopeCount{static_cast<int>(element->GetNumberOfIsotopes())};
    double crossSection{};
    for (int i{}; i < isotopeCount; ++i) {
        const auto isotope{element->GetIsotope(i)};
        crossSection += abundance[i] * GetIsoCrossSection(
                                           projectile, z, isotope->GetN(), isotope, element, material);
    }
    return crossSection;
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::GetIsoCrossSection(
    const G4DynamicParticle* projectile, int z, int a,
    const G4Isotope* isotope, const G4Element* element, const G4Material* material) -> double {
    const auto& definition{*projectile->GetDefinition()};
    const auto projectileID{definition.GetPDGEncoding()};
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Store->GetCrossSection(projectile, z, a, isotope, element, material);
    }
    const auto targetID{Projectile::TargetPDGID(z, a)};
    if (not ProjectileApplicable(projectileID) or not fTable.TargetHasCRMCXS(targetID)) {
        return fGeant4Store->GetCrossSection(projectile, z, a, isotope, element, material);
    }
    const auto crmcCrossSection{CRMCCrossSection(projectileID, targetID, energy, definition)};
    if (energy >= fTransitionMax) {
        return crmcCrossSection;
    }
    const auto weight{TransitionWeight(energy)};
    const auto geant4CrossSection{fGeant4Store->GetCrossSection(projectile, z, a, isotope, element, material)};
    return (1. - weight) * geant4CrossSection + weight * crmcCrossSection;
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::SelectIsotope(
    const G4Element* element, double kineticEnergy, double logKineticEnergy) -> const G4Isotope* {
    return fGeant4Last->SelectIsotope(element, kineticEnergy, logKineticEnergy);
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::FindElement(int z, const G4Material* material) const -> const G4Element* {
    if (material != nullptr) {
        const auto elementCount{static_cast<int>(material->GetNumberOfElements())};
        for (int i{}; i < elementCount; ++i) {
            const auto element{material->GetElement(i)};
            if (element->GetZasInt() == z) {
                return element;
            }
        }
    }
    return G4NistManager::Instance()->FindElement(z);
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::ProjectileApplicable(int projectileID) const -> bool {
    return projectileID != 0 and
           (fTable.ProjectileHasCRMCXS(projectileID) or fService.ProjectileSupported(projectileID));
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::CRMCCrossSection(
    int projectileID, int targetID, double energy, const G4ParticleDefinition& definition) -> double {
    if (fTable.ProjectileHasCRMCXS(projectileID)) {
        return fTable.CrossSection(projectileID, targetID, energy);
    }
    const auto momentumPerNucleon{
        Projectile::MomentumPerNucleon(Projectile::MassPerNucleon(definition), energy)};
    return fService.InelasticCrossSectionFast(momentumPerNucleon, projectileID, targetID);
}

template<CRMCConfiguration AConfiguration>
auto IonInelasticCrossSectionDataSet<AConfiguration>::TransitionWeight(double energy) const -> double {
    return std::clamp((energy - fTransitionMin) / (fTransitionMax - fTransitionMin), 0., 1.);
}

} // namespace MusAirSCRMC
