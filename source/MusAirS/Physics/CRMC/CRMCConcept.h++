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
#include <string_view>
#include <type_traits>
#include <vector>

namespace MusAirS::inline Physics::CRMC {

/// @brief Interface required from a CRMC model service by the common G4 layer.
template<typename AService>
concept CRMCService = requires(const AService& service, AService& mutableService,
                               const typename AService::FinalState& finalState,
                               std::vector<typename AService::FinalState>& finalStateData) {
    typename AService::FinalState;
    finalState.pdgID;
    finalState.momentum;
    { service.ProjectileSupported(int{}) } -> std::convertible_to<bool>;
    { mutableService.Generate(0., 0, 0, finalStateData) } -> std::same_as<void>;
};

/// @brief Interface required from a CRMC model policy by the common G4 layer.
template<typename APolicy>
concept CRMCPolicy = requires(const APolicy& policy) {
    typename APolicy::Service;
    typename APolicy::Variant;
    requires CRMCService<typename APolicy::Service>;
    requires std::is_enum_v<typename APolicy::Variant>;
    requires std::default_initializable<APolicy>;
    requires std::copy_constructible<APolicy>;
    requires std::constructible_from<typename APolicy::Service, typename APolicy::Variant>;
    { policy.name } -> std::convertible_to<std::string_view>;
    { policy.commandDirectory } -> std::convertible_to<std::string_view>;
    { policy.maxEnergy } -> std::convertible_to<double>;
    { policy.defaultTransitionMin } -> std::convertible_to<double>;
    { policy.defaultTransitionMax } -> std::convertible_to<double>;
};

} // namespace MusAirS::inline Physics::CRMC
