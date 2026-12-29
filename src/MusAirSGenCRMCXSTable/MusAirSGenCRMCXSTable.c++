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

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VUserDetectorConstruction.hh"

#include "fmt/format.h"
#include "fmt/ranges.h"

#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace MusAirSGenCRMCXSTable {

namespace impl {

/// @brief Dummy detector with an empty world required to initialize the Geant4 run manager.
class XSTableDummyDetectorConstruction : public G4VUserDetectorConstruction {
public:
    auto Construct() -> G4VPhysicalVolume* override;
};

auto XSTableDummyDetectorConstruction::Construct() -> G4VPhysicalVolume* {
    const auto solid{new G4Box("world", 1. * m, 1. * m, 1. * m)};
    const auto logical{new G4LogicalVolume(solid, G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic"), "world")};
    return new G4PVPlacement{nullptr, {}, logical, "world", nullptr, false, 0};
}

} // namespace impl

/// @brief Compile-time list of CRMC models supported by the table generator.
template<typename... AConfigurations>
class ModelList {
public:
    static constexpr auto Size() -> int { return sizeof...(AConfigurations); }
    static constexpr auto Names() -> std::array<std::string_view, sizeof...(AConfigurations)> { return {AConfigurations::name...}; }

    template<typename AArgument, std::size_t... AIndices>
    static auto Choices(AArgument& argument, std::index_sequence<AIndices...>) -> void;
    template<typename AFunctor>
    static auto Visit(std::string_view name, AFunctor&& functor) -> void;

private:
    template<typename AConfiguration, typename AFunctor>
    static auto VisitOne(std::string_view name, AFunctor& functor) -> bool;
};

template<typename... AConfigurations>
template<typename AArgument, std::size_t... AIndices>
auto ModelList<AConfigurations...>::Choices(AArgument& argument, std::index_sequence<AIndices...>) -> void {
    argument.choices(Names()[AIndices]...);
}

template<typename... AConfigurations>
template<typename AFunctor>
auto ModelList<AConfigurations...>::Visit(std::string_view name, AFunctor&& functor) -> void {
    const auto visited{(VisitOne<AConfigurations>(name, functor) or ...)};
    if (not visited) {
        Mustard::Throw<std::invalid_argument>(fmt::format("Unknown CRMC model '{}'.", name));
    }
}

template<typename... AConfigurations>
template<typename AConfiguration, typename AFunctor>
auto ModelList<AConfigurations...>::VisitOne(std::string_view name, AFunctor& functor) -> bool {
    if (name != AConfiguration::name) {
        return false;
    }
    functor(std::type_identity<AConfiguration>{});
    return true;
}

using XSTableModelList = ModelList<
    MusAirSCRMC::EPOSLHCR::Configuration,
    MusAirSCRMC::QGSJETIII::Configuration>;

} // namespace MusAirSGenCRMCXSTable

auto main(int argc, char* argv[]) -> int {
    using namespace MusAirSGenCRMCXSTable;

    Mustard::CLI::MonteCarloCLI<> cli;
    cli->add_argument("--output")
        .help("Output table file. Any existing file is replaced by a full regeneration.")
        .required()
        .nargs(1);
    cli->add_argument("--points")
        .help("Number of logarithmically spaced energy points. Defaults to the selected model's default.")
        .nargs(1)
        .scan<'i', int>();
    auto& modelArgument{cli->add_argument("--model")};
    modelArgument.help(fmt::format("CRMC model (choices: {}).", fmt::join(XSTableModelList::Names(), ", ")))
        .required()
        .nargs(1);
    XSTableModelList::Choices(modelArgument, std::make_index_sequence<XSTableModelList::Size()>{});
    cli->add_argument("--energy-min")
        .help("Lowest kinetic energy per nucleon in GeV. Defaults to the selected model's default.")
        .nargs(1)
        .scan<'g', double>();
    cli->add_argument("--energy-max")
        .help("Highest kinetic energy per nucleon in GeV. Defaults to the selected model's default.")
        .nargs(1)
        .scan<'g', double>();
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    const auto runManager{std::make_unique<G4RunManager>()};
    runManager->SetUserInitialization(new impl::XSTableDummyDetectorConstruction);
    runManager->SetUserInitialization(new FTFP_BERT);
    runManager->Initialize();

    const auto model{cli->get<std::string>("--model")};
    const std::filesystem::path output{cli->get<std::string>("--output")};
    const auto energyMinOption{cli->present<double>("--energy-min")};
    const auto energyMaxOption{cli->present<double>("--energy-max")};
    const auto pointCountOption{cli->present<int>("--points")};
    XSTableModelList::Visit(model, [&](auto configurationTag) {
        using AConfiguration = typename decltype(configurationTag)::type;
        const auto energyMin{energyMinOption.value_or(AConfiguration::defaultEnergyMin / CLHEP::GeV) * CLHEP::GeV};
        const auto energyMax{energyMaxOption.value_or(AConfiguration::defaultEnergyMax / CLHEP::GeV) * CLHEP::GeV};
        const auto pointCount{pointCountOption.value_or(AConfiguration::defaultPointCount)};
        XSTableSpecification<AConfiguration> specification{energyMin, energyMax, pointCount};
        XSTableGenerator<AConfiguration>{output, std::move(specification)}.Run();
    });
    return EXIT_SUCCESS;
}
