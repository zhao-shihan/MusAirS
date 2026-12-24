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

#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/TableFormat.h++"

#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "mp1/mp1.hpp"

#include "muc/ctype"

#include "fmt/format.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace MusAirSCRMC {

InelasticCrossSectionTable::InelasticCrossSectionTable(const std::filesystem::path& file) :
    fModel{},
    fProjectiles{},
    fTargets{},
    fEnergyMin{},
    fEnergyMax{},
    fLogEnergyMin{},
    fLogEnergyStep{},
    fPointCount{},
    fValues{} {
    std::ifstream input{file};
    if (not input) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "Cannot open the inelastic cross-section table file '{}'.", file.string()));
    }
    const auto metadata{ReadMetadata(input)};
    fModel = *metadata.model;
    fProjectiles = *metadata.projectiles;
    fTargets = *metadata.targets;
    fEnergyMin = *metadata.energyMin;
    fEnergyMax = *metadata.energyMax;
    fPointCount = *metadata.points;
    fLogEnergyMin = std::log(fEnergyMin);
    fLogEnergyStep = (std::log(fEnergyMax) - fLogEnergyMin) / (fPointCount - 1);

    if (not mp1::available() or mp1::comm_world().rank() == 0) {
        const auto expected{ProjectileCount() * TargetCount() * fPointCount};
        auto values{ReadValues(input, expected)};
        fValues = Mustard::Parallel::ShmArray<double>{
            Mustard::Parallel::BcastTag{}, std::move(values)};
    } else {
        fValues = Mustard::Parallel::ShmArray<double>{
            Mustard::Parallel::BcastTag{}, Mustard::Parallel::NonRootTag{}};
    }
}

auto InelasticCrossSectionTable::ProjectileTabulated(int projectileID) const -> bool {
    return std::ranges::find(fProjectiles, projectileID) != fProjectiles.end();
}

auto InelasticCrossSectionTable::TargetTabulated(const Nuclide& target) const -> bool {
    return std::ranges::find(fTargets, target) != fTargets.end();
}

auto InelasticCrossSectionTable::CrossSection(
    int projectileID, const Nuclide& target, double energy) const -> double {
    energy = std::clamp(energy, fEnergyMin, fEnergyMax);
    const auto base{Offset(IndexOfProjectile(projectileID), IndexOfTarget(target))};
    if (energy == fEnergyMin) {
        return fValues[base];
    }
    if (energy == fEnergyMax) {
        return fValues[base + fPointCount - 1];
    }
    const auto position{(std::log(energy) - fLogEnergyMin) / fLogEnergyStep};
    const auto index{std::min(static_cast<int>(position), fPointCount - 2)};
    const auto fraction{position - index};
    const auto value0{std::log(fValues[base + index])};
    const auto value1{std::log(fValues[base + index + 1])};
    return std::exp((1. - fraction) * value0 + fraction * value1);
}

auto InelasticCrossSectionTable::IndexOfProjectile(int projectileID) const -> int {
    for (int i{}; i < ssize(fProjectiles); ++i) {
        if (fProjectiles[i] == projectileID) {
            return i;
        }
    }
    Mustard::Throw<std::runtime_error>(fmt::format(
        "The CRMC projectile {} is not in the cross-section table.", projectileID));
}

auto InelasticCrossSectionTable::IndexOfTarget(const Nuclide& target) const -> int {
    for (int i{}; i < ssize(fTargets); ++i) {
        if (fTargets[i] == target) {
            return i;
        }
    }
    Mustard::Throw<std::runtime_error>(fmt::format(
        "The CRMC target nuclide ({}, {}) is not in the cross-section table.", target.z, target.a));
}

auto InelasticCrossSectionTable::Offset(int projectileIndex, int targetIndex) const -> gsl::index {
    return (gsl::index{projectileIndex} * TargetCount() + targetIndex) * fPointCount;
}

