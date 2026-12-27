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
#include <ranges>
#include <string_view>
#include <type_traits>

namespace MusAirSCRMC {

/// @brief Common metadata required from every CRMC model configuration.
///
/// A configuration is stateless: all model data are public static constexpr
/// data members. The common Geant4 layer reads the model name, transition
/// defaults, mass-number limit and supported hadron projectiles; the table
/// generator additionally reads the CRMC cross-section projectile list and
/// table defaults. Configurations may declare additional model-specific
/// fields; this concept constrains only the common metadata.
template<typename AConfiguration>
concept CRMCConfigurationBase = requires {
    { AConfiguration::name } -> std::convertible_to<std::string_view>;
    { AConfiguration::commandDirectory } -> std::convertible_to<std::string_view>;
    { AConfiguration::environmentScriptName } -> std::convertible_to<std::string_view>;
    { AConfiguration::maxEnergy } -> std::convertible_to<double>;
    { AConfiguration::minTransitionEnergy } -> std::convertible_to<double>;
    { AConfiguration::defaultTransitionMin } -> std::convertible_to<double>;
    { AConfiguration::defaultTransitionMax } -> std::convertible_to<double>;
    { AConfiguration::maxSupportedNucleusMassNumber } -> std::convertible_to<int>;
    { AConfiguration::defaultPointCount } -> std::convertible_to<int>;
    { AConfiguration::defaultEnergyMin } -> std::convertible_to<double>;
    { AConfiguration::defaultEnergyMax } -> std::convertible_to<double>;
    { AConfiguration::supportedHadronProjectiles } -> std::ranges::input_range;
    requires std::convertible_to<
        std::ranges::range_value_t<std::remove_cvref_t<decltype(AConfiguration::supportedHadronProjectiles)>>,
        int>;
    { AConfiguration::projectilesWithCRMCXS } -> std::ranges::input_range;
    requires std::convertible_to<
        std::ranges::range_value_t<std::remove_cvref_t<decltype(AConfiguration::projectilesWithCRMCXS)>>,
        int>;
};

/// @brief Interface required from a CRMC model configuration with model variants.
///
/// A variant configuration declares an enum Variant member, chooses its
/// CRMC cross-section table variant and returns model-specific service options
/// for a Variant.
template<typename AConfiguration>
concept CRMCVariantConfiguration =
    CRMCConfigurationBase<AConfiguration> and requires {
        typename AConfiguration::Variant;
        requires std::is_enum_v<typename AConfiguration::Variant>;
        { AConfiguration::crmcXSVariant } -> std::convertible_to<typename AConfiguration::Variant>;
        { AConfiguration::ServiceOptions(AConfiguration::crmcXSVariant) };
    };

/// @brief Interface required from a variant configuration and its requested variant type.
template<typename AConfiguration, typename AVariant>
concept CRMCVariantConfigurationFor =
    CRMCVariantConfiguration<AConfiguration> and
    std::convertible_to<AVariant, typename AConfiguration::Variant>;

/// @brief Interface required from a CRMC model configuration without model variants.
///
/// A variantless configuration provides model-specific service options without
/// a variant argument; the common Geant4 layer and generator construct the
/// model service directly.
template<typename AConfiguration>
concept CRMCVariantlessConfiguration =
    CRMCConfigurationBase<AConfiguration> and requires {
        { AConfiguration::ServiceOptions() };
    };

/// @brief Complete CRMC model configuration.
///
/// A complete configuration provides the common metadata and model-specific
/// service options in one of the forms described by CRMCVariantConfiguration
/// or CRMCVariantlessConfiguration. Consumers that construct a CRMCService
/// should constrain on this concept.
template<typename AConfiguration>
concept CRMCConfiguration =
    CRMCConfigurationBase<AConfiguration> and
    (CRMCVariantConfiguration<AConfiguration> or CRMCVariantlessConfiguration<AConfiguration>);

} // namespace MusAirSCRMC
