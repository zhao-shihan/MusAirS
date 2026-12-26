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

#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Testing/TestNuclide/TestNuclide.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"

#include <cstdlib>

namespace MusAirS::Testing {

using MusAirSCRMC::Nuclide;

static_assert(Nuclide::PDGIonBase() == 1'000'000'000);
static_assert(Nuclide{1, 2}.CRMCID() == 10'020);
static_assert(Nuclide::FromCRMCID(10'020).z == 1);
static_assert(Nuclide::FromCRMCID(10'020).a == 2);
static_assert(Nuclide::FromPDGID(Nuclide::PDGIonBase() + Nuclide{6, 12}.CRMCID()).z == 6);
static_assert(Nuclide::FromPDGID(Nuclide::PDGIonBase() + Nuclide{6, 12}.CRMCID()).a == 12);
static_assert(Nuclide{6, 12}.PDGID() == Nuclide::PDGIonBase() + 60'120);

TestNuclide::TestNuclide() :
    Subprogram{"TestNuclide", "Test nuclide identifier helpers."} {}

auto TestNuclide::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("Nuclide identifier checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
