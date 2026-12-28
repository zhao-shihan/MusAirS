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

#include "MusAirSCRMC/Testing/TestCRMCQuiet/TestCRMCQuiet.h++"
#include "MusAirSCRMC/Testing/TestCRMCUnifiedRNG/TestCRMCUnifiedRNG.h++"
#include "MusAirSCRMC/Testing/TestCrossSectionTable/TestCrossSectionTable.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRConfiguration/TestEPOSLHCRConfiguration.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRCrossSection/TestEPOSLHCRCrossSection.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRHadronPhysicsTransition/TestEPOSLHCRHadronPhysicsTransition.h++"
#include "MusAirSCRMC/Testing/TestHadronPhysicsTransition/TestHadronPhysicsTransition.h++"
#include "MusAirSCRMC/Testing/TestInelasticCrossSectionDataSet/TestInelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Testing/TestIonInelasticCrossSectionDataSet/TestIonInelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Testing/TestNuclide/TestNuclide.h++"
#include "MusAirSCRMC/Testing/TestProductionCrossSectionTables/TestProductionCrossSectionTables.h++"
#include "MusAirSCRMC/Testing/TestProjectile/TestProjectile.h++"
#include "MusAirSCRMC/Testing/TestQGSJETIIIConfiguration/TestQGSJETIIIConfiguration.h++"
#include "MusAirSCRMC/Testing/TestQGSJETIIICrossSection/TestQGSJETIIICrossSection.h++"
#include "MusAirSCRMC/Testing/TestXSTableWriter/TestXSTableWriter.h++"

#include "Mustard/Application/SubprogramLauncher.h++"

auto main(int argc, char* argv[]) -> int {
    Mustard::Application::SubprogramLauncher launcher;
    launcher.AddSubprogram<MusAirS::Testing::TestCRMCQuiet>();
    launcher.AddSubprogram<MusAirS::Testing::TestCRMCUnifiedRNG>();
    launcher.AddSubprogram<MusAirS::Testing::TestNuclide>();
    launcher.AddSubprogram<MusAirS::Testing::TestProjectile>();
    launcher.AddSubprogram<MusAirS::Testing::TestCrossSectionTable>();
    launcher.AddSubprogram<MusAirS::Testing::TestQGSJETIIIConfiguration>();
    launcher.AddSubprogram<MusAirS::Testing::TestQGSJETIIICrossSection>();
    launcher.AddSubprogram<MusAirS::Testing::TestEPOSLHCRConfiguration>();
    launcher.AddSubprogram<MusAirS::Testing::TestEPOSLHCRCrossSection>();
    launcher.AddSubprogram<MusAirS::Testing::TestEPOSLHCRHadronPhysicsTransition>();
    launcher.AddSubprogram<MusAirS::Testing::TestHadronPhysicsTransition>();
    launcher.AddSubprogram<MusAirS::Testing::TestInelasticCrossSectionDataSet>();
    launcher.AddSubprogram<MusAirS::Testing::TestIonInelasticCrossSectionDataSet>();
    launcher.AddSubprogram<MusAirS::Testing::TestProductionCrossSectionTables>();
    launcher.AddSubprogram<MusAirS::Testing::TestXSTableWriter>();
    return launcher.Launch(argc, argv);
}
