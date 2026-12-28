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
#include "MusAirSCRMC/TableFormat.h++"
#include "MusAirSCRMC/Testing/TestXSTableWriter/TestXSTableWriter.h++"
#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"
#include "MusAirSGenCRMCXSTable/XSTableWriter.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/IO/CreateTemporaryFile.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VUserDetectorConstruction.hh"

#include "gsl/gsl"

#include "fmt/format.h"
#include "fmt/ranges.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace MusAirS::Testing {

namespace {
namespace TestXSTableWriterSection {

/// @brief Dummy detector with an empty world required to initialize the Geant4 run manager.
class DummyDetectorConstruction : public G4VUserDetectorConstruction {
public:
    auto Construct() -> G4VPhysicalVolume* override;
};

auto DummyDetectorConstruction::Construct() -> G4VPhysicalVolume* {
    const auto solid{new G4Box("world", 1. * m, 1. * m, 1. * m)};
    const auto logical{new G4LogicalVolume(solid, G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic"), "world")};
    return new G4PVPlacement{nullptr, {}, logical, "world", nullptr, false, 0};
}

auto InitializeGeant4() -> std::unique_ptr<G4RunManager> {
    auto runManager{std::make_unique<G4RunManager>()};
    runManager->SetUserInitialization(new DummyDetectorConstruction);
    runManager->SetUserInitialization(new FTFP_BERT);
    runManager->Initialize();
    return runManager;
}

auto Close(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

auto ReadLines(const std::filesystem::path& file) -> std::vector<std::string> {
    std::ifstream input{file};
    std::vector<std::string> lines{};
    std::string line{};
    while (std::getline(input, line)) {
        lines.push_back(std::move(line));
    }
    if (not input.eof()) {
        Mustard::Throw<std::runtime_error>("Cannot read the written cross-section table file.");
    }
    return lines;
}

template<typename AFunction>
auto ThrowsContaining(AFunction&& function, std::string_view expected) -> bool {
    try {
        std::forward<AFunction>(function)();
    } catch (const std::exception& error) {
        return std::string_view{error.what()}.find(expected) != std::string_view::npos;
    }
    return false;
}

} // namespace TestXSTableWriterSection
} // namespace

TestXSTableWriter::TestXSTableWriter() :
    Subprogram{"TestXSTableWriter", "Test the cross-section table writer and runtime loader round trip."} {}

auto TestXSTableWriter::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    using MusAirSCRMC::TableFormat;
    using MusAirSCRMC::EPOSLHCR::Configuration;
    using MusAirSGenCRMCXSTable::XSTableSpecification;
    using MusAirSGenCRMCXSTable::XSTableWriter;
    using TestXSTableWriterSection::Close;
    using TestXSTableWriterSection::InitializeGeant4;
    using TestXSTableWriterSection::ReadLines;
    using TestXSTableWriterSection::ThrowsContaining;

    const auto runManager{InitializeGeant4()};
    const auto file{Mustard::CreateTemporaryFile("musairs-xstable-writer", ".csv")};
    const auto removeTableFile{gsl::finally([&] {
        std::error_code muteRemoveError;
        std::filesystem::remove(file, muteRemoveError);
    })};
    const XSTableSpecification<Configuration> specification{50_GeV, 1_PeV, 3};
    const auto expectedCount{specification.ProjectileCount() *
                             specification.TargetCount() *
                             specification.PointCount()};
    std::vector<double> values;
    values.reserve(expectedCount);
    for (int i{}; i < expectedCount; ++i) {
        values.push_back((i + 1) * CLHEP::millibarn);
    }
    XSTableWriter<Configuration>{file, specification}.Write(values);

    const auto rawLines{ReadLines(file)};
    const MusAirSCRMC::InelasticCrossSectionTable table{file};
    bool failed{};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    std::vector<int> projectileIDs{};
    for (auto&& projectile : std::as_const(specification.Projectiles())) {
        projectileIDs.push_back(projectile.id);
    }
    const auto expectedLineCount{expectedCount + 13};
    check(ssize(rawLines) == expectedLineCount);
    if (ssize(rawLines) == expectedLineCount) {
        check(rawLines[0] == TableFormat::Title());
        check(rawLines[1] == fmt::format("# {} = {}", TableFormat::ModelKey(), Configuration::name));
        check(rawLines[2] == fmt::format("# {} = {}", TableFormat::CRMCVersionKey(), MUSAIRS_CRMC_VERSION));
        check(rawLines[3] == fmt::format("# {} = {}", TableFormat::CRMCPatchVersionKey(), MUSAIRS_CRMC_PATCH_VERSION));
        check(rawLines[4] == fmt::format("# {} = {}", TableFormat::PointsKey(), specification.PointCount()));
        check(rawLines[5] == fmt::format("# {} = {:.17g}", TableFormat::EnergyMinKey(), specification.EnergyMin() / CLHEP::GeV));
        check(rawLines[6] == fmt::format("# {} = {:.17g}", TableFormat::EnergyMaxKey(), specification.EnergyMax() / CLHEP::GeV));
        check(rawLines[7] == fmt::format("# {} = {}", TableFormat::EnergyUnitKey(), TableFormat::EnergyUnit()));
        check(rawLines[8] == fmt::format("# {} = {}", TableFormat::CrossSectionUnitKey(), TableFormat::CrossSectionUnit()));
        check(rawLines[9] == fmt::format("# {} = {}", TableFormat::EnergyIsPerNucleonKey(), TableFormat::EnergyIsPerNucleon()));
        check(rawLines[10] == fmt::format("# {} = {}", TableFormat::ProjectilesKey(), fmt::join(projectileIDs, ",")));
        check(rawLines[11] == fmt::format("# {} = {}", TableFormat::TargetsKey(), fmt::join(specification.Targets(), ",")));
        check(rawLines[12] == TableFormat::Header());
    }
    check(table.ModelName() == std::string_view{Configuration::name});
    check(table.PointCount() == specification.PointCount());
    check(table.ProjectileCount() == specification.ProjectileCount());
    check(table.TargetCount() == specification.TargetCount());
    check(Close(table.EnergyMin(), specification.EnergyMin(), 1e-12));
    check(Close(table.EnergyMax(), specification.EnergyMax(), 1e-12));
    for (auto&& target : specification.Targets()) {
        check(table.TargetHasCRMCXS(target));
    }
    int row{};
    int rawRow{};
    for (auto&& projectile : specification.Projectiles()) {
        check(table.ProjectileHasCRMCXS(projectile.id));
        for (auto&& target : specification.Targets()) {
            for (int point{}; point < specification.PointCount(); ++point) {
                if (ssize(rawLines) == expectedLineCount) {
                    std::istringstream fields{rawLines[rawRow + 13]};
                    std::string projectileField{};
                    std::string targetField{};
                    std::string energyField{};
                    std::string crossSectionField{};
                    std::getline(fields, projectileField, ',');
                    std::getline(fields, targetField, ',');
                    std::getline(fields, energyField, ',');
                    std::getline(fields, crossSectionField, ',');
                    check(projectileField == std::to_string(projectile.id));
                    check(targetField == std::to_string(target));
                    check(Close(std::stod(energyField), specification.Energy(point) / CLHEP::GeV, 1e-10));
                    check(Close(std::stod(crossSectionField), values[row] / CLHEP::millibarn, 1e-12));
                }
                ++rawRow;
                const auto actual{table.CrossSection(projectile.id, target, specification.Energy(point))};
                check(Close(actual, values[row++], 1e-12));
            }
        }
    }

    // Invalid input is rejected before the output is replaced.
    auto shortValues{values};
    shortValues.pop_back();
    check(ThrowsContaining([&] {
        XSTableWriter<Configuration>{file, specification}.Write(shortValues);
    },
                           "expected"));
    check(ReadLines(file) == rawLines);
    auto invalidValues{values};
    invalidValues.front() = 0.;
    check(ThrowsContaining([&] {
        XSTableWriter<Configuration>{file, specification}.Write(invalidValues);
    },
                           "value 0 is invalid"));
    check(ReadLines(file) == rawLines);

    if (failed) {
        Mustard::PrintLn("The cross-section table writer checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Cross-section table writer checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
