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

#include "MusAirSCRMC/PhysicsList.h++"
#include "MusAirSCRMC/QGSJETIII/Configuration.h++"

namespace MusAirSCRMC::QGSJETIII {

/// @brief Geant4 physics list with the QGSJET-III CRMC hadronic model.
///
/// The list wraps a Geant4 physics list and adds the QGSJET-III hadron
/// physics constructor; the application applies the common MusAirS physics
/// configuration after instantiating it. The registered list names are
/// `QGSJET-III_<list>`.
/// @tparam ABase Geant4 physics list type.
template<typename ABase>
using PhysicsList = MusAirSCRMC::PhysicsList<Configuration, ABase>;

} // namespace MusAirSCRMC::QGSJETIII
