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

#include "Mustard/Env/ObjectRegistry/PassiveSingleton.h++"
#include "Mustard/Math/Vector.h++"

#include <cstdint>
#include <memory>
#include <vector>

namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR {

/// @brief EPOS.LHC-R model variants.
enum struct EPOSLHCRVariant {
    Full,                   ///< Full EPOS.LHC-R with hadronic rescattering.
    NoHadronicRescattering, ///< EPOS.LHC-R without hadronic rescattering.
};

/// @brief Process-wide service for the EPOS.LHC-R model.
///
/// The service owns CRMC's Fortran state through a private implementation
/// object. It is constructed by the CRMC G4 physics constructor only when an
/// EPOS.LHC-R physics list is selected, and it must outlive all EPOS.LHC-R
/// hadronic models. It registers its run-reseed callback with ReseedHook and
/// clears the callback on destruction.
class EPOSLHCRService : public Mustard::Env::PassiveSingleton<EPOSLHCRService> {
public:
    /// @brief EPOS.LHC-R final-state particle.
    struct FinalState {
        int pdgID;                   ///< PDG ID.
        Mustard::VectorLor momentum; ///< Four-momentum in GeV.
    };

public:
    /// @brief Construct the service for an EPOS.LHC-R model variant.
    /// @param variant EPOS.LHC-R model variant.
    explicit EPOSLHCRService(EPOSLHCRVariant variant);
    ~EPOSLHCRService();

    /// @brief Return the configured EPOS.LHC-R model variant.
    /// @return The model variant.
    auto Variant() const -> EPOSLHCRVariant;
    /// @brief Check whether EPOS.LHC-R supports a projectile PDG ID.
    /// @param pdgID Projectile PDG ID.
    /// @return Whether the projectile is supported.
    auto ProjectileSupported(int pdgID) const -> bool;
    /// @brief Reseed the EPOS.LHC-R random-number state.
    /// @param seed EPOS.LHC-R seed in [1, 999999999].
    auto Reseed(std::uint32_t seed) -> void;
    /// @brief Reseed the EPOS.LHC-R random-number state for a new run using the
    /// process-wide random engine.
    auto ReseedForRun() -> void;
    /// @brief Generate one EPOS.LHC-R hadronic interaction.
    /// @param pzPerNucleon Projectile momentum per nucleon in the local frame, in GeV/c.
    /// @param projectileID EPOS.LHC-R projectile identifier in the CRMC convention:
    /// PDG ID for a non-nuclear projectile, or
    /// Z*10000+A*10 for a nuclear projectile.
    /// @param targetID CRMC target nucleus identifier Z*10000+A*10.
    /// @param out Output final-state particle buffer; it is cleared first.
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    class Impl;
    std::unique_ptr<Impl> fImpl;
};

} // namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR
