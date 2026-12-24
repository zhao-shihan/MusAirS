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

#include "MusAirS/Testing/TestCrossSectionTable/TestCrossSectionTable.h++"
#include "MusAirS/Testing/TestEPOSLHCRConfiguration/TestEPOSLHCRConfiguration.h++"
#include "MusAirS/Testing/TestNuclide/TestNuclide.h++"
#include "MusAirS/Testing/TestPhysicsListConfigurator/TestPhysicsListConfigurator.h++"
#include "MusAirS/Testing/TestProjectile/TestProjectile.h++"

#if MUSAIRS_USE_CRMC
#    include "MusAirS/Testing/TestEPOSLHCRCrossSection/TestEPOSLHCRCrossSection.h++"
#endif

#include "Mustard/Application/SubprogramLauncher.h++"

auto main(int argc, char* argv[]) -> int {
    Mustard::Application::SubprogramLauncher launcher;
    launcher.AddSubprogram<MusAirS::Testing::TestNuclide>();
    launcher.AddSubprogram<MusAirS::Testing::TestEPOSLHCRConfiguration>();
    launcher.AddSubprogram<MusAirS::Testing::TestPhysicsListConfigurator>();
    launcher.AddSubprogram<MusAirS::Testing::TestCrossSectionTable>();
    launcher.AddSubprogram<MusAirS::Testing::TestProjectile>();
#if MUSAIRS_USE_CRMC
    launcher.AddSubprogram<MusAirS::Testing::TestEPOSLHCRCrossSection>();
#endif
    return launcher.Launch(argc, argv);
}
