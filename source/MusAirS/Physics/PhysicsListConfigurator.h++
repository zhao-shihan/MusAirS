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

#include "Mustard/Utility/ClassSemanticHelper.h++"

class G4VModularPhysicsList;

namespace MusAirS::inline Physics {

/// @brief Applies the common MusAirS physics configuration to a modular physics list.
///
/// The configuration replaces the electromagnetic constructor with EM Opt1,
/// registers the spin and hadron decay constructors when absent, enables the
/// extra EM conversion processes, and raises the hadronic and EM maximum energy.
/// Reapplying it is safe.
class PhysicsListConfigurator : public Mustard::NonconstructibleBase {
public:
    /// @brief Configure a physics list in place.
    /// @param physicsList Physics list to configure.
    /// @param verbose Geant4 verbose level.
    static auto Apply(G4VModularPhysicsList& physicsList, int verbose) -> void;
};

} // namespace MusAirS::inline Physics
