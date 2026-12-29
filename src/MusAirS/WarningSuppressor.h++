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

namespace MusAirS {

/// @brief Apply the selected Geant4 exception-warning limits at startup.
///
/// The enabled warnings are selected at build time. The EPOS.LHC-R suppression
/// applies only when the selected physics list contains the EPOS.LHC-R model.
/// Warning limits affect only the messages printed by Geant4; its checks and
/// other actions still run.
class WarningSuppressor : public Mustard::NonconstructibleBase {
public:
    /// @brief Apply the enabled warning suppressions for a physics list.
    /// @param physicsList Physics list selected for the run.
    static auto Apply(const G4VModularPhysicsList& physicsList) -> void;
};

} // namespace MusAirS
