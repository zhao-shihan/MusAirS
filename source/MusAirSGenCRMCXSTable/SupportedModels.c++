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

#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"

#include "MusAirSGenCRMCXSTable/SupportedModels.h++"
#include "MusAirSGenCRMCXSTable/XSTableGenerator.h++"
#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "fmt/format.h"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace MusAirSGenCRMCXSTable {

using EPOSLHCRConfiguration = MusAirSCRMC::EPOSLHCR::Configuration;

auto SupportedModels::DefaultName() -> std::string_view {
    return EPOSLHCRConfiguration::name;
}

auto SupportedModels::DefaultPointCount() -> int {
    return EPOSLHCRConfiguration::defaultPointCount;
}

auto SupportedModels::DefaultEnergyMin() -> double {
    return EPOSLHCRConfiguration::defaultEnergyMin;
}

auto SupportedModels::DefaultEnergyMax() -> double {
    return EPOSLHCRConfiguration::defaultEnergyMax;
}

auto SupportedModels::Generate(
    std::string_view model, std::filesystem::path output,
    double energyMin, double energyMax, int pointCount) -> void {
    if (model != EPOSLHCRConfiguration::name) {
        Mustard::Throw<std::invalid_argument>(fmt::format(
            "Unsupported CRMC model '{}'; supported models: '{}'.",
            model, EPOSLHCRConfiguration::name));
    }
    XSTableSpecification<EPOSLHCRConfiguration> specification{energyMin, energyMax, pointCount};
    XSTableGenerator<EPOSLHCRConfiguration>{std::move(output), std::move(specification)}.Run();
}

} // namespace MusAirSGenCRMCXSTable
