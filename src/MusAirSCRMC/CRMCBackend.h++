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

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace MusAirSCRMC {

/// @brief Model-independent CRMC runtime plumbing shared by model services.
///
/// The backend owns the CRMC library interface, environment path resolution,
/// run-start reseeding through ReseedHelper, cross-section calls and the
/// CRMC-to-Geant4 final-state conversion. A model service keeps its own
/// initialization options, supported projectile policy and public interface,
/// and delegates the shared operations to one CRMCBackend instance. The
/// backend must outlive all models using it.
class CRMCBackend {
public:
    /// @brief CRMC final-state particle.
    struct FinalState {
        int pdgID;                   ///< PDG ID.
        Mustard::VectorLor momentum; ///< Four-momentum in Geant4 units.
    };

    /// @brief Model-specific CRMC initialization options.
    struct Options {
        int model;                              ///< CRMC model code passed to CRMCinterface::init.
        double initializationEnergy;            ///< Initialization energy passed to crmc_init in Geant4 energy units.
        int hadronicEventCount;                 ///< crmc_set event count for hadronic event generation.
        int crossSectionEventCount;             ///< crmc_set event count for cross-section calculations.
        std::string_view modelName;             ///< Model name used in messages.
        std::string_view environmentScriptName; ///< Environment script named in input errors.
    };

public:
    /// @brief Construct the backend and initialize CRMC for the requested model.
    /// @param options Model-specific initialization options.
    /// @throws Mustard::Geant4X::Exception<FatalException> if an input path is invalid or CRMC cannot initialize.
    explicit CRMCBackend(Options options);
    ~CRMCBackend();

    /// @brief Check whether CRMC recognizes a projectile PDG ID.
    /// @param pdgID Projectile PDG ID.
    /// @return Whether CRMC accepts the projectile identifier.
    auto KnownProjectile(int pdgID) const -> bool;
    /// @brief Reseed the CRMC random number generators.
    /// @param seed Seed value; values are mapped into [1, 999999999] before reaching CRMC.
    auto Reseed(std::uint64_t seed) -> void;
    /// @brief Return the full CRMC inelastic cross section.
    /// @param momentumPerNucleon Projectile momentum per nucleon in Geant4 momentum units.
    /// @param projectileID CRMC projectile identifier: PDG ID for hadrons, or Z*10000+A*10 for nuclei.
    /// @param targetID CRMC target nucleus identifier Z*10000+A*10.
    /// @return Inelastic cross section in Geant4 area units.
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    /// @brief Generate one CRMC hadronic interaction.
    /// @param pzPerNucleon Projectile momentum per nucleon in the local frame, in Geant4 momentum units.
    /// @param projectileID CRMC projectile identifier: PDG ID for hadrons, or Z*10000+A*10 for nuclei.
    /// @param targetID CRMC target nucleus identifier Z*10000+A*10.
    /// @param out Output final-state particle buffer in Geant4 units; it is cleared first.
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    /// @brief CRMC state and operations hidden from the public header.
    class Impl;

private:
    std::unique_ptr<Impl> fImpl; ///< Private CRMC implementation.
};

} // namespace MusAirSCRMC
