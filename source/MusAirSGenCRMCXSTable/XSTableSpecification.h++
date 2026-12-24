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

#include "MusAirSCRMC/CRMCConcept.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"

#include "Mustard/IO/PrettyLog.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Alpha.hh"
#include "G4Deuteron.hh"
#include "G4Element.hh"
#include "G4He3.hh"
#include "G4Isotope.hh"
#include "G4KaonMinus.hh"
#include "G4KaonPlus.hh"
#include "G4KaonZeroLong.hh"
#include "G4KaonZeroShort.hh"
#include "G4Material.hh"
#include "G4Neutron.hh"
#include "G4NistManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4PionMinus.hh"
#include "G4PionPlus.hh"
#include "G4Proton.hh"
#include "G4Triton.hh"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace MusAirSGenCRMCXSTable {

/// @brief Complete specification of a CRMC inelastic cross-section table for one model.
///
/// A specification resolves the model configuration's table projectile IDs to
/// Geant4 particle definitions, owns the G4_AIR target nuclide list and the
/// logarithmic energy grid. It is the only place where the generator decides
/// what to compute; the runtime table consumer has its own, independent loader.
/// @tparam AConfiguration CRMC model configuration.
template<MusAirSCRMC::CRMCConfiguration AConfiguration>
class XSTableSpecification {
public:
    /// @brief Projectile entry: CRMC identifier and Geant4 particle definition.
    struct ProjectileEntry {
        int id;                                 ///< Signed CRMC projectile ID.
        const G4ParticleDefinition* definition; ///< Geant4 particle definition.
    };

public:
    /// @brief Construct a table specification with the configured projectile and G4_AIR target lists.
    /// @param energyMin Lower kinetic energy per nucleon in Geant4 energy units.
    /// @param energyMax Upper kinetic energy per nucleon in Geant4 energy units.
    /// @param pointCount Number of logarithmic energy points; at least 2.
    /// @throws std::invalid_argument if the point count or energy range is invalid,
    ///         or if a configured projectile ID has no Geant4 particle definition.
    XSTableSpecification(double energyMin, double energyMax, int pointCount);

    /// @brief Return the projectile list, ordered by CRMC identifier.
    auto Projectiles() const -> const auto& { return fProjectiles; }
    /// @brief Return the target nuclide list, ordered by (Z, A).
    auto Targets() const -> const auto& { return fTargets; }
    /// @brief Return the number of energy points.
    auto PointCount() const -> int { return fPointCount; }
    /// @brief Return the number of projectiles.
    auto ProjectileCount() const -> int { return ssize(fProjectiles); }
    /// @brief Return the number of target nuclides.
    auto TargetCount() const -> int { return ssize(fTargets); }
    /// @brief Return the lower kinetic energy per nucleon.
    auto EnergyMin() const -> auto { return fEnergyMin; }
    /// @brief Return the upper kinetic energy per nucleon.
    auto EnergyMax() const -> auto { return fEnergyMax; }
    /// @brief Return the kinetic energy per nucleon of a grid point.
    /// @param index Zero-based grid index.
    auto Energy(int index) const -> double;

private:
    static auto ProjectileDefinitions() -> const std::array<const G4ParticleDefinition*, 12>&;
    static auto AirTargets() -> std::vector<MusAirSCRMC::Nuclide>;

private:
    std::vector<ProjectileEntry> fProjectiles;  ///< Table projectiles.
    std::vector<MusAirSCRMC::Nuclide> fTargets; ///< G4_AIR target nuclides.
    double fEnergyMin;                          ///< Lower kinetic energy per nucleon.
    double fEnergyMax;                          ///< Upper kinetic energy per nucleon.
    int fPointCount;                            ///< Number of energy points.
};

} // namespace MusAirSGenCRMCXSTable

#include "MusAirSGenCRMCXSTable/XSTableSpecification.inl"
