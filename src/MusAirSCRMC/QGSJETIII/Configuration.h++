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
#include "MusAirSCRMC/CRMCService.h++"

#include "Mustard/Utility/ClassSemanticHelper.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <array>
#include <span>
#include <string_view>

namespace MusAirSCRMC::QGSJETIII {

/// @brief Compile-time QGSJET-III model configuration.
///
/// All configuration data are public static constexpr data members; the
/// configuration has no state and needs no instance. QGSJET-III has a single
/// model variant.
struct Configuration : Mustard::NonconstructibleBase {
    // Common fields required by CRMCConfigurationBase.

    static constexpr std::string_view name{"QGSJET-III"};
    static constexpr std::string_view commandDirectory{"/MusAirS/Physics/CRMC/QGSJET-III/"};
    static constexpr std::string_view environmentScriptName{"musairs-env-qgsjet-iii.sh"};
    static constexpr double maxEnergy{1 * CLHEP::PeV};
    static constexpr double minTransitionEnergy{50. * CLHEP::GeV};
    static constexpr double defaultTransitionMin{100. * CLHEP::GeV};
    static constexpr double defaultTransitionMax{300. * CLHEP::GeV};
    static constexpr int maxSupportedNucleusMassNumber{208};
    static constexpr int defaultPointCount{431};
    static constexpr double defaultEnergyMin{50. * CLHEP::GeV};
    static constexpr double defaultEnergyMax{1 * CLHEP::PeV};
    static constexpr std::array<int, 10> supportedHadronProjectiles{-2212, -2112, -321, -211, 130, 211, 310, 321, 2112, 2212};
    static constexpr std::array<int, 14> projectilesWithCRMCXS{-2212, -2112, -321, -211, 130, 211, 310, 321, 2112, 2212, 1000010020, 1000010030, 1000020030, 1000020040};

    // Model-specific fields.

    static constexpr int modelCode{13};
    static constexpr double initializationEnergy{30000. * CLHEP::GeV};
    static constexpr int hadronicEventCount{2};
    static constexpr int crossSectionEventCount{1};

    /// @brief Return the CRMC service options for this configuration.
    static constexpr auto ServiceOptions() -> CRMCService::Options {
        return {modelCode, initializationEnergy, hadronicEventCount, crossSectionEventCount,
                name, environmentScriptName, supportedHadronProjectiles, maxSupportedNucleusMassNumber};
    }
};

static_assert(CRMCVariantlessConfiguration<Configuration>);

} // namespace MusAirSCRMC::QGSJETIII
