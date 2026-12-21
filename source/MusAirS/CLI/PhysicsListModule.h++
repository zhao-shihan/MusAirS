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

#include "Mustard/CLI/CLI.h++"
#include "Mustard/CLI/Module/ModuleBase.h++"

#include "G4VModularPhysicsList.hh"

#include "gsl/gsl"

namespace MusAirS::CLI {

/// @brief CLI module for selecting a Geant4 physics list.
///
/// Registers --physics-list and resolves both standard reference lists and
/// physics lists registered in Geant4's registry, such as the MusAirS EPOS.LHC-R
/// lists. The selected list is configured with the common MusAirS physics
/// configuration.
class PhysicsListModule : public Mustard::CLI::ModuleBase {
public:
    /// @brief Construct the module and register --physics-list.
    /// @param cli Owning CLI instance.
    explicit PhysicsListModule(gsl::not_null<Mustard::CLI::CLI<>*> cli);

    /// @brief Get or create the selected physics list.
    ///
    /// The result is cached; subsequent calls return the same pointer.
    /// Ownership is transferred to the caller, normally forwarded to
    /// G4RunManager.
    ///
    /// @return Owning pointer to the constructed physics list.
    /// @throws std::runtime_error if the selected name cannot be instantiated.
    auto PhysicsList() -> gsl::owner<G4VModularPhysicsList*>;

private:
    G4VModularPhysicsList* fPhysicsList; ///< Non-owning cache of the physics list, or nullptr if not yet created.
};

} // namespace MusAirS::CLI
