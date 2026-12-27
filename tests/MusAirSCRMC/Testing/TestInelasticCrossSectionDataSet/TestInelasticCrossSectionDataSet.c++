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

#include "MusAirSCRMC/InelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSCRMC/TableFormat.h++"
#include "MusAirSCRMC/Testing/TestInelasticCrossSectionDataSet/TestInelasticCrossSectionDataSet.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4CrossSectionDataStore.hh"
#include "G4DynamicParticle.hh"
#include "G4Element.hh"
#include "G4Isotope.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4Proton.hh"
#include "G4ThreeVector.hh"
#include "G4VCrossSectionDataSet.hh"
#include "Randomize.hh"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>

namespace MusAirS::Testing {

namespace {
namespace TestInelasticCrossSectionDataSetSection {

auto IsClose(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

/// @brief Deterministic replacement for the Geant4 data sets wrapped by the CRMC data set.
class DummyCrossSection : public G4VCrossSectionDataSet {
public:
    DummyCrossSection() :
        G4VCrossSectionDataSet{"DummyCrossSection"} {}

    auto IsElementApplicable(const G4DynamicParticle*, int z, const G4Material* = nullptr) -> bool override {
        return z == 7;
    }

    auto IsIsoApplicable(const G4DynamicParticle*, int z, int, const G4Element* = nullptr, const G4Material* = nullptr) -> bool override {
        return z == 7;
    }

    auto GetElementCrossSection(const G4DynamicParticle*, int z, const G4Material* = nullptr) -> double override {
        return z == 7 ? 1000. * CLHEP::millibarn : 0.;
    }

    auto GetIsoCrossSection(const G4DynamicParticle*, int z, int a,
                            const G4Isotope* = nullptr, const G4Element* = nullptr, const G4Material* = nullptr) -> double override {
        if (z != 7) {
            return 0.;
        }
        return (a == 14 ? 900. : 1100.) * CLHEP::millibarn;
    }

    auto SelectIsotope(const G4Element* element, double, double) -> const G4Isotope* override {
        return element->GetIsotope(0);
    }
};

auto WriteTable(const std::filesystem::path& file) -> void {
    const auto n14{
        MusAirSCRMC::Nuclide{7, 14}
            .PDGID()
    };
    const auto n15{
        MusAirSCRMC::Nuclide{7, 15}
            .PDGID()
    };
    std::ofstream output{file, std::ios::trunc};
    output << MusAirSCRMC::TableFormat::Title() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::ModelKey() << " = TEST\n";
    output << "# " << MusAirSCRMC::TableFormat::CRMCVersionKey() << " = test\n";
    output << "# " << MusAirSCRMC::TableFormat::CRMCPatchVersionKey() << " = 5\n";
    output << "# " << MusAirSCRMC::TableFormat::PointsKey() << " = 4\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyMinKey() << " = 50\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyMaxKey() << " = 400\n";
    output << "# " << MusAirSCRMC::TableFormat::EnergyUnitKey() << " = "
           << MusAirSCRMC::TableFormat::EnergyUnit() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::CrossSectionUnitKey() << " = "
           << MusAirSCRMC::TableFormat::CrossSectionUnit() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey() << " = "
           << MusAirSCRMC::TableFormat::EnergyIsPerNucleon() << '\n';
    output << "# " << MusAirSCRMC::TableFormat::ProjectilesKey() << " = 2212\n";
    output << "# " << MusAirSCRMC::TableFormat::TargetsKey() << " = " << n14 << ',' << n15 << '\n';
    output << MusAirSCRMC::TableFormat::Header() << '\n';
    output << "2212," << n14 << ",50,100\n";
    output << "2212," << n14 << ",100,200\n";
    output << "2212," << n14 << ",200,400\n";
    output << "2212," << n14 << ",400,800\n";
    output << "2212," << n15 << ",50,200\n";
    output << "2212," << n15 << ",100,400\n";
    output << "2212," << n15 << ",200,800\n";
    output << "2212," << n15 << ",400,1600\n";
}

auto FindIsotope(const G4Element& element, int a) -> const G4Isotope* {
    const auto count{static_cast<int>(element.GetNumberOfIsotopes())};
    for (int i{}; i < count; ++i) {
        const auto isotope{element.GetIsotope(i)};
        if (isotope != nullptr and isotope->GetN() == a) {
            return isotope;
        }
    }
    return nullptr;
}

} // namespace TestInelasticCrossSectionDataSetSection
} // namespace

TestInelasticCrossSectionDataSet::TestInelasticCrossSectionDataSet() :
    Subprogram{"TestInelasticCrossSectionDataSet", "Test the CRMC inelastic cross-section data set around its transition range."} {}

auto TestInelasticCrossSectionDataSet::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    using namespace TestInelasticCrossSectionDataSetSection;
    using MusAirSCRMC::Projectile;
    using MusAirSCRMC::QGSJETIII::Configuration;

    const auto file{std::filesystem::temp_directory_path() /
                    fmt::format("musairs-test-inelastic-cross-section-dataset-{}.csv",
                                fmt::ptr(&env))};
    WriteTable(file);
    const MusAirSCRMC::InelasticCrossSectionTable table{file};
    std::filesystem::remove(file);

