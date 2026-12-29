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
#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSCRMC/TableFormat.h++"
#include "MusAirSCRMC/Testing/TestProductionCrossSectionTables/TestProductionCrossSectionTables.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/MPIEnv.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace MusAirS::Testing {

namespace {
namespace TestProductionCrossSectionTablesSection {

auto Close(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::max(1., std::abs(expected));
}

auto ReadFirstLines(const std::filesystem::path& file, int count) -> std::vector<std::string> {
    std::ifstream input{file};
    std::vector<std::string> lines{};
    std::string line{};
    for (int i{}; i < count and std::getline(input, line); ++i) {
        lines.push_back(line);
    }
    return lines;
}

template<typename AConfiguration>
auto CheckProductionTable(const std::filesystem::path& file, bool& failed) -> void {
    using MusAirSCRMC::InelasticCrossSectionTable;
    using MusAirSCRMC::TableFormat;
    using Configuration = AConfiguration;

    const InelasticCrossSectionTable table{file};
    const auto headerLines{ReadFirstLines(file, 4)};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    const std::array<int, 10> targets{
        1000060120, 1000060130, 1000070140, 1000070150, 1000080160,
        1000080170, 1000080180, 1000180360, 1000180380, 1000180400};
    check(ssize(headerLines) == 4);
    if (ssize(headerLines) == 4) {
        check(headerLines[0] == TableFormat::Title());
        check(headerLines[1] == fmt::format("# {} = {}", TableFormat::ModelKey(), Configuration::name));
        check(headerLines[2] == fmt::format("# {} = {}", TableFormat::CRMCVersionKey(), MUSAIRS_CRMC_VERSION));
        check(headerLines[3] == fmt::format("# {} = {}", TableFormat::CRMCPatchVersionKey(), MUSAIRS_CRMC_PATCH_VERSION));
    }
    check(table.ModelName() == Configuration::name);
    check(table.PointCount() == Configuration::defaultPointCount);
    check(table.ProjectileCount() == ssize(Configuration::projectilesWithCRMCXS));
    check(table.TargetCount() == ssize(targets));
    check(Close(table.EnergyMin(), Configuration::defaultEnergyMin, 1e-12));
    check(Close(table.EnergyMax(), Configuration::defaultEnergyMax, 1e-12));
    for (auto&& targetID : targets) {
        check(table.TargetHasCRMCXS(targetID));
    }
    for (auto&& projectileID : Configuration::projectilesWithCRMCXS) {
        check(table.ProjectileHasCRMCXS(projectileID));
        for (auto&& targetID : targets) {
            const auto lowEnergyCrossSection{table.CrossSection(projectileID, targetID, table.EnergyMin())};
            const auto highEnergyCrossSection{table.CrossSection(projectileID, targetID, table.EnergyMax())};
            check(std::isfinite(lowEnergyCrossSection) and lowEnergyCrossSection > 0);
            check(std::isfinite(highEnergyCrossSection) and highEnergyCrossSection > 0);
        }
    }
}

} // namespace TestProductionCrossSectionTablesSection
} // namespace

TestProductionCrossSectionTables::TestProductionCrossSectionTables() :
    Subprogram{"TestProductionCrossSectionTables", "Check the generated EPOS.LHC-R and QGSJET-III cross-section tables."} {}

auto TestProductionCrossSectionTables::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::MPIEnv env{argc, argv, cli};
    using namespace TestProductionCrossSectionTablesSection;
    bool failed{};
    const auto dataDirectory{std::filesystem::path{MUSAIRS_TEST_BUILD_DATA_DIR} / "crmc"};
    CheckProductionTable<MusAirSCRMC::EPOSLHCR::Configuration>(
        dataDirectory / "epos-lhc-r-inelastic-xs.csv", failed);
    CheckProductionTable<MusAirSCRMC::QGSJETIII::Configuration>(
        dataDirectory / "qgsjet-iii-inelastic-xs.csv", failed);
    if (failed) {
        Mustard::PrintLn("The production cross-section table checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Production cross-section table checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
