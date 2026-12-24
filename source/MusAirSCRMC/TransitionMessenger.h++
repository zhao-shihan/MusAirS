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

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4ApplicationState.hh"
#include "G4String.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIdirectory.hh"
#include "G4UImessenger.hh"

#include "fmt/format.h"

#include <memory>

namespace MusAirSCRMC {

template<CRMCConfiguration AConfiguration>
class HadronPhysics;

/// @brief Geant4 UI messenger for the model/high-energy string transition range.
///
/// The transition lower edge is the minimum energy of the model, and the upper
/// edge is the maximum energy of the replaced high-energy string model.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class TransitionMessenger : public G4UImessenger {
public:
    /// @brief Construct the messenger and register the transition commands.
    /// @param physics Owning CRMC model physics constructor.
    explicit TransitionMessenger(HadronPhysics<AConfiguration>& physics);

    /// @brief Handle a transition command.
    /// @param command Issued command.
    /// @param value Command value string.
    auto SetNewValue(G4UIcommand* command, G4String value) -> void override;

private:
    HadronPhysics<AConfiguration>& fPhysics;                   ///< Owning CRMC model physics constructor.
    std::unique_ptr<G4UIdirectory> fDirectory;                 ///< Transition command directory.
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fTransitionMin; ///< Lower transition edge command.
    std::unique_ptr<G4UIcmdWithADoubleAndUnit> fTransitionMax; ///< Upper transition edge command.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/TransitionMessenger.inl"
