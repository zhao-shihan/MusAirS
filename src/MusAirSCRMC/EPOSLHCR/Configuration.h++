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
#include "MusAirSCRMC/EPOSLHCR/Service.h++"
#include "MusAirSCRMC/EPOSLHCR/Variant.h++"

#include "Mustard/Utility/ClassSemanticHelper.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <array>
#include <string_view>

namespace MusAirSCRMC::EPOSLHCR {

/// @brief Compile-time EPOS.LHC-R model configuration.
///
/// All configuration fields are static constexpr data members; the
/// configuration has no state and needs no instance.
struct Configuration : Mustard::NonconstructibleBase {
    using Service = EPOSLHCR::Service;
    using Variant = EPOSLHCR::Variant;

    // Common fields required by CRMCConfiguration.

    static constexpr std::string_view name{"EPOS.LHC-R"};                                                                          ///< CRMC model name.
    static constexpr std::string_view commandDirectory{"/MusAirS/Physics/CRMC/EPOS.LHC-R/"};                                       ///< UI directory of the transition commands.
    static constexpr std::string_view environmentScriptName{"musairs-env-epos-lhc-r.sh"};                                          ///< Environment script for the CRMC inputs.
    static constexpr double maxEnergy{1'000'000. * CLHEP::GeV};                                                                    ///< Maximum kinetic energy per nucleon.
    static constexpr double minTransitionEnergy{50. * CLHEP::GeV};                                                                 ///< Minimum allowed transition lower edge.
    static constexpr double defaultTransitionMin{100. * CLHEP::GeV};                                                               ///< Default transition lower edge.
    static constexpr double defaultTransitionMax{300. * CLHEP::GeV};                                                               ///< Default transition upper edge.
    static constexpr int maxNucleusMassNumber{210};                                                                                ///< Largest mass number supported by EPOS.LHC-R.
    static constexpr int defaultPointCount{431};                                                                                   ///< Default number of table energy points.
    static constexpr double defaultEnergyMin{50. * CLHEP::GeV};                                                                    ///< Default lower table kinetic energy per nucleon.
    static constexpr double defaultEnergyMax{1'000'000. * CLHEP::GeV};                                                             ///< Default upper table kinetic energy per nucleon.
    static constexpr std::array<int, 12> tableProjectiles{-321, -211, 130, 211, 310, 321, 2112, 2212, 10020, 10030, 20030, 20040}; ///< Table projectile CRMC IDs, ordered by ID (K-, pi-, K0L, pi+, K0S, K+, n, p, d, t, He-3, alpha).

    // Variant fields required by CRMCVariantConfiguration.

    static constexpr Variant tableVariant{Variant::Full}; ///< Model variant used for cross-section table generation.

    // Model-specific fields.

    static constexpr double initializationEnergy{30000. * CLHEP::GeV}; ///< CRMC initialization energy.
    static constexpr int hadronicEventCount{2};                        ///< Event count for hadronic generation.
    static constexpr int crossSectionEventCount{1};                    ///< Event count for cross-section calculation.
};

static_assert(CRMCVariantConfiguration<Configuration>);

} // namespace MusAirSCRMC::EPOSLHCR
