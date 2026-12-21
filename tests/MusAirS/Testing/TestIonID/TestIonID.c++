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

#include "MusAirS/Physics/CRMC/IonID.h++"
#include "MusAirS/Testing/TestIonID/TestIonID.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"

#include <cstdlib>

namespace MusAirS::Testing {

static_assert(CRMC::IonID::Base() == 1'000'000'000);
static_assert(CRMC::IonID::Encode(1, 2) == 10'020);
static_assert(CRMC::IonID::Decode(10'020).first == 1);
static_assert(CRMC::IonID::Decode(10'020).second == 2);
static_assert(CRMC::IonID::DecodePDG(CRMC::IonID::Base() + CRMC::IonID::Encode(6, 12)).first == 6);
static_assert(CRMC::IonID::DecodePDG(CRMC::IonID::Base() + CRMC::IonID::Encode(6, 12)).second == 12);

TestIonID::TestIonID() :
    Subprogram{"TestIonID", "Test CRMC ion identifier helpers."} {}

auto TestIonID::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("CRMC ion identifier checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
