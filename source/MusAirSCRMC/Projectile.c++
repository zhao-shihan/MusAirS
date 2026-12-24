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

#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4DynamicParticle.hh"
#include "G4ParticleDefinition.hh"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace MusAirSCRMC {

auto Projectile::CRMCID(const G4ParticleDefinition& projectile) -> int {
    const auto pdgID{projectile.GetPDGEncoding()};
    if (std::abs(pdgID) < Nuclide::PDGIonBase()) {
        return pdgID;
    }
    if (pdgID < 0) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The anti-nucleus '{}' (PDG ID {}) has no CRMC projectile identifier.",
            projectile.GetParticleName(), pdgID));
    }
    const auto nuclide{Nuclide::FromPDGID(pdgID)};
    if (nuclide.z <= 0 or nuclide.a <= 0 or nuclide.z > nuclide.a or
        Nuclide::FromCRMCID(nuclide.CRMCID()) != nuclide) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The nucleus '{}' (PDG ID {}) decodes to an invalid (Z, A) = ({}, {}); "
            "it cannot be represented by the CRMC nuclear identifier.",
            projectile.GetParticleName(), pdgID, nuclide.z, nuclide.a));
    }
    return nuclide.CRMCID();
}

auto Projectile::MassNumber(const G4ParticleDefinition& projectile) -> int {
    return std::max(1, projectile.GetAtomicMass());
}

auto Projectile::KineticEnergyPerNucleon(const G4DynamicParticle& projectile) -> double {
    return projectile.GetKineticEnergy() / MassNumber(*projectile.GetDefinition());
}

auto Projectile::MomentumPerNucleon(double massPerNucleon, double kineticEnergyPerNucleon) -> double {
    return std::sqrt(kineticEnergyPerNucleon * (kineticEnergyPerNucleon + 2. * massPerNucleon));
}

auto Projectile::MassPerNucleon(const G4ParticleDefinition& projectile) -> double {
    return projectile.GetPDGMass() / MassNumber(projectile);
}

auto Projectile::MomentumPerNucleon(const G4ParticleDefinition& projectile, double kineticEnergyPerNucleon) -> double {
    return MomentumPerNucleon(MassPerNucleon(projectile), kineticEnergyPerNucleon);
}

} // namespace MusAirSCRMC
