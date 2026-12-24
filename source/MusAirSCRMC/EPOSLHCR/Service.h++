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

#include "MusAirSCRMC/EPOSLHCR/Variant.h++"

#include "Mustard/Math/Vector.h++"

#include <memory>
#include <vector>

namespace MusAirSCRMC::EPOSLHCR {

/// @brief EPOS.LHC-R model service.
///
/// The service owns CRMC's Fortran state through a private implementation
/// object. The common Geant4 physics constructor creates one service when an
/// EPOS.LHC-R physics list is selected, and the table generator creates one for
/// its run; the service must outlive all EPOS.LHC-R hadronic models. At most
/// one service may own CRMC state in a process. At the first hadronic
/// interaction of each Geant4 run the service reseeds CRMC with a run-specific
/// seed.
class Service {
public:
    /// @brief EPOS.LHC-R final-state particle.
    struct FinalState {
        int pdgID;                   ///< PDG ID.
        Mustard::VectorLor momentum; ///< Four-momentum in Geant4 units.
    };

public:
    /// @brief Construct the service for an EPOS.LHC-R model variant.
    /// @param variant EPOS.LHC-R model variant.
    explicit Service(Variant variant);
    ~Service();

    /// @brief Check whether EPOS.LHC-R supports a projectile PDG ID.
    /// @param pdgID Projectile PDG ID.
    /// @return Whether the projectile is supported.
    auto ProjectileSupported(int pdgID) const -> bool;
    /// @brief Return the full EPOS.LHC-R inelastic cross section.
    ///
    /// This uses CRMC's full cross-section interface (`crmc_xsection`), which
    /// for nuclear targets performs the full EPOS eikonal/Glauber calculation.
    /// @param momentumPerNucleon Projectile momentum per nucleon in Geant4 momentum units.
    /// @param projectileID EPOS.LHC-R projectile identifier in the CRMC convention:
    /// PDG ID for a non-nuclear projectile, or Z*10000+A*10 for a nuclear projectile.
    /// @param targetID CRMC target nucleus identifier Z*10000+A*10.
    /// @return Inelastic cross section in Geant4 area units.
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    /// @brief Generate one EPOS.LHC-R hadronic interaction.
    /// @param pzPerNucleon Projectile momentum per nucleon in the local frame, in Geant4 momentum units.
    /// @param projectileID EPOS.LHC-R projectile identifier in the CRMC convention:
    /// PDG ID for a non-nuclear projectile, or Z*10000+A*10 for a nuclear projectile.
    /// @param targetID CRMC target nucleus identifier Z*10000+A*10.
    /// @param out Output final-state particle buffer in Geant4 units; it is cleared first.
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    /// @brief CRMC state and operations hidden from the public header.
    class Impl;
    std::unique_ptr<Impl> fImpl; ///< Private CRMC implementation.
};

} // namespace MusAirSCRMC::EPOSLHCR
