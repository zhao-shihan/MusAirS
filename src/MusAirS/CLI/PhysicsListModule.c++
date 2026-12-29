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

#include "MusAirS/CLI/PhysicsListModule.h++"

#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/Geant4X/Utility/ScopedG4coutSilencer.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "G4PhysListFactoryAlt.hh"
#include "G4VModularPhysicsList.hh"

#include "muc/utility"

#include "fmt/format.h"

#include <stdexcept>
#include <string>

namespace MusAirS::CLI {

PhysicsListModule::PhysicsListModule(gsl::not_null<Mustard::CLI::CLI<>*> cli) :
    ModuleBase{cli},
    fPhysicsList{} {
    // EPOS.LHC-R is the project default when CRMC is enabled.
#if MUSAIRS_USE_CRMC
    constexpr auto defaultPhysicsListName{"EPOS.LHC-R_FTFP_BERT"};
#else
    constexpr auto defaultPhysicsListName{"FTFP_BERT"};
#endif
    TheCLI()
        ->add_argument("--physics-list")
        .default_value(std::string{defaultPhysicsListName})
        .required()
        .help("Set the Geant4 physics list used in the simulation.");
}

auto PhysicsListModule::PhysicsList() -> gsl::owner<G4VModularPhysicsList*> {
    if (fPhysicsList != nullptr) {
        return fPhysicsList;
    }

    const auto physicsListName{TheCLI()->get("--physics-list")};
    const G4String physicsList{physicsListName};
    const auto verbose{muc::to_underlying(Mustard::Env::BasicEnv::Instance().VerboseLevel())};
    Mustard::Geant4X::ScopedG4coutSilencer silencer;
    g4alt::G4PhysListFactory physicsListFactory{verbose};

    if (not physicsListFactory.IsReferencePhysList(physicsList)) {
        Mustard::Throw<std::runtime_error>(fmt::format("'{}' is not a registered physics list.", physicsList));
    }

    const auto physicsListObject{physicsListFactory.GetReferencePhysList(physicsList)};
    if (physicsListObject == nullptr) {
        Mustard::Throw<std::runtime_error>(fmt::format("Failed to create physics list '{}'.", physicsList));
    }
    fPhysicsList = physicsListObject;
    return fPhysicsList;
}

} // namespace MusAirS::CLI