auto InelasticCrossSectionTable::Trim(std::string_view text) -> std::string_view {
    while (not text.empty() and muc::isspace(text.front())) {
        text.remove_prefix(1);
    }
    while (not text.empty() and muc::isspace(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

auto InelasticCrossSectionTable::Split(std::string_view text, char delimiter) -> std::vector<std::string_view> {
    std::vector<std::string_view> fields;
    while (true) {
        const auto separator{text.find(delimiter)};
        fields.push_back(Trim(text.substr(0, separator)));
        if (separator == std::string_view::npos) {
            return fields;
        }
        text.remove_prefix(separator + 1);
    }
}

auto InelasticCrossSectionTable::ParseInt(std::string_view text) -> int {
    auto value{0};
    const auto [end, error]{std::from_chars(text.data(), text.data() + text.size(), value)};
    if (error != std::errc{} or end != text.data() + text.size()) {
        Mustard::Geant4X::Exception<FatalException>(
            fmt::format("Cannot parse the table integer value '{}'.", text));
    }
    return value;
}

auto InelasticCrossSectionTable::ParseDouble(std::string_view text) -> double {
    auto value{0.};
    const auto [end, error]{std::from_chars(text.data(), text.data() + text.size(), value)};
    if (error != std::errc{} or end != text.data() + text.size() or not std::isfinite(value)) {
        Mustard::Geant4X::Exception<FatalException>(
            fmt::format("Cannot parse the table floating-point value '{}'.", text));
    }
    return value;
}

auto InelasticCrossSectionTable::ReadMetadata(std::ifstream& input) -> Metadata {
    Metadata metadata;
    std::string line;
    auto foundHeader{false};
    while (std::getline(input, line)) {
        if (line == TableFormat::Header()) {
            foundHeader = true;
            break;
        }
        const auto equals{line.find('=')};
        if (equals == std::string::npos) {
            continue;
        }
        const auto key{Trim(std::string_view{line}.substr(1, equals - 1))};
        const auto value{Trim(std::string_view{line}.substr(equals + 1))};
        if (key == TableFormat::ModelKey()) {
            metadata.model = std::string{value};
        } else if (key == TableFormat::PointsKey()) {
            metadata.points = ParseInt(value);
        } else if (key == TableFormat::EnergyMinKey()) {
            metadata.energyMin = ParseDouble(value) * CLHEP::GeV;
        } else if (key == TableFormat::EnergyMaxKey()) {
            metadata.energyMax = ParseDouble(value) * CLHEP::GeV;
        } else if (key == TableFormat::ProjectilesKey()) {
            metadata.projectiles.emplace();
            for (auto&& field : Split(value, ',')) {
                metadata.projectiles->push_back(ParseInt(field));
            }
        } else if (key == TableFormat::TargetsKey()) {
            metadata.targets.emplace();
            for (auto&& field : Split(value, ',')) {
                const auto parts{Split(field, ':')};
                if (ssize(parts) != 2) {
                    Mustard::Geant4X::Exception<FatalException>(fmt::format(
                        "Malformed target nuclide entry '{}' in the table metadata.", field));
                }
                metadata.targets->emplace_back(ParseInt(parts[0]), ParseInt(parts[1]));
            }
        }
    }
    if (not foundHeader) {
        Mustard::Geant4X::Exception<FatalException>(
            "The inelastic cross-section table header line is missing.");
    }
    if (not metadata.model or metadata.model->empty() or
        not metadata.points or *metadata.points < 2 or
        not metadata.energyMin or *metadata.energyMin <= 0 or
        not metadata.energyMax or *metadata.energyMax <= *metadata.energyMin or
        not metadata.projectiles or metadata.projectiles->empty() or
        not metadata.targets or metadata.targets->empty()) {
        Mustard::Geant4X::Exception<FatalException>(
            "The inelastic cross-section table metadata is missing or invalid.");
    }
    return metadata;
}

auto InelasticCrossSectionTable::ReadValues(std::ifstream& input, int expected) -> std::vector<double> {
    std::vector<double> values;
    values.reserve(expected);
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        if (std::ranges::count(line, ',') != 4) {
            Mustard::Geant4X::Exception<FatalException>(
                "The inelastic cross-section table contains a malformed data row.");
        }
        const auto value{Trim(std::string_view{line}.substr(line.rfind(',') + 1))};
        values.push_back(ParseDouble(value) * CLHEP::millibarn);
    }
    if (ssize(values) != expected) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The inelastic cross-section table has {} data rows, expected {}.", ssize(values), expected));
    }
    return values;
}

} // namespace MusAirSCRMC
