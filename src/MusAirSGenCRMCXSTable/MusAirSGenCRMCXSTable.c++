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
#include "MusAirSGenCRMCXSTable/XSTableGenerator.h++"
#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"

#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "fmt/format.h"

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

auto main(int argc, char* argv[]) -> int {
    using namespace MusAirSGenCRMCXSTable;
    using QGSJETIIIConfiguration = MusAirSCRMC::QGSJETIII::Configuration;
    using EPOSLHCRConfiguration = MusAirSCRMC::EPOSLHCR::Configuration;

    // Both supported models share the same table defaults.
    Mustard::CLI::MonteCarloCLI<> cli;
    cli->add_argument("--output")
        .help("Output table file.")
        .required()
        .nargs(1);
    cli->add_argument("--points")
        .help("Number of logarithmically spaced energy points.")
        .default_value(QGSJETIIIConfiguration::defaultPointCount)
        .nargs(1)
        .scan<'i', int>();
    cli->add_argument("--model")
        .help("CRMC model.")
        .required()
        .nargs(1);
    cli->add_argument("--energy-min")
        .help("Lowest kinetic energy per nucleon in GeV.")
        .default_value(QGSJETIIIConfiguration::defaultEnergyMin / CLHEP::GeV)
        .nargs(1)
        .scan<'g', double>();
    cli->add_argument("--energy-max")
        .help("Highest kinetic energy per nucleon in GeV.")
        .default_value(QGSJETIIIConfiguration::defaultEnergyMax / CLHEP::GeV)
        .nargs(1)
        .scan<'g', double>();
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};

    const auto model{cli->get<std::string>("--model")};
    const auto output{std::filesystem::path{cli->get<std::string>("--output")}};
    const auto energyMin{cli->get<double>("--energy-min") * CLHEP::GeV};
    const auto energyMax{cli->get<double>("--energy-max") * CLHEP::GeV};
    const auto pointCount{cli->get<int>("--points")};
    if (model == QGSJETIIIConfiguration::name) {
        XSTableSpecification<QGSJETIIIConfiguration> specification{energyMin, energyMax, pointCount};
        XSTableGenerator<QGSJETIIIConfiguration>{output, std::move(specification)}.Run();
    } else if (model == EPOSLHCRConfiguration::name) {
        XSTableSpecification<EPOSLHCRConfiguration> specification{energyMin, energyMax, pointCount};
        XSTableGenerator<EPOSLHCRConfiguration>{output, std::move(specification)}.Run();
    } else {
        Mustard::Throw<std::invalid_argument>(fmt::format(
            "Unsupported CRMC model '{}'; supported models: '{}' and '{}'.",
            model, QGSJETIIIConfiguration::name, EPOSLHCRConfiguration::name));
    }
    return EXIT_SUCCESS;
}
