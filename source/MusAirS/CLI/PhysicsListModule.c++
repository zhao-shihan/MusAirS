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
#include "MusAirS/Physics/PhysicsListConfigurator.h++"

#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "G4PhysListFactoryAlt.hh"
#include "G4VModularPhysicsList.hh"

#include "muc/utility"

#include "fmt/format.h"

#include <stdexcept>

namespace MusAirS::CLI {

PhysicsListModule::PhysicsListModule(gsl::not_null<Mustard::CLI::CLI<>*> cli) :
    ModuleBase{cli},
    fPhysicsList{} {
    TheCLI()
        ->add_argument("--physics-list")
#if MUSAIRS_USE_CRMC
        .default_value("EPOS.LHC-R_FTFP_BERT")
#else
        .default_value("FTFP_BERT")
#endif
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
    g4alt::G4PhysListFactory physicsListFactory{verbose};

    if (not physicsListFactory.IsReferencePhysList(physicsList)) {
#if not MUSAIRS_USE_CRMC
        if (physicsList.starts_with("EPOS.LHC-R")) {
            Mustard::Throw<std::runtime_error>(fmt::format(
                "Physics list '{}' requires CRMC support, which is disabled in this build.",
                physicsList));
        }
#endif
        Mustard::Throw<std::runtime_error>(fmt::format(
            "'{}' is not a registered physics list.", physicsList));
    }

    const auto physicsListObject{physicsListFactory.GetReferencePhysList(physicsList)};
    if (physicsListObject == nullptr) {
        Mustard::Throw<std::runtime_error>(fmt::format("Failed to create physics list '{}'.", physicsList));
    }
    fPhysicsList = physicsListObject;
    PhysicsListConfigurator::Apply(*fPhysicsList, verbose);
    return fPhysicsList;
}

} // namespace MusAirS::CLI
