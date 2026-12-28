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

#include "MusAirSCRMC/CRMCConcept.h++"
#include "MusAirSCRMC/HadronPhysics.h++"
#include "MusAirSCRMC/InelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/IonInelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/TableFormat.h++"

#include "Mustard/IO/CreateTemporaryFile.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4AntiDeuteron.hh"
#include "G4AntiProton.hh"
#include "G4Box.hh"
#include "G4CrossSectionDataStore.hh"
#include "G4DynamicParticle.hh"
#include "G4Element.hh"
#include "G4HadProjectile.hh"
#include "G4HadronicInteraction.hh"
#include "G4HadronicParameters.hh"
#include "G4HadronicProcess.hh"
#include "G4HadronicProcessType.hh"
#include "G4Isotope.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4Nucleus.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleTable.hh"
#include "G4ProcessManager.hh"
#include "G4Proton.hh"
#include "G4RunManager.hh"
#include "G4ThreeVector.hh"
#include "G4VModularPhysicsList.hh"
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
#include <source_location>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace MusAirS::Testing::HadronPhysicsTransitionDetail {

namespace {
namespace TestHadronPhysicsTransitionSection {

auto Close(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

auto FinitePositive(double value) -> bool {
    return std::isfinite(value) and value > 0;
}

/// @brief World filled with air, so table validation sees the real air targets.
class DummyDetectorConstruction : public G4VUserDetectorConstruction {
public:
    auto Construct() -> G4VPhysicalVolume* override;
};

auto DummyDetectorConstruction::Construct() -> G4VPhysicalVolume* {
    const auto solid{
        new G4Box{"world", 1. * CLHEP::m, 1. * CLHEP::m, 1. * CLHEP::m}
    };
    const auto logical{
        new G4LogicalVolume{
                            solid, G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR"), "world"}
    };
    return new G4PVPlacement{nullptr, {}, logical, "world", nullptr, false, 0};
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

auto FindModel(const std::vector<G4HadronicInteraction*>& models, std::string_view name) -> G4HadronicInteraction* {
    for (auto model : models) {
        if (model != nullptr and model->GetModelName() == name) {
            return model;
        }
    }
    return nullptr;
}

auto FindInelasticProcess(const G4ParticleDefinition* particle) -> G4HadronicProcess* {
    if (particle == nullptr) {
        return nullptr;
    }
    auto processManager{particle->GetProcessManager()};
    if (processManager == nullptr or processManager->GetProcessList() == nullptr) {
        return nullptr;
    }
    auto processVector{processManager->GetProcessList()};
    for (int i{}; i < std::ssize(*processVector); ++i) {
        auto process{dynamic_cast<G4HadronicProcess*>((*processVector)[i])};
        if (process != nullptr and process->GetProcessSubType() == fHadronInelastic) {
            return process;
        }
    }
    return nullptr;
}

/// @brief Write a small compatible table so transition tests do not depend on a regenerated production table.
template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto WriteTransitionTestTable(const std::filesystem::path& file) -> void {
    constexpr std::array<int, 10> targets{
        1000060120, 1000060130, 1000070140, 1000070150, 1000080160,
        1000080170, 1000080180, 1000180360, 1000180380, 1000180400};
    std::vector<int> projectiles{
        AConfiguration::projectilesWithCRMCXS.begin(),
        AConfiguration::projectilesWithCRMCXS.end()};
    std::sort(projectiles.begin(), projectiles.end());
    std::ofstream output{file, std::ios::trunc};
    if (not output) {
        Mustard::Throw<std::runtime_error>(fmt::format(
            "Cannot write the temporary test cross-section table '{}'.", file.string()));
    }
    output << MusAirSCRMC::TableFormat::Title() << '\n';
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::ModelKey(), AConfiguration::name);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CRMCVersionKey(), MUSAIRS_CRMC_VERSION);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CRMCPatchVersionKey(), MUSAIRS_CRMC_PATCH_VERSION);
    output << fmt::format("# {} = 3\n", MusAirSCRMC::TableFormat::PointsKey());
    output << fmt::format("# {} = {:.17g}\n", MusAirSCRMC::TableFormat::EnergyMinKey(), 50.);
    output << fmt::format("# {} = {:.17g}\n", MusAirSCRMC::TableFormat::EnergyMaxKey(), 1.e6);
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::EnergyUnitKey(), MusAirSCRMC::TableFormat::EnergyUnit());
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::CrossSectionUnitKey(), MusAirSCRMC::TableFormat::CrossSectionUnit());
    output << fmt::format("# {} = {}\n", MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey(), MusAirSCRMC::TableFormat::EnergyIsPerNucleon());
    output << fmt::format("# {} = ", MusAirSCRMC::TableFormat::ProjectilesKey());
    for (int i{}; i < std::ssize(projectiles); ++i) {
        output << (i == 0 ? "" : ",") << projectiles[i];
    }
    output << '\n';
    output << fmt::format("# {} = ", MusAirSCRMC::TableFormat::TargetsKey());
    for (int i{}; i < std::ssize(targets); ++i) {
        output << (i == 0 ? "" : ",") << targets[i];
    }
    output << '\n';
    output << MusAirSCRMC::TableFormat::Header() << '\n';
    const std::array<double, 3> energies{50., std::sqrt(50. * 1.e6), 1.e6};
    for (auto&& projectileID : projectiles) {
        for (auto&& targetID : targets) {
            for (auto&& energy : energies) {
                output << fmt::format("{},{},{:.12g},{:.17g}\n", projectileID, targetID, energy, 100.);
            }
        }
    }
}

