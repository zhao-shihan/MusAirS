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

namespace MusAirSGenCRMCXSTable {

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
XSTableSpecification<AConfiguration>::XSTableSpecification(double energyMin, double energyMax, int pointCount) :
    fProjectiles{},
    fTargets{},
    fEnergyMin{energyMin},
    fEnergyMax{energyMax},
    fPointCount{pointCount} {
    if (pointCount < 2) {
        Mustard::Throw<std::invalid_argument>(fmt::format(
            "The number of energy points must be at least 2, got {}.", pointCount));
    }
    if (not std::isfinite(energyMin) or not std::isfinite(energyMax) or
        energyMin <= 0 or energyMax <= energyMin) {
        Mustard::Throw<std::invalid_argument>(fmt::format(
            "Invalid energy range [{:g}, {:g}] GeV per nucleon.",
            energyMin / CLHEP::GeV, energyMax / CLHEP::GeV));
    }

    const auto& projectilesWithCRMCXS{AConfiguration::projectilesWithCRMCXS};
    fProjectiles.reserve(ssize(projectilesWithCRMCXS));
    for (auto&& projectileID : projectilesWithCRMCXS) {
        const auto definition{MusAirSCRMC::Projectile::ParticleDefinition(projectileID)};
        if (definition == nullptr) {
            Mustard::Throw<std::invalid_argument>(fmt::format(
                "No Geant4 particle definition for the projectile PDG ID {}.", projectileID));
        }
        fProjectiles.push_back({projectileID, definition});
    }
    std::ranges::sort(fProjectiles, [](const auto& lhs, const auto& rhs) {
        return lhs.id < rhs.id;
    });

    fTargets = AirTargets();
    std::ranges::sort(fTargets);
}

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto XSTableSpecification<AConfiguration>::Energy(int index) const -> double {
    const auto logMin{std::log(fEnergyMin)};
    const auto logMax{std::log(fEnergyMax)};
    return std::exp(logMin + (logMax - logMin) * index / (fPointCount - 1));
}

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto XSTableSpecification<AConfiguration>::AirTargets() -> std::vector<int> {
    const auto air{G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR")};
    std::vector<int> targets;
    const auto elementCount{static_cast<int>(air->GetNumberOfElements())};
    for (int i{}; i < elementCount; ++i) {
        const auto element{air->GetElement(i)};
        const auto isotopeCount{static_cast<int>(element->GetNumberOfIsotopes())};
        for (int j{}; j < isotopeCount; ++j) {
            const auto isotope{element->GetIsotope(j)};
            targets.push_back(MusAirSCRMC::Projectile::TargetPDGID(isotope->GetZ(), isotope->GetN()));
        }
    }
    return targets;
}

} // namespace MusAirSGenCRMCXSTable
