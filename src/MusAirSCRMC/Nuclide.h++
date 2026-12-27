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

namespace MusAirSCRMC {

/// @brief Nuclide identified by atomic number Z and mass number A.
///
/// A nuclide is an aggregate with public z and a members. The CRMC nuclear
/// identifier Z*10000+A*10 and the PDG ion identifier are available from the
/// corresponding accessors; FromCRMCID and FromPDGID decode those identifiers.
/// A PDG ion identifier is not the canonical PDG ID of a free proton or
/// neutron; those are hadron IDs handled by Projectile and CRMCService.
struct Nuclide {
    int z; ///< Atomic number.
    int a; ///< Mass number.

    friend constexpr auto operator==(const Nuclide&, const Nuclide&) -> bool = default;

    /// @brief Return the CRMC nuclear identifier Z*10000+A*10.
    constexpr auto CRMCID() const -> int { return z * fgZStride + a * fgAStride; }
    /// @brief Return the PDG ion identifier.
    constexpr auto PDGID() const -> int { return fgPDGIonBase + CRMCID(); }

    /// @brief Return the PDG ion identifier base.
    static constexpr auto PDGIonBase() -> int { return fgPDGIonBase; }
    /// @brief Decode a CRMC nuclear identifier.
    /// @param id CRMC nuclear identifier Z*10000+A*10.
    /// @return The decoded nuclide.
    static constexpr auto FromCRMCID(int id) -> Nuclide { return Nuclide{id / fgZStride, (id % fgZStride) / fgAStride}; }
    /// @brief Decode a PDG ion identifier.
    /// @param pdgID PDG ion identifier.
    /// @return The decoded nuclide.
    static constexpr auto FromPDGID(int pdgID) -> Nuclide { return FromCRMCID(pdgID - fgPDGIonBase); }

private:
    static constexpr int fgPDGIonBase{1'000'000'000}; ///< PDG ion identifier base.
    static constexpr int fgZStride{10'000};           ///< Z stride of the CRMC nuclear identifier.
    static constexpr int fgAStride{10};               ///< A stride of the CRMC nuclear identifier.
};

} // namespace MusAirSCRMC