/// @brief Run the hadron-physics transition checks for one CRMC model.
/// @tparam AConfiguration CRMC model configuration.
/// @tparam APhysicsList CRMC physics list instantiation to initialize.
/// @return Exit status.
template<MusAirSCRMC::CRMCConfiguration AConfiguration, typename APhysicsList>
auto RunHadronPhysicsTransitionChecks() -> int {
    using MusAirSCRMC::InelasticCrossSectionDataSet;
    using MusAirSCRMC::InelasticCrossSectionTable;
    using MusAirSCRMC::IonInelasticCrossSectionDataSet;
    using MusAirSCRMC::Nuclide;

    const auto tablePath{Mustard::CreateTemporaryFile("musairs-transition-table", ".csv")};
    const auto removeTableFile{gsl::finally([&] {
        std::error_code muteRemoveError;
        std::filesystem::remove(tablePath, muteRemoveError);
    })};
    WriteTransitionTestTable<AConfiguration>(tablePath);
    if (setenv("MUSAIRS_CRMC_CROSS_SECTION_TABLE", tablePath.c_str(), 1) != 0) [[unlikely]] {
        Mustard::PrintLn("Cannot set MUSAIRS_CRMC_CROSS_SECTION_TABLE for the transition checks.");
        return EXIT_FAILURE;
    }
    G4HadronicParameters::Instance()->SetMaxEnergy(1. * CLHEP::PeV);
    auto runManager{std::make_unique<G4RunManager>()};
    runManager->SetUserInitialization(new DummyDetectorConstruction);
    auto physicsList{new APhysicsList{0}};
    runManager->SetUserInitialization(physicsList);
    runManager->Initialize();

    auto hadronPhysics{const_cast<MusAirSCRMC::HadronPhysics<AConfiguration>*>(
        dynamic_cast<const MusAirSCRMC::HadronPhysics<AConfiguration>*>(
            physicsList->GetPhysics(AConfiguration::name.data())))};
    if (hadronPhysics == nullptr) {
        Mustard::PrintLn("Cannot find the {} hadron physics constructor in the physics list.", AConfiguration::name);
        return EXIT_FAILURE;
    }

    auto processManager{G4Proton::Proton()->GetProcessManager()};
    if (processManager == nullptr or processManager->GetProcessList() == nullptr) {
        Mustard::PrintLn("Cannot access the proton hadronic process list.");
        return EXIT_FAILURE;
    }
    G4HadronicProcess* inelastic{};
    auto processVector{processManager->GetProcessList()};
    for (int i{}; i < std::ssize(*processVector); ++i) {
        auto process{(*processVector)[i]};
        auto hadronicProcess{dynamic_cast<G4HadronicProcess*>(process)};
        if (hadronicProcess != nullptr and hadronicProcess->GetProcessSubType() == fHadronInelastic) {
            inelastic = hadronicProcess;
            break;
        }
    }
    if (inelastic == nullptr) {
        Mustard::PrintLn("Cannot find the proton inelastic hadronic process.");
        return EXIT_FAILURE;
    }

    bool failed{};
    const auto check{[&failed](bool condition, std::source_location location = std::source_location::current()) {
        if (not condition) {
            Mustard::PrintLn("Failed check at {}:{}.", location.file_name(), location.line());
        }
        failed = failed or not condition;
    }};
    const auto models{inelastic->GetHadronicInteractionList()};
    auto crmcModel{FindModel(models, AConfiguration::name)};
    if (crmcModel == nullptr) {
        Mustard::PrintLn("The {} hadronic interaction is not registered for protons.", AConfiguration::name);
        return EXIT_FAILURE;
    }
    check(Close(crmcModel->GetMinEnergy(), 100. * CLHEP::GeV, 1e-12));
    check(Close(crmcModel->GetMaxEnergy(), 1. * CLHEP::PeV, 1e-12));
    G4HadronicInteraction* highModel{};
    for (auto model : models) {
        if (model != nullptr and model != crmcModel and
            Close(model->GetMaxEnergy(), 300. * CLHEP::GeV, 1e-12)) {
            highModel = model;
            break;
        }
    }
    check(highModel != nullptr);
    for (auto model : models) {
        if (model != nullptr and model != crmcModel and model != highModel) {
            check(model->GetMaxEnergy() < 100. * CLHEP::GeV);
        }
    }

    auto store{inelastic->GetCrossSectionDataStore()};
    if (store == nullptr) {
        Mustard::PrintLn("The proton inelastic process has no cross-section data store.");
        return EXIT_FAILURE;
    }
    if (store->GetDataSetList().empty()) {
        Mustard::PrintLn("The proton inelastic process has no cross-section data sets.");
        return EXIT_FAILURE;
    }
    auto crmcDataSet{dynamic_cast<InelasticCrossSectionDataSet<AConfiguration>*>(
        store->GetDataSetList().back())};
    check(crmcDataSet != nullptr);
    if (crmcDataSet == nullptr) {
        Mustard::PrintLn("The CRMC inelastic cross-section data set is not installed for protons.");
        return EXIT_FAILURE;
    }

    const auto nitrogen{G4NistManager::Instance()->FindOrBuildElement("N")};
    const auto air{G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR")};
    const auto n14{nitrogen == nullptr ? nullptr : FindIsotope(*nitrogen, 14)};
    const auto n15{nitrogen == nullptr ? nullptr : FindIsotope(*nitrogen, 15)};
    if (nitrogen == nullptr or air == nullptr or n14 == nullptr or n15 == nullptr) {
        Mustard::PrintLn("Cannot obtain Geant4 nitrogen or air objects.");
        return EXIT_FAILURE;
    }
    const G4ThreeVector direction{0., 0., -1.};
    const auto makeProjectile{[&](const G4ParticleDefinition* particle, double energy) {
        return G4DynamicParticle{particle, direction, energy};
    }};
    const auto proton50{makeProjectile(G4Proton::Proton(), 50. * CLHEP::GeV)};
    const auto proton200{makeProjectile(G4Proton::Proton(), 200. * CLHEP::GeV)};
    const auto proton350{makeProjectile(G4Proton::Proton(), 350. * CLHEP::GeV)};
    const auto proton1PeV{makeProjectile(G4Proton::Proton(), 1. * CLHEP::PeV)};
    const auto protonAboveTable{makeProjectile(G4Proton::Proton(), 1.01 * CLHEP::PeV)};
    const auto n14Target{
        Nuclide{7, 14}
            .PDGID()
    };
    const auto n15Target{
        Nuclide{7, 15}
            .PDGID()
    };
    const auto tablePathValue{std::getenv("MUSAIRS_CRMC_CROSS_SECTION_TABLE")};
    if (tablePathValue == nullptr or tablePathValue[0] == '\0') {
        Mustard::PrintLn("MUSAIRS_CRMC_CROSS_SECTION_TABLE is not set.");
        return EXIT_FAILURE;
    }
    const InelasticCrossSectionTable table{tablePathValue};

    // The installed data set must proxy Geant4 below the transition, blend inside it,
    // and return the CRMC table values above it.
    check(crmcDataSet->IsElementApplicable(&proton50, 7, air));
    check(FinitePositive(crmcDataSet->GetIsoCrossSection(&proton50, 7, 14, n14, nitrogen, air)));
    check(FinitePositive(crmcDataSet->GetElementCrossSection(&proton50, 7, air)));
    check(crmcDataSet->IsIsoApplicable(&proton200, 7, 14, nitrogen, air));
    check(crmcDataSet->IsElementApplicable(&proton200, 7, air));
    check(FinitePositive(crmcDataSet->GetIsoCrossSection(&proton200, 7, 14, n14, nitrogen, air)));
    check(FinitePositive(crmcDataSet->GetIsoCrossSection(&proton200, 7, 15, n15, nitrogen, air)));
    check(FinitePositive(crmcDataSet->GetElementCrossSection(&proton200, 7, air)));
    check(not crmcDataSet->IsElementApplicable(&proton350, 7, air));
    check(crmcDataSet->IsIsoApplicable(&proton350, 7, 14, nitrogen, air));
    check(Close(crmcDataSet->GetIsoCrossSection(&proton350, 7, 14, n14, nitrogen, air),
                table.CrossSection(2212, n14Target, 350. * CLHEP::GeV), 1e-12));
    check(Close(crmcDataSet->GetIsoCrossSection(&proton350, 7, 15, n15, nitrogen, air),
                table.CrossSection(2212, n15Target, 350. * CLHEP::GeV), 1e-12));
    check(Close(crmcDataSet->GetIsoCrossSection(&proton1PeV, 7, 14, n14, nitrogen, air),
                table.CrossSection(2212, n14Target, 1. * CLHEP::PeV), 1e-12));
    check(not crmcDataSet->IsIsoApplicable(&protonAboveTable, 7, 14, nitrogen, air));
    check(not crmcDataSet->IsElementApplicable(&protonAboveTable, 7, air));
    check(std::filesystem::path{tablePathValue} == tablePath);

    // Anti-protons and anti-neutrons use CRMC; an anti-deuteron in the same
    // Geant4 model group falls back to the original high-energy model above the
    // transition upper edge.
    auto antiProtonInelastic{FindInelasticProcess(G4AntiProton::AntiProton())};
    auto antiDeuteronInelastic{FindInelasticProcess(G4AntiDeuteron::AntiDeuteron())};
    if (antiProtonInelastic == nullptr or antiDeuteronInelastic == nullptr) {
        Mustard::PrintLn("Cannot find the anti-proton or anti-deuteron inelastic process.");
        return EXIT_FAILURE;
    }
    const auto antiProtonModels{antiProtonInelastic->GetHadronicInteractionList()};
    const auto antiDeuteronModels{antiDeuteronInelastic->GetHadronicInteractionList()};
    auto antiProtonCrmc{FindModel(antiProtonModels, AConfiguration::name)};
    auto antiDeuteronCrmc{FindModel(antiDeuteronModels, AConfiguration::name)};
    check(antiProtonCrmc != nullptr);
    check(antiDeuteronCrmc != nullptr);
    if (antiProtonCrmc != nullptr) {
        check(Close(antiProtonCrmc->GetMinEnergy(), 100. * CLHEP::GeV, 1e-12));
        check(Close(antiProtonCrmc->GetMaxEnergy(), 1. * CLHEP::PeV, 1e-12));
        auto antiProtonStore{antiProtonInelastic->GetCrossSectionDataStore()};
        if (antiProtonStore == nullptr or antiProtonStore->GetDataSetList().empty()) {
            Mustard::PrintLn("The anti-proton inelastic process has no cross-section data sets.");
            return EXIT_FAILURE;
        }
        check(dynamic_cast<InelasticCrossSectionDataSet<AConfiguration>*>(
                  antiProtonStore->GetDataSetList().back()) != nullptr);
    }
    if (antiDeuteronCrmc != nullptr) {
        const auto antiDeuteronAt1TeV{makeProjectile(G4AntiDeuteron::AntiDeuteron(), 1. * CLHEP::TeV)};
        G4HadProjectile antiDeuteronProjectile1TeV{antiDeuteronAt1TeV};
        G4Nucleus targetNucleus{14, 7};
        check(antiDeuteronCrmc->IsApplicable(antiDeuteronProjectile1TeV, targetNucleus));
        const auto antiDeuteronResult{antiDeuteronCrmc->ApplyYourself(antiDeuteronProjectile1TeV, targetNucleus)};
        check(antiDeuteronResult != nullptr);
        const auto antiDeuteronAt200GeV{makeProjectile(G4AntiDeuteron::AntiDeuteron(), 200. * CLHEP::GeV)};
        G4HadProjectile antiDeuteronProjectile200GeV{antiDeuteronAt200GeV};
        check(not antiDeuteronCrmc->IsApplicable(antiDeuteronProjectile200GeV, targetNucleus));
    }

    // The shared ion process uses the dynamic data set: table projectiles use
    // the full table, other supported ions use the fast CRMC cross section, and
    // ions beyond the hard mass-number limit keep the Geant4 cross section.
    auto ionInelastic{FindInelasticProcess(G4ParticleTable::GetParticleTable()->GetGenericIon())};
    if (ionInelastic == nullptr) {
        Mustard::PrintLn("Cannot find the shared ion inelastic process.");
        return EXIT_FAILURE;
    }
    const auto ionModels{ionInelastic->GetHadronicInteractionList()};
    auto ionCrmc{FindModel(ionModels, AConfiguration::name)};
    if (ionCrmc == nullptr) {
        Mustard::PrintLn("The {} hadronic interaction is not registered for ions.", AConfiguration::name);
        return EXIT_FAILURE;
    }
    auto ionStore{ionInelastic->GetCrossSectionDataStore()};
    if (ionStore == nullptr or ionStore->GetDataSetList().empty()) {
        Mustard::PrintLn("The shared ion inelastic process has no cross-section data sets.");
        return EXIT_FAILURE;
    }
    auto ionDataSet{dynamic_cast<IonInelasticCrossSectionDataSet<AConfiguration>*>(
        ionStore->GetDataSetList().back())};
    if (ionDataSet == nullptr) {
        Mustard::PrintLn("The dynamic ion cross-section data set is not installed.");
        return EXIT_FAILURE;
    }
    const auto carbon12{MusAirSCRMC::Projectile::ParticleDefinition(1000060120)};
    if (carbon12 == nullptr) {
        Mustard::PrintLn("Cannot obtain the carbon-12 ion definition.");
        return EXIT_FAILURE;
    }
    const auto highEnergyPerNucleon{400. * CLHEP::GeV};
    const auto carbon12AtHighEnergy{makeProjectile(carbon12, highEnergyPerNucleon * 12)};
    check(ionDataSet->IsIsoApplicable(&carbon12AtHighEnergy, 7, 14, nitrogen, air));
    check(FinitePositive(ionDataSet->GetIsoCrossSection(
        &carbon12AtHighEnergy, 7, 14, n14, nitrogen, air)));

    const auto maxMassNumber{AConfiguration::maxSupportedNucleusMassNumber};
    const auto heaviestNuclide{
        Nuclide{82, maxMassNumber}
    };
    const auto overLimitNuclide{
        Nuclide{82, maxMassNumber + 1}
    };
    const auto heaviestIon{MusAirSCRMC::Projectile::ParticleDefinition(heaviestNuclide.PDGID())};
    const auto overLimitIon{MusAirSCRMC::Projectile::ParticleDefinition(overLimitNuclide.PDGID())};
    if (heaviestIon == nullptr or overLimitIon == nullptr) {
        Mustard::PrintLn("Cannot obtain the heaviest or over-limit ion definitions for {}.", AConfiguration::name);
        return EXIT_FAILURE;
    }
    const auto heaviestAtHighEnergy{makeProjectile(heaviestIon, highEnergyPerNucleon * maxMassNumber)};
    const auto overLimitAtHighEnergy{makeProjectile(overLimitIon, highEnergyPerNucleon * (maxMassNumber + 1))};
    const auto overLimitAt200GeVPerNucleon{makeProjectile(overLimitIon, 200. * CLHEP::GeV * (maxMassNumber + 1))};
    check(ionDataSet->IsIsoApplicable(&heaviestAtHighEnergy, 7, 14, nitrogen, air));
    check(FinitePositive(ionDataSet->GetIsoCrossSection(
        &heaviestAtHighEnergy, 7, 14, n14, nitrogen, air)));
    check(not ionDataSet->IsIsoApplicable(&overLimitAtHighEnergy, 7, 14, nitrogen, air));
    check(FinitePositive(ionDataSet->GetIsoCrossSection(
        &overLimitAtHighEnergy, 7, 14, n14, nitrogen, air)));
    G4Nucleus targetNucleus;
    G4HadProjectile heaviestProjectile{heaviestAtHighEnergy};
    G4HadProjectile overLimitProjectile{overLimitAtHighEnergy};
    G4HadProjectile overLimitLowEnergyProjectile{overLimitAt200GeVPerNucleon};
    check(ionCrmc->IsApplicable(heaviestProjectile, targetNucleus));
    check(ionCrmc->IsApplicable(overLimitProjectile, targetNucleus));
    check(not ionCrmc->IsApplicable(overLimitLowEnergyProjectile, targetNucleus));

    // Updating the transition range must move both model edges and the data-set edges.
    hadronPhysics->TransitionMin(200. * CLHEP::GeV);
    hadronPhysics->TransitionMax(400. * CLHEP::GeV);
    check(Close(crmcModel->GetMinEnergy(), 200. * CLHEP::GeV, 1e-12));
    check(highModel != nullptr and Close(highModel->GetMaxEnergy(), 400. * CLHEP::GeV, 1e-12));
    check(crmcDataSet->IsIsoApplicable(&proton350, 7, 14, nitrogen, air));
    check(FinitePositive(crmcDataSet->GetIsoCrossSection(&proton350, 7, 14, n14, nitrogen, air)));
    check(Close(crmcDataSet->GetIsoCrossSection(&proton1PeV, 7, 14, n14, nitrogen, air),
                table.CrossSection(2212, n14Target, 1. * CLHEP::PeV), 1e-12));

    if (failed) {
        Mustard::PrintLn("The {} hadron-physics transition checks failed.", AConfiguration::name);
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("{} hadron-physics transition checks passed.", AConfiguration::name);
    return EXIT_SUCCESS;
}

} // namespace TestHadronPhysicsTransitionSection

} // namespace

/// @brief Run the hadron-physics transition checks for one CRMC model.
/// @tparam AConfiguration CRMC model configuration.
/// @tparam APhysicsList CRMC physics list instantiation to initialize.
/// @return Exit status.
template<MusAirSCRMC::CRMCConfiguration AConfiguration, typename APhysicsList>
auto RunHadronPhysicsTransitionChecks() -> int {
    return TestHadronPhysicsTransitionSection::RunHadronPhysicsTransitionChecks<AConfiguration, APhysicsList>();
}

} // namespace MusAirS::Testing::HadronPhysicsTransitionDetail
