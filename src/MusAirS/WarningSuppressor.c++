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

#include "MusAirS/WarningSuppressor.h++"

#include "Mustard/IO/Print.h++"

#include "G4UImanager.hh"
#include "G4VModularPhysicsList.hh"

#include "gsl/gsl"

#include "fmt/format.h"

#if MUSAIRS_USE_CRMC and MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R
#    include "MusAirSCRMC/EPOSLHCR/Configuration.h++"

#    include "G4String.hh"
#endif

namespace MusAirS {

auto WarningSuppressor::Apply([[maybe_unused]] const G4VModularPhysicsList& physicsList) -> void {
    // These limits only control warning output; Geant4 still performs its checks
    // and actions.
    [[maybe_unused]] constexpr auto suppress{[](gsl::czstring warning) -> void {
        const auto command{fmt::format("/control/exception/maxExceptionWarning {} 0", warning)};
        const auto commandStatus{G4UImanager::GetUIpointer()->ApplyCommand(command.c_str())};
        if (commandStatus != 0) [[unlikely]] {
            Mustard::MasterPrintLn<'W'>(
                "Cannot set the Geant4 {} warning limit (UI command status {}).",
                warning, commandStatus);
        }
    }};
#if MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002
    // Suppress the noisy negative projectile mass-squared warning emitted by
    // G4QGSParticipants. Geant4 clamps the small negative value to zero and
    // continues.
    suppress("HAD_QGSPARTICIPANTS_002");
#endif
#if MUSAIRS_USE_CRMC and MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R
    // EPOS.LHC-R can return a final state with more energy than the initial
    // state; Geant4 reports had012 and re-samples the interaction. Limit the
    // repeated warning only when the selected physics list contains EPOS.
    if (physicsList.GetPhysics(G4String{MusAirSCRMC::EPOSLHCR::Configuration::name}) != nullptr) {
        suppress("had012");
    }
#endif
}

} // namespace MusAirS
