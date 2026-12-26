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

#pragma once

#include "Mustard/Utility/ClassSemanticHelper.h++"

#include "G4DynamicParticle.hh"
#include "G4ParticleDefinition.hh"

#include <algorithm>
#include <cmath>

namespace MusAirSCRMC {

/// @brief Conversions between Geant4 projectile data and CRMC conventions.
///
/// All numeric inputs and outputs of this class use Geant4 units.
class Projectile : public Mustard::NonconstructibleBase {
public:
    /// @brief Return the CRMC projectile identifier for a Geant4 projectile.
    /// @param projectile Geant4 particle definition.
    /// @return PDG ID for a non-nuclear projectile, or Z*10000+A*10 for a positive nucleus.
    /// @throws Mustard::Geant4X::Exception<FatalException> for an anti-nucleus or an invalid nucleus.
    /// Model-specific mass-number limits are enforced by the model service/configuration, not here.
    static auto CRMCID(const G4ParticleDefinition& projectile) -> int;

    /// @brief Return the number of nucleons used by Geant4's hadronic energy range.
    /// @param projectile Geant4 particle definition.
    /// @return The nucleus mass number, or one for a non-nuclear projectile.
    static auto MassNumber(const G4ParticleDefinition& projectile) -> int { return std::max(1, projectile.GetAtomicMass()); }

    /// @brief Return the projectile kinetic energy per nucleon used by Geant4.
    /// @param projectile Incident Geant4 projectile.
    /// @return Kinetic energy per nucleon in Geant4 energy units.
    static auto KineticEnergyPerNucleon(const G4DynamicParticle& projectile) -> double { return projectile.GetKineticEnergy() / MassNumber(*projectile.GetDefinition()); }

    /// @brief Return the projectile momentum per nucleon.
    /// @param massPerNucleon Projectile mass per nucleon in Geant4 energy units.
    /// @param kineticEnergyPerNucleon Projectile kinetic energy per nucleon in Geant4 energy units.
    /// @return Total momentum magnitude per nucleon in Geant4 momentum units.
    static auto MomentumPerNucleon(double massPerNucleon, double kineticEnergyPerNucleon) -> double { return std::sqrt(kineticEnergyPerNucleon * (kineticEnergyPerNucleon + 2. * massPerNucleon)); }

    /// @brief Return the projectile mass per nucleon.
    /// @param projectile Geant4 particle definition.
    /// @return Mass per nucleon in Geant4 energy units.
    static auto MassPerNucleon(const G4ParticleDefinition& projectile) -> double { return projectile.GetPDGMass() / MassNumber(projectile); }

    /// @brief Return the projectile momentum per nucleon at a given kinetic energy per nucleon.
    /// @param projectile Geant4 particle definition.
    /// @param kineticEnergyPerNucleon Kinetic energy per nucleon in Geant4 energy units.
    /// @return Total momentum magnitude per nucleon in Geant4 momentum units.
    static auto MomentumPerNucleon(const G4ParticleDefinition& projectile, double kineticEnergyPerNucleon) -> double { return MomentumPerNucleon(MassPerNucleon(projectile), kineticEnergyPerNucleon); }
};

} // namespace MusAirSCRMC
