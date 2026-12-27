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

#include <string_view>

namespace MusAirSCRMC {

/// @class TableFormat
/// @brief Constants of the inelastic cross-section table text format.
///
/// Metadata lines have the form `# key = value`; the first line after the
/// metadata is the CSV header. Projectile and target identifiers are canonical
/// PDG IDs. Rows are ordered by projectile, then target, then increasing energy
/// point.
class TableFormat : public Mustard::NonconstructibleBase {
public:
    /// @brief Return the table title line.
    static constexpr auto Title() -> std::string_view { return "# MusAirS CRMC inelastic cross-section table"; }
    /// @brief Return the CSV header line.
    static constexpr auto Header() -> std::string_view { return "projectile_id,target_id,energy,cross_section"; }

    static constexpr auto ModelKey() -> std::string_view { return "model"; }                              ///< Model name metadata key.
    static constexpr auto CRMCVersionKey() -> std::string_view { return "crmc_version"; }                 ///< CRMC version metadata key.
    static constexpr auto CRMCPatchVersionKey() -> std::string_view { return "crmc_patch_version"; }      ///< CRMC patch version metadata key.
    static constexpr auto PointsKey() -> std::string_view { return "points"; }                            ///< Point count metadata key.
    static constexpr auto EnergyMinKey() -> std::string_view { return "energy_min"; }                     ///< Lower energy metadata key.
    static constexpr auto EnergyMaxKey() -> std::string_view { return "energy_max"; }                     ///< Upper energy metadata key.
    static constexpr auto EnergyUnitKey() -> std::string_view { return "energy_unit"; }                   ///< Energy unit metadata key.
    static constexpr auto CrossSectionUnitKey() -> std::string_view { return "cross_section_unit"; }      ///< Cross-section unit metadata key.
    static constexpr auto EnergyIsPerNucleonKey() -> std::string_view { return "energy_is_per_nucleon"; } ///< Per-nucleon energy metadata key.
    static constexpr auto ProjectilesKey() -> std::string_view { return "projectiles"; }                  ///< Projectile list metadata key.
    static constexpr auto TargetsKey() -> std::string_view { return "targets"; }                          ///< Target list metadata key.

    static constexpr auto EnergyUnit() -> std::string_view { return "GeV"; }          ///< Stored energy unit.
    static constexpr auto CrossSectionUnit() -> std::string_view { return "mb"; }     ///< Stored cross-section unit.
    static constexpr auto EnergyIsPerNucleon() -> std::string_view { return "true"; } ///< Stored per-nucleon energy flag.
};

} // namespace MusAirSCRMC
