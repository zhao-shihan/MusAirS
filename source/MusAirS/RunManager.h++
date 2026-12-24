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

#include "Mustard/Geant4X/Run/MPIRunManager.h++"

namespace MusAirS {

/// @brief MusAirS run manager.
///
/// Reapplies the MusAirS cuts after the reference physics list has set its own
/// cuts, and mutes the physics-table build output below the informative
/// verbosity level.
class RunManager : public Mustard::Geant4X::MPIRunManager {
public:
    auto Initialize() -> void override;
    auto RunInitialization() -> void override;
};

} // namespace MusAirS
