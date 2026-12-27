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

#include "Mustard/Parallel/ShmArray.h++"

#include "gsl/gsl"

#include <algorithm>
#include <filesystem>
#include <iosfwd>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace MusAirSCRMC {

/// @brief Run-time loader and log-log interpolator for a CRMC inelastic cross-section table.
///
/// Loads a file written by `MusAirSGenCRMCXSTable`, converts the stored CRMC
/// units (GeV per nucleon and mb) to Geant4 units, and shares the values across
/// MPI processes through `Mustard::Parallel::ShmArray`. Between tabulated
/// energies the cross section is interpolated linearly in log energy and log
/// cross section; energies outside the tabulated range are clamped to its edges.
///
/// The metadata supplies the model name, energy grid, and canonical PDG
/// projectile and target IDs. Rows are read in the documented (projectile,
/// target, energy) order; the loader validates the fields it needs, the CSV
/// column count and the total row count.
class InelasticCrossSectionTable {
public:
    /// @brief Load a table file.
    /// @param file Path of the table file.
    explicit InelasticCrossSectionTable(const std::filesystem::path& file);

    /// @brief Return the model name recorded in the table metadata.
    auto ModelName() const -> const auto& { return fModel; }
    /// @brief Return whether a projectile has a CRMC cross-section table entry.
    /// @param projectileID Canonical PDG projectile identifier.
    auto ProjectileHasCRMCXS(int projectileID) const -> bool { return std::ranges::find(fProjectiles, projectileID) != fProjectiles.end(); }
    /// @brief Return whether a target has a CRMC cross-section table entry.
    /// @param targetID Canonical PDG target identifier.
    auto TargetHasCRMCXS(int targetID) const -> bool { return std::ranges::find(fTargets, targetID) != fTargets.end(); }
    /// @brief Return a cross section by log-log linear interpolation.
    ///
    /// Energies outside the tabulated range are clamped to its edges. The
    /// projectile and target must be tabulated.
    /// @param projectileID Canonical PDG projectile identifier.
    /// @param targetID Canonical PDG target identifier.
    /// @param energy Kinetic energy per nucleon in Geant4 energy units.
    /// @return Cross section in Geant4 area units.
    auto CrossSection(int projectileID, int targetID, double energy) const -> double;

    /// @brief Return the lower edge of the tabulated energy range.
    auto EnergyMin() const -> auto { return fEnergyMin; }
    /// @brief Return the upper edge of the tabulated energy range.
    auto EnergyMax() const -> auto { return fEnergyMax; }
    /// @brief Return the number of logarithmic energy points.
    auto PointCount() const -> int { return fPointCount; }
    /// @brief Return the number of tabulated projectiles.
    auto ProjectileCount() const -> int { return ssize(fProjectiles); }
    /// @brief Return the number of tabulated targets.
    auto TargetCount() const -> int { return ssize(fTargets); }

private:
    struct Metadata {
        std::optional<std::string> model;            ///< Model name.
        std::optional<int> points;                   ///< Number of energy points.
        std::optional<double> energyMin;             ///< Lower energy per nucleon in Geant4 units.
        std::optional<double> energyMax;             ///< Upper energy per nucleon in Geant4 units.
        std::optional<std::vector<int>> projectiles; ///< Canonical PDG projectile IDs.
        std::optional<std::vector<int>> targets;     ///< Canonical PDG target IDs.
    };

    auto IndexOfProjectile(int projectileID) const -> int;
    auto IndexOfTarget(int targetID) const -> int;
    auto Offset(int projectileIndex, int targetIndex) const -> gsl::index;

    static auto Trim(std::string_view text) -> std::string_view;
    static auto Split(std::string_view text, char delimiter) -> std::vector<std::string_view>;
    static auto ParseInt(std::string_view text) -> int;
    static auto ParseDouble(std::string_view text) -> double;
    static auto ReadMetadata(std::ifstream& input) -> Metadata;
    static auto ReadValues(std::ifstream& input, int expected) -> std::vector<double>;

private:
    std::string fModel;                          ///< Model name from the table metadata.
    std::vector<int> fProjectiles;               ///< Tabulated canonical PDG projectile IDs.
    std::vector<int> fTargets;                   ///< Tabulated canonical PDG target IDs.
    double fEnergyMin;                           ///< Lower tabulated energy per nucleon.
    double fEnergyMax;                           ///< Upper tabulated energy per nucleon.
    double fLogEnergyMin;                        ///< Natural logarithm of fEnergyMin.
    double fLogEnergyStep;                       ///< Logarithmic energy step between points.
    int fPointCount;                             ///< Number of energy points.
    Mustard::Parallel::ShmArray<double> fValues; ///< Cross sections in Geant4 area units.
};

} // namespace MusAirSCRMC
