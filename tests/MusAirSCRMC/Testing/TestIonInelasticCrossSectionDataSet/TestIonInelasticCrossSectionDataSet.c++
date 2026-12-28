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

#include "MusAirSCRMC/CRMCService.h++"
#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/IonInelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"
#include "MusAirSCRMC/TableFormat.h++"
#include "MusAirSCRMC/Testing/TestIonInelasticCrossSectionDataSet/TestIonInelasticCrossSectionDataSet.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/IO/CreateTemporaryFile.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Box.hh"
#include "G4CrossSectionDataStore.hh"
#include "G4DynamicParticle.hh"
#include "G4Element.hh"
#include "G4Isotope.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4Proton.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4VCrossSectionDataSet.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VUserDetectorConstruction.hh"

#include "gsl/gsl"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace MusAirS::Testing {

namespace {
namespace TestIonInelasticCrossSectionDataSetSection {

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

/// @brief Deterministic replacement for the Geant4 data sets wrapped by the ion data set.
class DummyCrossSection : public G4VCrossSectionDataSet {
public:
    DummyCrossSection() :
        G4VCrossSectionDataSet{"DummyIonCrossSection"} {}

    auto IsElementApplicable(const G4DynamicParticle*, int z, const G4Material* = nullptr) -> bool override {
        return z == 7 or z == 8;
    }

    auto IsIsoApplicable(const G4DynamicParticle*, int z, int, const G4Element* = nullptr, const G4Material* = nullptr) -> bool override {
        return z == 7 or z == 8;
    }

    auto GetElementCrossSection(const G4DynamicParticle*, int z, const G4Material* = nullptr) -> double override {
        return z == 7 ? 1000. * CLHEP::millibarn : z == 8 ? 800. * CLHEP::millibarn :
                                                            0.;
    }

    auto GetIsoCrossSection(const G4DynamicParticle*, int z, int a,
                            const G4Isotope* = nullptr, const G4Element* = nullptr, const G4Material* = nullptr) -> double override {
        if (z == 7) {
            return (a == 14 ? 900. : 1100.) * CLHEP::millibarn;
        }
        return z == 8 ? 800. * CLHEP::millibarn : 0.;
    }

    auto SelectIsotope(const G4Element* element, double, double) -> const G4Isotope* override {
        return element->GetIsotope(0);
    }
};

auto Close(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::max(1., std::abs(expected));
}

auto FindIsotope(const G4Element& element, int a) -> const G4Isotope* {
    const auto count{ssize(*element.GetIsotopeVector())};
    for (int i{}; i < count; ++i) {
        const auto isotope{element.GetIsotope(i)};
        if (isotope != nullptr and isotope->GetN() == a) {
            return isotope;
        }
    }
    return nullptr;
}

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
    if (not output) {
        Mustard::Throw<std::runtime_error>("Cannot write the temporary test cross-section table.");
    }
    output << MusAirSCRMC::TableFormat::Title() << '\n';
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::ModelKey(), MusAirSCRMC::QGSJETIII::Configuration::name);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CRMCVersionKey(), MUSAIRS_CRMC_VERSION);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CRMCPatchVersionKey(), MUSAIRS_CRMC_PATCH_VERSION);
    output << fmt::format("# {} = 3\n", MusAirSCRMC::TableFormat::PointsKey());
    output << fmt::format("# {} = {:.17g}\n", MusAirSCRMC::TableFormat::EnergyMinKey(), 50.);
    output << fmt::format("# {} = {:.17g}\n", MusAirSCRMC::TableFormat::EnergyMaxKey(), 1.e6);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::EnergyUnitKey(), MusAirSCRMC::TableFormat::EnergyUnit());
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CrossSectionUnitKey(), MusAirSCRMC::TableFormat::CrossSectionUnit());
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey(), MusAirSCRMC::TableFormat::EnergyIsPerNucleon());
    output << fmt::format("# {} = 2212\n", MusAirSCRMC::TableFormat::ProjectilesKey());
    output << fmt::format("# {} = {},{}\n", MusAirSCRMC::TableFormat::TargetsKey(), n14, n15);
    output << MusAirSCRMC::TableFormat::Header() << '\n';
    const std::array<double, 3> energies{50., std::sqrt(50. * 1.e6), 1.e6};
    for (int i{}; i < 3; ++i) {
        output << fmt::format("2212,{},{:.12g},{:.17g}\n", n14, energies[i], 100.);
    }
    for (int i{}; i < 3; ++i) {
        output << fmt::format("2212,{},{:.12g},{:.17g}\n", n15, energies[i], 200.);
    }
    if (not output) {
        Mustard::Throw<std::runtime_error>("Cannot write the temporary test cross-section table.");
    }
}

} // namespace TestIonInelasticCrossSectionDataSetSection
} // namespace

