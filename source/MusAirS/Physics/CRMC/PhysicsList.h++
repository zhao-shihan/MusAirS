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
#include "MusAirS/Physics/CRMC/HadronPhysics.h++"
#include "MusAirS/Physics/PhysicsList.h++"

namespace MusAirS::inline Physics::CRMC {

/// @brief Mixin adding a CRMC model to a MusAirS-configured physics list.
/// @tparam APolicy CRMC model policy.
/// @tparam ABase Reference physics list type.
/// @tparam AVariant Model variant.
template<CRMCPolicy APolicy, typename ABase, APolicy::Variant AVariant>
class PhysicsList : public MusAirS::PhysicsList<ABase> {
public:
    /// @brief Construct the configured physics list and register the CRMC model.
    /// @param verbose Geant4 verbose level.
    explicit PhysicsList(int verbose = 0);
};

} // namespace MusAirS::inline Physics::CRMC

#include "MusAirS/Physics/CRMC/PhysicsList.inl"
