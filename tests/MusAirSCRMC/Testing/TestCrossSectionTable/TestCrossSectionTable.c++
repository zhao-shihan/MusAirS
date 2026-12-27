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
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/TableFormat.h++"
#include "MusAirSCRMC/Testing/TestCrossSectionTable/TestCrossSectionTable.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/MPIEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "mp1/mp1.hpp"

#include "fmt/format.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace MusAirS::Testing {

namespace {
namespace TestCrossSectionTableSection {

auto IsClose(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

auto WriteTable(const std::filesystem::path& file) -> void {
    const auto nitrogenTarget{
        MusAirSCRMC::Nuclide{7, 14}
            .PDGID()
    };
    std::ofstream output{file, std::ios::trunc};
    output << MusAirSCRMC::TableFormat::Title() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::ModelKey() << " = TEST\n";
    output << "# " << MusAirSCRMC::TableFormat::CRMCVersionKey() << " = test\n";
    output << "# " << MusAirSCRMC::TableFormat::PointsKey() << " = 3\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyMinKey() << " = 1\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyMaxKey() << " = 10000\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyUnitKey() << " = "
           << MusAirSCRMC::TableFormat::EnergyUnit() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::CrossSectionUnitKey() << " = "
           << MusAirSCRMC::TableFormat::CrossSectionUnit() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey() << " = "
           << MusAirSCRMC::TableFormat::EnergyIsPerNucleon() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::ProjectilesKey() << " = -211,2212\n";
    output << "# " << MusAirSCRMC::TableFormat::TargetsKey() << " = 2212," << nitrogenTarget << '\n';
    output << MusAirSCRMC::TableFormat::Header() << '\n';
    output << "-211,2212,1,100\n-211,2212,100,1000\n-211,2212,10000,10000\n";
    output << "-211," << nitrogenTarget << ",1,200\n-211," << nitrogenTarget << ",100,2000\n-211," << nitrogenTarget << ",10000,20000\n";
    output << "2212,2212,1,300\n2212,2212,100,3000\n2212,2212,10000,30000\n";
    output << "2212," << nitrogenTarget << ",1,400\n2212," << nitrogenTarget << ",100,4000\n2212," << nitrogenTarget << ",10000,40000\n";
}

} // namespace TestCrossSectionTableSection
} // namespace

TestCrossSectionTable::TestCrossSectionTable() :
    Subprogram{"TestCrossSectionTable", "Test the runtime cross-section table loader and interpolation."} {}

auto TestCrossSectionTable::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::MPIEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    using MusAirSCRMC::Nuclide;
    using TestCrossSectionTableSection::IsClose;
    using TestCrossSectionTableSection::WriteTable;

    const auto file{std::filesystem::temp_directory_path() /
                    fmt::format("musairs-test-cross-section-table-{}.csv", mp1::comm_world().size())};
    if (mp1::comm_world().rank() == 0) {
        WriteTable(file);
    }
    mp1::barrier(mp1::comm_world());

    const MusAirSCRMC::InelasticCrossSectionTable table{file};
    constexpr auto protonTarget{2212};
    const auto nitrogenTarget{
        Nuclide{7, 14}
            .PDGID()
    };
    bool failed{};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    const auto mb{CLHEP::millibarn};
    check(table.ModelName() == "TEST");
    check(table.ProjectileCount() == 2);
    check(table.TargetCount() == 2);
    check(table.PointCount() == 3);
    check(not table.ProjectileHasCRMCXS(0));
    check(table.ProjectileHasCRMCXS(-211));
    check(table.ProjectileHasCRMCXS(2212));
    check(not table.TargetHasCRMCXS(Nuclide{1, 2}.PDGID()));
    check(not table.TargetHasCRMCXS(Nuclide{1, 1}.PDGID()));
    check(table.TargetHasCRMCXS(protonTarget));
    check(table.TargetHasCRMCXS(nitrogenTarget));
    check(IsClose(table.EnergyMin(), 1_GeV, 1e-12));
    check(IsClose(table.EnergyMax(), 10000_GeV, 1e-12));
    check(IsClose(table.CrossSection(-211, protonTarget, 1_GeV), 100. * mb, 1e-12));
    check(IsClose(table.CrossSection(2212, nitrogenTarget, 100_GeV), 4000. * mb, 1e-12));
    check(IsClose(table.CrossSection(-211, protonTarget, 10_GeV),
                  std::sqrt(100. * 1000.) * mb, 1e-12));
    check(IsClose(table.CrossSection(2212, nitrogenTarget, 1000. * CLHEP::GeV),
                  std::sqrt(4000. * 40000.) * mb, 1e-12));
    check(IsClose(table.CrossSection(-211, protonTarget, 0.1_GeV), 100. * mb, 1e-12));
    check(IsClose(table.CrossSection(2212, nitrogenTarget, 1e6_GeV), 40000. * mb, 1e-12));

    mp1::barrier(mp1::comm_world());
    if (mp1::comm_world().rank() == 0) {
        std::filesystem::remove(file);
    }
    if (failed) {
        Mustard::PrintLn("The runtime inelastic cross-section table checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Inelastic cross-section table checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
