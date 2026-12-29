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
#include <optional>

namespace MusAirSCRMC {

/// @brief Projectile and target helpers for canonical PDG identifiers and Geant4 data.
///
/// Projectiles and targets are identified outside the CRMC boundary by
/// canonical PDG IDs: hadrons, including protons and neutrons, use signed PDG
/// IDs, and nuclei other than protons and neutrons use signed PDG ion IDs, with
/// negative IDs denoting antinuclei. All numeric inputs and outputs of this class
/// use Geant4 units.
class Projectile : public Mustard::NonconstructibleBase {
public:
    /// @brief Constituent nucleons of a nuclear cluster.
    struct NucleonContent {
        int protonPDGID;  ///< PDG ID of the (anti)proton.
        int neutronPDGID; ///< PDG ID of the (anti)neutron.
        int protonCount;  ///< Number of (anti)protons.
        int neutronCount; ///< Number of (anti)neutrons.
    };

public:
    /// @brief Return the canonical PDG identifier for a target nucleus.
    /// @param z Atomic number.
    /// @param a Mass number.
    /// @return 2212 for a proton, 2112 for a neutron, or the PDG ion identifier otherwise.
    /// @pre Either a == 1 and z in {0, 1}, or 1 <= z <= a and a > 1.
    static auto TargetPDGID(int z, int a) -> int;

    /// @brief Return the Geant4 particle definition for a canonical PDG identifier.
    /// @param pdgID Canonical PDG projectile identifier.
    /// @return The matching Geant4 definition, or nullptr if Geant4 has no matching definition.
    /// @pre A Geant4 run manager with a user physics list has initialized the Geant4 particle and ion tables.
    /// @note Named antinuclei additionally require the physics list to have constructed
    ///       the light-ion particle definitions; without them this function returns
    ///       nullptr for those IDs and the caller may use the nuclear-cluster fallback.
    static auto ParticleDefinition(int pdgID) -> const G4ParticleDefinition*;

    /// @brief Return the constituent nucleons of a nuclear cluster.
    /// @param pdgID Canonical PDG identifier.
    /// @return The composition of a valid nucleus, antinucleus, or neutral nuclear
    ///         cluster with A > 1; std::nullopt otherwise.
    static auto DecomposeNucleus(int pdgID) -> std::optional<NucleonContent>;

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

private:
    static constexpr auto fgProtonPDGID{2212};
    static constexpr auto fgNeutronPDGID{2112};
};

} // namespace MusAirSCRMC
