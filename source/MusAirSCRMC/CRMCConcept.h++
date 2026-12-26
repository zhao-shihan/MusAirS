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

#include <concepts>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <vector>

namespace MusAirSCRMC {

/// @brief Interface required from a CRMC model service.
///
/// The common Geant4 layer queries the supported projectiles and generates
/// final states; the table generator queries the inelastic cross section. All
/// service inputs and outputs use Geant4 units, and each service converts at
/// its CRMC boundary.
template<typename AService>
concept CRMCService = requires(const AService& service, AService& mutableService,
                               const typename AService::FinalState& finalState,
                               std::vector<typename AService::FinalState>& finalStates) {
    typename AService::FinalState;
    finalState.pdgID;
    finalState.momentum;
    { service.ProjectileSupported(int{}) } -> std::convertible_to<bool>;
    { mutableService.Reseed(std::uint64_t{}) } -> std::same_as<void>;
    { mutableService.Generate(0., 0, 0, finalStates) } -> std::same_as<void>;
    { mutableService.InelasticCrossSection(0., 0, 0) } -> std::convertible_to<double>;
};

/// @brief Interface required from a CRMC model configuration.
///
/// A configuration is stateless: all model constants are public static
/// constexpr data members. The common Geant4 layer reads the model name,
/// transition defaults, mass-number limit and table projectiles; the generator
/// additionally reads the table defaults. Configurations may declare additional
/// model-specific fields; this concept constrains only the common interface.
/// Variant support is optional and is described by CRMCVariantConfiguration or
/// CRMCVariantlessConfiguration.
template<typename AConfiguration>
concept CRMCConfiguration = requires {
    typename AConfiguration::Service;
    requires CRMCService<typename AConfiguration::Service>;
    { AConfiguration::name } -> std::convertible_to<std::string_view>;
    { AConfiguration::commandDirectory } -> std::convertible_to<std::string_view>;
    { AConfiguration::environmentScriptName } -> std::convertible_to<std::string_view>;
    { AConfiguration::maxEnergy } -> std::convertible_to<double>;
    { AConfiguration::minTransitionEnergy } -> std::convertible_to<double>;
    { AConfiguration::defaultTransitionMin } -> std::convertible_to<double>;
    { AConfiguration::defaultTransitionMax } -> std::convertible_to<double>;
    { AConfiguration::maxNucleusMassNumber } -> std::convertible_to<int>;
    { AConfiguration::defaultPointCount } -> std::convertible_to<int>;
    { AConfiguration::defaultEnergyMin } -> std::convertible_to<double>;
    { AConfiguration::defaultEnergyMax } -> std::convertible_to<double>;
    { AConfiguration::tableProjectiles } -> std::ranges::input_range;
    requires std::convertible_to<
        std::ranges::range_value_t<std::remove_cvref_t<decltype(AConfiguration::tableProjectiles)>>,
        int>;
};

/// @brief Interface required from a CRMC model configuration with model variants.
///
/// A variant configuration declares an enum Variant member, constructs its
/// service from a Variant and chooses the table-generation variant.
template<typename AConfiguration>
concept CRMCVariantConfiguration =
    CRMCConfiguration<AConfiguration> and requires {
        typename AConfiguration::Variant;
        requires std::is_enum_v<typename AConfiguration::Variant>;
        requires std::constructible_from<typename AConfiguration::Service, typename AConfiguration::Variant>;
        { AConfiguration::tableVariant } -> std::convertible_to<typename AConfiguration::Variant>;
    };

/// @brief Interface required from a CRMC model configuration without model variants.
///
/// A variantless configuration has a default-constructible service; the common
/// Geant4 layer and generator construct it directly.
template<typename AConfiguration>
concept CRMCVariantlessConfiguration =
    CRMCConfiguration<AConfiguration> and std::default_initializable<typename AConfiguration::Service>;

} // namespace MusAirSCRMC