    const auto* proton{G4Proton::Proton()};
    const auto* nitrogen{G4NistManager::Instance()->FindOrBuildElement("N")};
    const auto* air{G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR")};
    if (proton == nullptr or nitrogen == nullptr or air == nullptr or
        nitrogen->GetNumberOfIsotopes() < 2) {
        Mustard::PrintLn("Cannot obtain Geant4 proton, nitrogen or air objects.");
        return EXIT_FAILURE;
    }
    const auto* n14{FindIsotope(*nitrogen, 14)};
    const auto* n15{FindIsotope(*nitrogen, 15)};
    if (n14 == nullptr or n15 == nullptr) {
        Mustard::PrintLn("The Geant4 nitrogen element does not contain N-14 and N-15.");
        return EXIT_FAILURE;
    }

    auto geant4Store{std::make_unique<G4CrossSectionDataStore>()};
    auto dummy{std::make_unique<DummyCrossSection>()};
    geant4Store->AddDataSet(dummy.get());
    MusAirSCRMC::InelasticCrossSectionDataSet<Configuration> dataSet{
        table, *proton, std::move(geant4Store), 100. * CLHEP::GeV, 300. * CLHEP::GeV};

    const G4ThreeVector direction{0., 0., -1.};
    const auto makeProjectile{[&](const G4ParticleDefinition* particle, double energy) {
        return G4DynamicParticle{particle, direction, energy};
    }};
    const auto proton50{makeProjectile(proton, 50. * CLHEP::GeV)};
    const auto proton175{makeProjectile(proton, 175. * CLHEP::GeV)};
    const auto proton200{makeProjectile(proton, 200. * CLHEP::GeV)};
    const auto proton350{makeProjectile(proton, 350. * CLHEP::GeV)};
    const auto proton500{makeProjectile(proton, 500. * CLHEP::GeV)};

    bool failed{};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    const auto n14Target{Projectile::TargetPDGID(7, 14)};
    const auto n15Target{Projectile::TargetPDGID(7, 15)};
    const auto crmcElement{[&](double energy) {
        const auto abundance{nitrogen->GetRelativeAbundanceVector()};
        const auto count{static_cast<int>(nitrogen->GetNumberOfIsotopes())};
        double crossSection{};
        for (int i{}; i < count; ++i) {
            const auto isotope{nitrogen->GetIsotope(i)};
            crossSection += abundance[i] * table.CrossSection(
                                               2212,
                                               Projectile::TargetPDGID(isotope->GetZ(), isotope->GetN()),
                                               energy);
        }
        return crossSection;
    }};

    // Below the lower edge the data set proxies the last Geant4 data set.
    check(dataSet.IsElementApplicable(&proton50, 7, air));
    check(IsClose(dataSet.GetElementCrossSection(&proton50, 7, air), 1000. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton50, 7, 14, n14, nitrogen, air), 900. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton50, 7, 15, n15, nitrogen, air), 1100. * CLHEP::millibarn, 1e-9));
    check(dataSet.SelectIsotope(nitrogen, 50. * CLHEP::GeV, std::log(50.)) == nitrogen->GetIsotope(0));

    // Inside the transition range the Geant4 and CRMC components are blended.
    check(dataSet.IsElementApplicable(&proton200, 7, air));
    check(dataSet.IsIsoApplicable(&proton200, 7, 14, nitrogen, air));
    check(IsClose(table.CrossSection(2212, n14Target, 200. * CLHEP::GeV), 400. * CLHEP::millibarn, 1e-9));
    check(IsClose(table.CrossSection(2212, n15Target, 200. * CLHEP::GeV), 800. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton200, 7, 14, n14, nitrogen, air),
                  650. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton200, 7, 15, n15, nitrogen, air),
                  950. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetElementCrossSection(&proton200, 7, air),
                  0.5 * (1000. * CLHEP::millibarn + crmcElement(200. * CLHEP::GeV)), 1e-9));
    check(dataSet.SelectIsotope(nitrogen, 200. * CLHEP::GeV, std::log(200.)) != nullptr);

    // Above the upper edge the data set uses the CRMC cross section only.
    check(not dataSet.IsElementApplicable(&proton350, 7, air));
    check(dataSet.IsIsoApplicable(&proton350, 7, 14, nitrogen, air));
    check(IsClose(table.CrossSection(2212, n14Target, 350. * CLHEP::GeV), 700. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton350, 7, 14, n14, nitrogen, air),
                  700. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton350, 7, 15, n15, nitrogen, air),
                  1400. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetElementCrossSection(&proton350, 7, air), crmcElement(350. * CLHEP::GeV), 1e-9));
    check(dataSet.SelectIsotope(nitrogen, 350. * CLHEP::GeV, std::log(350.)) != nullptr);

    // Applicability boundaries: table range, target coverage and projectile support.
    check(dataSet.IsIsoApplicable(&proton500, 7, 14, nitrogen, air) == false);
    check(not dataSet.IsElementApplicable(&proton500, 7, air));
    check(not dataSet.IsIsoApplicable(&proton200, 8, 16, nullptr, nullptr));

    // Changing the transition edges updates the blend and applicability.
    dataSet.TransitionMin(150. * CLHEP::GeV);
    dataSet.TransitionMax(250. * CLHEP::GeV);
    check(dataSet.IsElementApplicable(&proton175, 7, air));
    check(IsClose(table.CrossSection(2212, n14Target, 175. * CLHEP::GeV), 350. * CLHEP::millibarn, 1e-9));
    check(IsClose(dataSet.GetIsoCrossSection(&proton175, 7, 14, n14, nitrogen, air),
                  0.75 * 900. * CLHEP::millibarn + 0.25 * 350. * CLHEP::millibarn, 1e-9));

    if (failed) {
        Mustard::PrintLn("The CRMC inelastic cross-section data-set checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Inelastic cross-section data-set checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
