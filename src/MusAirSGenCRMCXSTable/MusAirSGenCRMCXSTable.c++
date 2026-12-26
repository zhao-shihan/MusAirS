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

#include "MusAirSGenCRMCXSTable/SupportedModels.h++"

#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <cstdlib>
#include <filesystem>
#include <string>

auto main(int argc, char* argv[]) -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    cli->add_argument("--output")
        .help("Output table file.")
        .required()
        .nargs(1);
    cli->add_argument("--points")
        .help("Number of logarithmically spaced energy points.")
        .default_value(SupportedModels::DefaultPointCount())
        .nargs(1)
        .scan<'i', int>();
    cli->add_argument("--model")
        .help("CRMC model.")
        .required()
        .nargs(1);
    cli->add_argument("--energy-min")
        .help("Lowest kinetic energy per nucleon in GeV.")
        .default_value(SupportedModels::DefaultEnergyMin() / CLHEP::GeV)
        .nargs(1)
        .scan<'g', double>();
    cli->add_argument("--energy-max")
        .help("Highest kinetic energy per nucleon in GeV.")
        .default_value(SupportedModels::DefaultEnergyMax() / CLHEP::GeV)
        .nargs(1)
        .scan<'g', double>();
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};

    MusAirSGenCRMCXSTable::SupportedModels::Generate(
        cli->get<std::string>("--model"),
        std::filesystem::path{cli->get<std::string>("--output")},
        cli->get<double>("--energy-min") * CLHEP::GeV,
        cli->get<double>("--energy-max") * CLHEP::GeV,
        cli->get<int>("--points"));
    return EXIT_SUCCESS;
}
