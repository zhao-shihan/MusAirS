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

#include "MusAirS/Physics/PhysicsListConfigurator.h++"
#include "MusAirS/Testing/TestPhysicsListConfigurator/TestPhysicsListConfigurator.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4EmParameters.hh"
#include "G4HadronicParameters.hh"
#include "G4VModularPhysicsList.hh"

#include <cmath>
#include <cstdlib>

namespace MusAirS::Testing {

TestPhysicsListConfigurator::TestPhysicsListConfigurator() :
    Subprogram{"TestPhysicsListConfigurator", "Test the common physics-list configuration."} {}

auto TestPhysicsListConfigurator::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;

    FTFP_BERT physicsList{0};
    PhysicsListConfigurator::Apply(physicsList, 0);
    // Reapplying the configuration must not duplicate or lose constructors.
    PhysicsListConfigurator::Apply(physicsList, 0);

    if (physicsList.GetPhysics("G4EmStandard_opt1") == nullptr) {
        Mustard::PrintLn("Expected the EM Opt1 physics constructor.");
        return EXIT_FAILURE;
    }
    if (physicsList.GetPhysics("SpinDecay") == nullptr) {
        Mustard::PrintLn("Expected the SpinDecay physics constructor.");
        return EXIT_FAILURE;
    }
    if (physicsList.GetPhysics("HadronTauDecayPhysics") == nullptr) {
        Mustard::PrintLn("Expected the HadronTauDecayPhysics physics constructor.");
        return EXIT_FAILURE;
    }
    if (physicsList.GetPhysics("HadronDecayMakeSpinPhysics") == nullptr) {
        Mustard::PrintLn("Expected the HadronDecayMakeSpinPhysics physics constructor.");
        return EXIT_FAILURE;
    }
    if (physicsList.GetPhysics("G4GammaLeptoNuclearPhys") == nullptr) {
        Mustard::PrintLn("Expected the G4EmExtraPhysics physics constructor.");
        return EXIT_FAILURE;
    }
    // G4EmExtraPhysics has no public getters for the conversion switches set
    // by PhysicsListConfigurator::Apply, so those values are not asserted here.

    constexpr auto expectedMaxEnergy{1'000'000_GeV};
    if (std::abs(G4HadronicParameters::Instance()->GetMaxEnergy() - expectedMaxEnergy) > 1e-6 * CLHEP::GeV) {
        Mustard::PrintLn("Unexpected hadronic maximum energy.");
        return EXIT_FAILURE;
    }
    if (std::abs(G4EmParameters::Instance()->MaxKinEnergy() - expectedMaxEnergy) > 1e-6 * CLHEP::GeV) {
        Mustard::PrintLn("Unexpected electromagnetic maximum energy.");
        return EXIT_FAILURE;
    }

    Mustard::PrintLn("Physics-list configuration checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
