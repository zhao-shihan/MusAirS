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

#include "MusAirSCRMC/QGSJETIII/Configuration.h++"

#include "Mustard/Utility/ClassSemanticHelper.h++"

#include <filesystem>
#include <string_view>

namespace MusAirSGenCRMCXSTable {

/// @brief Registry of CRMC models supported by the offline table generator.
///
/// The generic table generator is model-parameterized through each model's
/// configuration. This class is the single model-specific dispatch point:
/// adding a model means adding its configuration and runtime data to the
/// library and a branch to Generate().
class SupportedModels : public Mustard::NonconstructibleBase {
public:
    /// @brief Return the default number of energy points.
    static auto DefaultPointCount() -> int { return MusAirSCRMC::QGSJETIII::Configuration::defaultPointCount; }
    /// @brief Return the default lower energy per nucleon.
    static auto DefaultEnergyMin() -> double { return MusAirSCRMC::QGSJETIII::Configuration::defaultEnergyMin; }
    /// @brief Return the default upper energy per nucleon.
    static auto DefaultEnergyMax() -> double { return MusAirSCRMC::QGSJETIII::Configuration::defaultEnergyMax; }
    /// @brief Generate the table for a supported model.
    /// @param model CRMC model name.
    /// @param output Output table file path.
    /// @param energyMin Lower kinetic energy per nucleon in Geant4 energy units.
    /// @param energyMax Upper kinetic energy per nucleon in Geant4 energy units.
    /// @param pointCount Number of logarithmic energy points.
    /// @throws std::invalid_argument if the model is not supported or the specification is invalid.
    static auto Generate(std::string_view model, std::filesystem::path output,
                         double energyMin, double energyMax, int pointCount) -> void;
};

} // namespace MusAirSGenCRMCXSTable
