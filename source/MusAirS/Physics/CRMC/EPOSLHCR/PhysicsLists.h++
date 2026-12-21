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

#include "MusAirS/Physics/CRMC/EPOSLHCR/EPOSLHCRPolicy.h++"
#include "MusAirS/Physics/CRMC/PhysicsList.h++"

#include "FTFP_BERT.hh"
#include "FTFP_INCLXX.hh"
#include "FTFQGSP_BERT.hh"
#include "QGSP_BERT.hh"
#include "QGSP_INCLXX.hh"

namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR {

// These public aliases follow the user-specified Geant4 physics-list naming
// convention, an explicit exception to the Mustard type naming rules. The
// registered Geant4 names are the strings in PhysicsLists.c++.

/// @brief Configurable EPOS.LHC-R physics list.
/// @tparam ABase Reference physics list type.
/// @tparam AVariant EPOS.LHC-R model variant.
template<typename ABase, EPOSLHCRVariant AVariant>
using EPOSLHCRPhysicsList = CRMC::PhysicsList<EPOSLHCRPolicy, ABase, AVariant>;

/// @brief EPOS.LHC-R on FTFP_BERT with full hadronic rescattering.
using EPOSLHCR_FTFP_BERT = EPOSLHCRPhysicsList<FTFP_BERT, EPOSLHCRVariant::Full>;
/// @brief EPOS.LHC-R on FTFP_BERT without hadronic rescattering.
using EPOSLHCR_noHadResc_FTFP_BERT = EPOSLHCRPhysicsList<FTFP_BERT, EPOSLHCRVariant::NoHadronicRescattering>;
/// @brief EPOS.LHC-R on QGSP_BERT with full hadronic rescattering.
using EPOSLHCR_QGSP_BERT = EPOSLHCRPhysicsList<QGSP_BERT, EPOSLHCRVariant::Full>;
/// @brief EPOS.LHC-R on QGSP_BERT without hadronic rescattering.
using EPOSLHCR_noHadResc_QGSP_BERT = EPOSLHCRPhysicsList<QGSP_BERT, EPOSLHCRVariant::NoHadronicRescattering>;
/// @brief EPOS.LHC-R on FTFQGSP_BERT with full hadronic rescattering.
using EPOSLHCR_FTFQGSP_BERT = EPOSLHCRPhysicsList<FTFQGSP_BERT, EPOSLHCRVariant::Full>;
/// @brief EPOS.LHC-R on FTFQGSP_BERT without hadronic rescattering.
using EPOSLHCR_noHadResc_FTFQGSP_BERT = EPOSLHCRPhysicsList<FTFQGSP_BERT, EPOSLHCRVariant::NoHadronicRescattering>;
/// @brief EPOS.LHC-R on FTFP_INCLXX with full hadronic rescattering.
using EPOSLHCR_FTFP_INCLXX = EPOSLHCRPhysicsList<FTFP_INCLXX, EPOSLHCRVariant::Full>;
/// @brief EPOS.LHC-R on FTFP_INCLXX without hadronic rescattering.
using EPOSLHCR_noHadResc_FTFP_INCLXX = EPOSLHCRPhysicsList<FTFP_INCLXX, EPOSLHCRVariant::NoHadronicRescattering>;
/// @brief EPOS.LHC-R on QGSP_INCLXX with full hadronic rescattering.
using EPOSLHCR_QGSP_INCLXX = EPOSLHCRPhysicsList<QGSP_INCLXX, EPOSLHCRVariant::Full>;
/// @brief EPOS.LHC-R on QGSP_INCLXX without hadronic rescattering.
using EPOSLHCR_noHadResc_QGSP_INCLXX = EPOSLHCRPhysicsList<QGSP_INCLXX, EPOSLHCRVariant::NoHadronicRescattering>;

} // namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR
