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

namespace MusAirSCRMC {

/// @brief Tag for a CRMC model without physics-list variants.
struct NoVariant {};

/// @brief Geant4 physics list wrapping a Geant4 list with a CRMC model.
///
/// The list derives from the Geant4 list and registers the model's
/// HadronPhysics constructor. The application applies the common MusAirS physics
/// configuration after instantiating it. Model registration code supplies the
/// registered list names.
/// @tparam AConfiguration CRMC model configuration.
/// @tparam ABase Geant4 physics list type.
/// @tparam AVariant Model variant value, or NoVariant{} for a variantless model.
template<CRMCConfiguration AConfiguration, typename ABase, auto AVariant = NoVariant{}>
class PhysicsList : public ABase {
public:
    /// @brief Construct the physics list and register the CRMC model.
    /// @param verbose Geant4 verbose level.
    explicit PhysicsList(int verbose = 0);
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/PhysicsList.inl"
