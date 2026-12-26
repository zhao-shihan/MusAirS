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
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSGenCRMCXSTable/SupportedModels.h++"
#include "MusAirSGenCRMCXSTable/XSTableGenerator.h++"
#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"

#include "Mustard/IO/PrettyLog.h++"

#include "fmt/format.h"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace MusAirSGenCRMCXSTable {

using QGSJETIIIConfiguration = MusAirSCRMC::QGSJETIII::Configuration;
using EPOSLHCRConfiguration = MusAirSCRMC::EPOSLHCR::Configuration;

auto SupportedModels::Generate(std::string_view model, std::filesystem::path output,
                               double energyMin, double energyMax, int pointCount) -> void {
    if (model == QGSJETIIIConfiguration::name) {
        XSTableSpecification<QGSJETIIIConfiguration> specification{energyMin, energyMax, pointCount};
        XSTableGenerator<QGSJETIIIConfiguration>{std::move(output), std::move(specification)}.Run();
        return;
    }
    if (model == EPOSLHCRConfiguration::name) {
        XSTableSpecification<EPOSLHCRConfiguration> specification{energyMin, energyMax, pointCount};
        XSTableGenerator<EPOSLHCRConfiguration>{std::move(output), std::move(specification)}.Run();
        return;
    }
    Mustard::Throw<std::invalid_argument>(fmt::format(
        "Unsupported CRMC model '{}'; supported models: '{}' and '{}'.",
        model, QGSJETIIIConfiguration::name, EPOSLHCRConfiguration::name));
}

} // namespace MusAirSGenCRMCXSTable
