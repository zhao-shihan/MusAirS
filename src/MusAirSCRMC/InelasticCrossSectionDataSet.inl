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
InelasticCrossSectionDataSet<AConfiguration>::InelasticCrossSectionDataSet(
    const InelasticCrossSectionTable& table, const G4ParticleDefinition& projectile,
    std::unique_ptr<G4CrossSectionDataStore> geant4Store,
    double transitionMin, double transitionMax) :
    G4VCrossSectionDataSet{fmt::format("{} inelastic cross section ({})", AConfiguration::name, projectile.GetParticleName())},
    fTable{table},
    fProjectileID{projectile.GetPDGEncoding()},
    fProjectileMassNumber{Projectile::MassNumber(projectile)},
    fProjectileDefinition{&projectile},
    fGeant4Store{std::move(geant4Store)},
    fGeant4Last{},
    fTransitionMin{transitionMin},
    fTransitionMax{transitionMax} {
    if (fGeant4Store == nullptr or fGeant4Store->GetDataSetList().empty()) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.InelasticCrossSectionDataSet.MissingGeant4CrossSection",
            fmt::format(
                "{} has no Geant4 cross section for the inelastic process of '{}'.",
                AConfiguration::name, projectile.GetParticleName()));
    }
    fGeant4Last = fGeant4Store->GetDataSetList().back();
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::IsElementApplicable(
    const G4DynamicParticle* projectile, int z, const G4Material* material) -> bool {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->IsElementApplicable(projectile, z, material);
    }
    return energy < fTransitionMax and
           fGeant4Last->IsElementApplicable(projectile, z, material);
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::IsIsoApplicable(
    const G4DynamicParticle* projectile, int z, int a,
    const G4Element* element, const G4Material* material) -> bool {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->IsIsoApplicable(projectile, z, a, element, material);
    }
    return energy <= fTable.EnergyMax() and
           fTable.ProjectileHasCRMCXS(fProjectileID) and
           fTable.TargetHasCRMCXS(Projectile::TargetPDGID(z, a));
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::GetElementCrossSection(
    const G4DynamicParticle* projectile, int z, const G4Material* material) -> double {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->GetElementCrossSection(projectile, z, material);
    }
    const auto element{FindElement(z, material)};
    if (element == nullptr) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.InelasticCrossSectionDataSet.TargetElementNotFound",
            fmt::format(
                "Cannot find the target element with Z={} for the {} cross-section blend.",
                z, AConfiguration::name));
    }
    const auto [geant4Rate, crmcRate]{
        ElementCrossSectionRates(*projectile, *element, material, energy)};
    return geant4Rate + crmcRate;
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::GetIsoCrossSection(
    const G4DynamicParticle* projectile, int z, int a,
    const G4Isotope* isotope, const G4Element* element, const G4Material* material) -> double {
    const auto energy{Projectile::KineticEnergyPerNucleon(*projectile)};
    if (energy <= fTransitionMin) {
        return fGeant4Last->GetIsoCrossSection(projectile, z, a, isotope, element, material);
    }
    const auto crmcCrossSection{fTable.CrossSection(fProjectileID, Projectile::TargetPDGID(z, a), energy)};
    if (energy >= fTransitionMax) {
        return crmcCrossSection;
    }
    const auto weight{TransitionWeight(energy)};
    const auto geant4CrossSection{fGeant4Store->GetCrossSection(projectile, z, a, isotope, element, material)};
    return (1. - weight) * geant4CrossSection + weight * crmcCrossSection;
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::SelectIsotope(
    const G4Element* element, double kineticEnergy, double logKineticEnergy) -> const G4Isotope* {
    const auto energy{kineticEnergy / fProjectileMassNumber};
    if (energy <= fTransitionMin) {
        return fGeant4Last->SelectIsotope(element, kineticEnergy, logKineticEnergy);
    }
    if (energy >= fTransitionMax) {
        return SampleCRMCIsotope(*element, energy);
    }
    const G4ThreeVector direction{0., 0., 1.};
    const G4DynamicParticle projectile{fProjectileDefinition, direction, kineticEnergy};
    const auto [geant4Rate, crmcRate]{
        ElementCrossSectionRates(projectile, *element, nullptr, energy)};
    const auto totalRate{geant4Rate + crmcRate};
    if (totalRate <= 0) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.InelasticCrossSectionDataSet.NonPositiveCrossSection",
            fmt::format(
                "{} has a non-positive target cross section during the transition.",
                AConfiguration::name));
    }
    if (G4UniformRand() < crmcRate / totalRate) {
        return SampleCRMCIsotope(*element, energy);
    }
    return fGeant4Last->SelectIsotope(element, kineticEnergy, logKineticEnergy);
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::FindElement(int z, const G4Material* material) const -> const G4Element* {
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
auto InelasticCrossSectionDataSet<AConfiguration>::Geant4ElementCrossSection(
    const G4DynamicParticle& projectile, const G4Element& element, const G4Material* material) const -> double {
    const auto z{element.GetZasInt()};
    if (fGeant4Last->IsElementApplicable(&projectile, z, material)) {
        return fGeant4Last->GetElementCrossSection(&projectile, z, material);
    }
    return fGeant4Store->GetCrossSection(&projectile, &element, material);
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::ElementCrossSectionRates(
    const G4DynamicParticle& projectile, const G4Element& element, const G4Material* material, double energy) const -> std::pair<double, double> {
    const auto geant4CrossSection{Geant4ElementCrossSection(projectile, element, material)};
    const auto crmcCrossSection{CRMCElementCrossSection(element, energy)};
    const auto weight{TransitionWeight(energy)};
    return {(1. - weight) * geant4CrossSection, weight * crmcCrossSection};
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::CRMCElementCrossSection(
    const G4Element& element, double energy) const -> double {
    double crossSection{};
    const auto abundance{element.GetRelativeAbundanceVector()};
    const auto isotopeCount{static_cast<int>(element.GetNumberOfIsotopes())};
    for (int i{}; i < isotopeCount; ++i) {
        const auto isotope{element.GetIsotope(i)};
        crossSection += abundance[i] * fTable.CrossSection(
                                           fProjectileID,
                                           Projectile::TargetPDGID(isotope->GetZ(), isotope->GetN()), energy);
    }
    return crossSection;
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::SampleCRMCIsotope(
    const G4Element& element, double energy) const -> const G4Isotope* {
    const auto abundance{element.GetRelativeAbundanceVector()};
    const auto isotopeCount{static_cast<int>(element.GetNumberOfIsotopes())};
    double total{};
    for (int i{}; i < isotopeCount; ++i) {
        const auto isotope{element.GetIsotope(i)};
        total += abundance[i] * fTable.CrossSection(
                                    fProjectileID,
                                    Projectile::TargetPDGID(isotope->GetZ(), isotope->GetN()), energy);
    }
    if (total <= 0) {
        return element.GetIsotope(0);
    }
    const auto selected{G4UniformRand() * total};
    double sum{};
    for (int i{}; i < isotopeCount; ++i) {
        const auto isotope{element.GetIsotope(i)};
        sum += abundance[i] * fTable.CrossSection(
                                  fProjectileID,
                                  Projectile::TargetPDGID(isotope->GetZ(), isotope->GetN()), energy);
        if (selected <= sum) {
            return isotope;
        }
    }
    return element.GetIsotope(isotopeCount - 1);
}

template<CRMCConfiguration AConfiguration>
auto InelasticCrossSectionDataSet<AConfiguration>::TransitionWeight(double energy) const -> double {
    return std::clamp((energy - fTransitionMin) / (fTransitionMax - fTransitionMin), 0., 1.);
}

} // namespace MusAirSCRMC
