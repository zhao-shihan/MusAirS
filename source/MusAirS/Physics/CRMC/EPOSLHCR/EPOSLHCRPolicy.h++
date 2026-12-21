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

#include "MusAirS/Physics/CRMC/CRMCConcept.h++"
#include "MusAirS/Physics/CRMC/EPOSLHCR/EPOSLHCRService.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <string_view>

namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR {

/// @brief EPOS.LHC-R policy data for the common CRMC hadron physics layer.
struct EPOSLHCRPolicy {
    using Service = EPOSLHCRService;                                      ///< EPOS.LHC-R service type.
    using Variant = EPOSLHCRVariant;                                      ///< EPOS.LHC-R variant type.
    std::string_view name{"EPOS.LHC-R"};                                  ///< EPOS.LHC-R model name.
    std::string_view commandDirectory{"/MusAirS/Physics/CRMC/EPOSLHCR/"}; ///< UI directory of the transition commands.
    double maxEnergy{1e8 * CLHEP::GeV};                                   ///< EPOS.LHC-R maximum energy.
    double defaultTransitionMin{300. * CLHEP::GeV};                       ///< Default lower transition edge.
    double defaultTransitionMax{500. * CLHEP::GeV};                       ///< Default upper transition edge.
};

static_assert(CRMCPolicy<EPOSLHCRPolicy>);

} // namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR
