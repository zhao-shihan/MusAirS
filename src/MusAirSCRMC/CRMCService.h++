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

#include "Mustard/Math/Vector.h++"

#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace MusAirSCRMC {

/// @brief Generic CRMC model runtime service.
///
/// A service owns CRMC's Fortran state for one configured model. The common
/// Geant4 physics constructor creates one service when a CRMC physics list is
/// selected, and the table generator creates one for its run; the service must
/// outlive all hadronic models using it. At most one service may own CRMC state
/// in a process. CRMC uses the environment's unified Mustard random engine.
/// CRMC's own output is suppressed while other output is kept; set the
/// environment variable `MUSAIRS_CRMC_VERBOSE=1` to show CRMC output.
///
/// All projectile and target identifiers in the public interface are canonical
/// PDG IDs: hadrons, including protons and neutrons, use signed PDG IDs, and
/// nuclei other than protons and neutrons use PDG ion IDs. Conversion to CRMC
/// identifiers happens only inside this class.
class CRMCService {
public:
    /// @brief CRMC final-state particle.
    struct FinalState {
        int pdgID;                   ///< PDG ID.
        Mustard::VectorLor momentum; ///< Four-momentum in Geant4 units.
    };

    /// @brief Model-specific CRMC service options.
    /// @note All referenced strings and spans must outlive the service; the
    ///       configuration's static storage satisfies this requirement.
    struct Options {
        int model;                                       ///< CRMC model code passed to CRMCinterface::init.
        double initializationEnergy;                     ///< Initialization energy passed to crmc_init in Geant4 energy units.
        int hadronicEventCount;                          ///< crmc_set event count for hadronic event generation.
        int crossSectionEventCount;                      ///< crmc_set event count for cross-section calculations.
        std::string_view modelName;                      ///< Model name used in messages; must outlive the service.
        std::string_view environmentScriptName;          ///< Environment script named in input errors; must outlive the service.
        std::span<const int> supportedHadronProjectiles; ///< Supported hadron PDG IDs (non-nuclear), including protons, neutrons and their antiparticles; the referenced storage must outlive the service.
        int maxSupportedNucleusMassNumber;               ///< Largest supported nucleus mass number; positive nuclei other than protons and neutrons up to this limit are supported.
    };

public:
    /// @brief Construct the service and initialize CRMC for the requested model.
    /// @param options Model-specific CRMC service options.
    /// @throws std::runtime_error if no Monte Carlo environment is available.
    /// @throws Mustard::Geant4X::Exception<FatalException> if an input path is invalid or CRMC cannot initialize.
    explicit CRMCService(Options options);
    ~CRMCService();

    /// @brief Check whether the service supports a projectile.
    /// @param pdgID Canonical PDG projectile identifier.
    /// @return Whether the projectile is a supported hadron or a supported positive nucleus.
    auto ProjectileSupported(int pdgID) const -> bool;
    /// @brief Check whether the service supports a target.
    /// @param pdgID Canonical PDG target identifier.
    /// @return Whether the target is a proton, a neutron, or a supported positive nucleus.
    auto TargetSupported(int pdgID) const -> bool;
    /// @brief Return the full CRMC inelastic cross section.
    ///
    /// This uses CRMC's full cross-section interface (`crmc_xsection`), which
    /// for nuclear targets performs the full eikonal/Glauber calculation.
    /// @param momentumPerNucleon Projectile momentum per nucleon in Geant4 momentum units.
    /// @param projectileID Canonical PDG projectile identifier; it must be supported by this service.
    /// @param targetID Canonical PDG target identifier: 2212 for a proton, 2112 for a neutron, or a PDG ion identifier; it must be supported by this service.
    /// @return Inelastic cross section in Geant4 area units.
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    /// @brief Return the fast CRMC inelastic cross section.
    ///
    /// This uses CRMC's parameterized fast cross section (`crmc_inelastic_xs`),
    /// the value used by the CRMC event generator itself. It is intended for
    /// supported projectiles without a pre-generated full cross-section table.
    /// It requires CRMC's default cross-section mode (`isigma=0`); enabling
    /// `isigma=2` makes CRMC calculate full nucleus-nucleus cross sections and
    /// replaces the fast value.
    /// @param momentumPerNucleon Projectile momentum per nucleon in Geant4 momentum units.
    /// @param projectileID Canonical PDG projectile identifier; it must be supported by this service.
    /// @param targetID Canonical PDG target identifier: 2212 for a proton, 2112 for a neutron, or a PDG ion identifier; it must be supported by this service.
    /// @return Inelastic cross section in Geant4 area units.
    auto InelasticCrossSectionFast(double momentumPerNucleon, int projectileID, int targetID) -> double;
    /// @brief Generate one CRMC hadronic interaction.
    /// @param pzPerNucleon Projectile momentum per nucleon in the local frame, in Geant4 momentum units.
    /// @param projectileID Canonical PDG projectile identifier; it must be supported by this service.
    /// @param targetID Canonical PDG target identifier: 2212 for a proton, 2112 for a neutron, or a PDG ion identifier; it must be supported by this service.
    /// @param out Output final-state particle buffer in Geant4 units; it is cleared first.
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    /// @brief CRMC state and operations hidden from the public header.
    class Impl;

private:
    std::unique_ptr<Impl> fImpl; ///< Private CRMC implementation.
};

} // namespace MusAirSCRMC