TestIonInelasticCrossSectionDataSet::TestIonInelasticCrossSectionDataSet() :
    Subprogram{"TestIonInelasticCrossSectionDataSet", "Test the dynamic ion inelastic cross-section data set around its transition range."} {}

auto TestIonInelasticCrossSectionDataSet::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    using MusAirSCRMC::InelasticCrossSectionTable;
    using MusAirSCRMC::IonInelasticCrossSectionDataSet;
    using MusAirSCRMC::Nuclide;
    using MusAirSCRMC::Projectile;
    using MusAirSCRMC::QGSJETIII::Configuration;
    using TestIonInelasticCrossSectionDataSetSection::Close;
    using TestIonInelasticCrossSectionDataSetSection::DummyCrossSection;
    using TestIonInelasticCrossSectionDataSetSection::FindIsotope;
    using TestIonInelasticCrossSectionDataSetSection::InitializeGeant4;
    using TestIonInelasticCrossSectionDataSetSection::WriteTable;

    const auto runManager{InitializeGeant4()};
    const auto file{Mustard::CreateTemporaryFile("musairs-ion-xstable", ".csv")};
    const auto removeTableFile{gsl::finally([&] {
        std::error_code muteRemoveError;
        std::filesystem::remove(file, muteRemoveError);
    })};
    WriteTable(file);
    const InelasticCrossSectionTable table{file};
    MusAirSCRMC::CRMCService service{Configuration::ServiceOptions()};

    const auto nitrogen{G4NistManager::Instance()->FindOrBuildElement("N")};
    const auto oxygen{G4NistManager::Instance()->FindOrBuildElement("O")};
    const auto air{G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR")};
    if (nitrogen == nullptr or oxygen == nullptr or air == nullptr) {
        Mustard::PrintLn("Cannot obtain Geant4 nitrogen, oxygen or air objects.");
        return EXIT_FAILURE;
    }
    const auto n14{FindIsotope(*nitrogen, 14)};
    const auto n15{FindIsotope(*nitrogen, 15)};
    const auto o16{FindIsotope(*oxygen, 16)};
    if (n14 == nullptr or n15 == nullptr or o16 == nullptr) {
        Mustard::PrintLn("The Geant4 nitrogen or oxygen element is missing an expected isotope.");
        return EXIT_FAILURE;
    }
    const auto proton{G4Proton::Proton()};
    const auto carbon12{Projectile::ParticleDefinition(1000060120)};
    const auto lead208{Projectile::ParticleDefinition(Nuclide{82, 208}.PDGID())};
    const auto lead209{Projectile::ParticleDefinition(Nuclide{82, 209}.PDGID())};
    if (proton == nullptr or carbon12 == nullptr or lead208 == nullptr or lead209 == nullptr) {
        Mustard::PrintLn("Cannot obtain the Geant4 projectile definitions needed by the ion checks.");
        return EXIT_FAILURE;
    }

    auto geant4Store{std::make_unique<G4CrossSectionDataStore>()};
    auto dummy{std::make_unique<DummyCrossSection>()};
    geant4Store->AddDataSet(dummy.get());
    IonInelasticCrossSectionDataSet<Configuration> dataSet{
        table, service, std::move(geant4Store), 100. * CLHEP::GeV, 300. * CLHEP::GeV};
    auto& fastService{service};

    const G4ThreeVector direction{0., 0., -1.};
    const auto makeProjectile{[&](const G4ParticleDefinition* particle, double energyPerNucleon) {
        return G4DynamicParticle{particle, direction,
                                 energyPerNucleon * Projectile::MassNumber(*particle)};
    }};
    const auto fastCrossSection{[&](const G4ParticleDefinition& particle, int targetID, double energyPerNucleon) {
        return fastService.InelasticCrossSectionFast(
            Projectile::MomentumPerNucleon(particle, energyPerNucleon),
            particle.GetPDGEncoding(), targetID);
    }};
    const auto isotopeAbundanceSum{[&](const G4Element& element, const auto& crossSection) {
        const auto abundance{element.GetRelativeAbundanceVector()};
        double sum{};
        for (int i{}; i < ssize(*element.GetIsotopeVector()); ++i) {
            sum += abundance[i] * crossSection(element.GetIsotope(i));
        }
        return sum;
    }};

    bool failed{};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    const auto n14Target{Projectile::TargetPDGID(7, 14)};
    const auto n15Target{Projectile::TargetPDGID(7, 15)};

    const auto carbon50{makeProjectile(carbon12, 50. * CLHEP::GeV)};
    check(dataSet.IsElementApplicable(&carbon50, 7, air));
    check(Close(dataSet.GetElementCrossSection(&carbon50, 7, air), 1000. * CLHEP::millibarn, 1e-12));
    check(Close(dataSet.GetIsoCrossSection(&carbon50, 7, 14, n14, nitrogen, air), 900. * CLHEP::millibarn, 1e-12));
    check(Close(dataSet.GetIsoCrossSection(&carbon50, 7, 15, n15, nitrogen, air), 1100. * CLHEP::millibarn, 1e-12));
    check(dataSet.IsIsoApplicable(&carbon50, 7, 14, nitrogen, air));
    check(dataSet.SelectIsotope(nitrogen, 50. * CLHEP::GeV, std::log(50.)) == nitrogen->GetIsotope(0));

    // Inside the transition range, table projectiles blend the table value and
    // fast projectiles blend the fast CRMC value.
    const auto proton200{makeProjectile(proton, 200. * CLHEP::GeV)};
    check(dataSet.IsIsoApplicable(&proton200, 7, 14, nitrogen, air));
    check(not dataSet.IsElementApplicable(&proton200, 7, air));
    check(Close(dataSet.GetIsoCrossSection(&proton200, 7, 14, n14, nitrogen, air), 500. * CLHEP::millibarn, 1e-9));
    check(Close(dataSet.GetIsoCrossSection(&proton200, 7, 15, n15, nitrogen, air), 650. * CLHEP::millibarn, 1e-9));
    check(Close(dataSet.GetElementCrossSection(&proton200, 7, air),
                isotopeAbundanceSum(*nitrogen, [&](const G4Isotope* isotope) {
                    return (isotope->GetN() == 14 ? 500. : 650.) * CLHEP::millibarn;
                }),
                1e-9));

    const auto carbon200{makeProjectile(carbon12, 200. * CLHEP::GeV)};
    const auto fast200N14{fastCrossSection(*carbon12, n14Target, 200. * CLHEP::GeV)};
    const auto fast200N15{fastCrossSection(*carbon12, n15Target, 200. * CLHEP::GeV)};
    check(dataSet.IsIsoApplicable(&carbon200, 7, 14, nitrogen, air));
    check(not dataSet.IsElementApplicable(&carbon200, 7, air));
    check(Close(dataSet.GetIsoCrossSection(&carbon200, 7, 14, n14, nitrogen, air),
                0.5 * (900. * CLHEP::millibarn + fast200N14), 1e-9));
    check(Close(dataSet.GetIsoCrossSection(&carbon200, 7, 15, n15, nitrogen, air),
                0.5 * (1100. * CLHEP::millibarn + fast200N15), 1e-9));
    check(Close(dataSet.GetElementCrossSection(&carbon200, 7, air),
                isotopeAbundanceSum(*nitrogen, [&](const G4Isotope* isotope) {
                    return isotope->GetN() == 14 ? 0.5 * (900. * CLHEP::millibarn + fast200N14) : 0.5 * (1100. * CLHEP::millibarn + fast200N15);
                }),
                1e-9));

    // Targets outside the table use the Geant4 data sets.
    check(not dataSet.IsIsoApplicable(&carbon200, 8, 16, oxygen, air));
    check(Close(dataSet.GetIsoCrossSection(&carbon200, 8, 16, o16, oxygen, air), 800. * CLHEP::millibarn, 1e-12));

    // Above the transition upper edge, table projectiles use the table and
    // other supported ions use the fast CRMC value.
    const auto proton350{makeProjectile(proton, 350. * CLHEP::GeV)};
    check(dataSet.IsIsoApplicable(&proton350, 7, 14, nitrogen, air));
    check(not dataSet.IsElementApplicable(&proton350, 7, air));
    check(Close(dataSet.GetIsoCrossSection(&proton350, 7, 14, n14, nitrogen, air), 100. * CLHEP::millibarn, 1e-12));
    check(Close(dataSet.GetIsoCrossSection(&proton350, 7, 15, n15, nitrogen, air), 200. * CLHEP::millibarn, 1e-12));
    check(Close(dataSet.GetElementCrossSection(&proton350, 7, air),
                isotopeAbundanceSum(*nitrogen, [](const G4Isotope* isotope) {
                    return (isotope->GetA() == 14 ? 100. : 200.) * CLHEP::millibarn;
                }),
                1e-12));
    check(not dataSet.IsIsoApplicable(&proton350, 8, 16, oxygen, air));
    check(Close(dataSet.GetIsoCrossSection(&proton350, 8, 16, o16, oxygen, air), 800. * CLHEP::millibarn, 1e-12));

    const auto carbon350{makeProjectile(carbon12, 350. * CLHEP::GeV)};
    const auto carbon350N14{fastCrossSection(*carbon12, n14Target, 350. * CLHEP::GeV)};
    const auto carbon350N15{fastCrossSection(*carbon12, n15Target, 350. * CLHEP::GeV)};
    check(dataSet.IsIsoApplicable(&carbon350, 7, 14, nitrogen, air));
    check(Close(dataSet.GetIsoCrossSection(&carbon350, 7, 14, n14, nitrogen, air), carbon350N14, 1e-9));
    check(Close(dataSet.GetIsoCrossSection(&carbon350, 7, 15, n15, nitrogen, air), carbon350N15, 1e-9));
    check(dataSet.SelectIsotope(nitrogen, 350. * CLHEP::GeV, std::log(350.)) == nitrogen->GetIsotope(0));

    const auto lead208AtHighEnergy{makeProjectile(lead208, 350. * CLHEP::GeV)};
    const auto lead208Fast{fastCrossSection(*lead208, n14Target, 350. * CLHEP::GeV)};
    check(dataSet.IsIsoApplicable(&lead208AtHighEnergy, 7, 14, nitrogen, air));
    check(Close(dataSet.GetIsoCrossSection(&lead208AtHighEnergy, 7, 14, n14, nitrogen, air), lead208Fast, 1e-9));

    // An ion beyond the CRMC mass-number limit keeps the Geant4 cross section.
    const auto lead209AtHighEnergy{makeProjectile(lead209, 350. * CLHEP::GeV)};
    check(not dataSet.IsIsoApplicable(&lead209AtHighEnergy, 7, 14, nitrogen, air));
    check(Close(dataSet.GetIsoCrossSection(&lead209AtHighEnergy, 7, 14, n14, nitrogen, air),
                900. * CLHEP::millibarn, 1e-12));

    // Updating the transition edges moves both the applicability and the blend.
    dataSet.TransitionMin(150. * CLHEP::GeV);
    dataSet.TransitionMax(250. * CLHEP::GeV);
    const auto proton175{makeProjectile(proton, 175. * CLHEP::GeV)};
    check(Close(dataSet.GetIsoCrossSection(&proton175, 7, 14, n14, nitrogen, air), 700. * CLHEP::millibarn, 1e-12));
    const auto carbon125{makeProjectile(carbon12, 125. * CLHEP::GeV)};
    check(dataSet.IsElementApplicable(&carbon125, 7, air));
    check(Close(dataSet.GetIsoCrossSection(&carbon125, 7, 14, n14, nitrogen, air), 900. * CLHEP::millibarn, 1e-12));

    if (failed) {
        Mustard::PrintLn("The dynamic ion cross-section data-set checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Dynamic ion cross-section data-set checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
