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

#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"
#include "MusAirSCRMC/EPOSLHCR/Service.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRCrossSection/TestEPOSLHCRCrossSection.h++"

#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Alpha.hh"
#include "G4KaonZeroLong.hh"
#include "G4Neutron.hh"
#include "G4ParticleDefinition.hh"
#include "G4PionPlus.hh"
#include "G4Proton.hh"

#include <array>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace MusAirS::Testing {

TestEPOSLHCRCrossSection::TestEPOSLHCRCrossSection() :
    Subprogram{"TestEPOSLHCRCrossSection", "Test the EPOS.LHC-R full cross-section service."} {}

auto TestEPOSLHCRCrossSection::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    MusAirSCRMC::EPOSLHCR::Service service{MusAirSCRMC::EPOSLHCR::Variant::Full};

    using MusAirSCRMC::Nuclide;
    using MusAirSCRMC::Projectile;
    using MusAirSCRMC::EPOSLHCR::Configuration;
    const Nuclide heavyNuclide{82, 211};
    const Nuclide leadNuclide{82, 208};
    if (service.ProjectileSupported(0) or
        service.ProjectileSupported(-2212) or
        service.ProjectileSupported(-2112) or
        service.ProjectileSupported(111) or
        service.ProjectileSupported(311) or
        service.ProjectileSupported(-311) or
        service.ProjectileSupported(-130) or
        service.ProjectileSupported(-310) or
        service.ProjectileSupported(heavyNuclide.PDGID()) or
        not service.ProjectileSupported(-211) or
        not service.ProjectileSupported(leadNuclide.PDGID())) {
        Mustard::PrintLn("The EPOS.LHC-R projectile-support boundary checks are incorrect.");
        return EXIT_FAILURE;
    }

    // Table projectile IDs are signed PDG IDs for hadrons and Z*10000+A*10 for
    // nuclei; convert nuclei to their PDG ion encoding before querying the service.
    for (auto&& projectileID : Configuration::tableProjectiles) {
        auto pdgID{projectileID};
        if (projectileID >= Nuclide{1, 1}.CRMCID()) {
            pdgID = Nuclide::PDGIonBase() + projectileID;
        }
        if (not service.ProjectileSupported(pdgID)) {
            Mustard::PrintLn("EPOS.LHC-R does not support table projectile CRMC ID {}.", projectileID);
            return EXIT_FAILURE;
        }
    }

    const Nuclide protonTarget{1, 1};
    const Nuclide nitrogenTarget{7, 14};
    const auto kineticEnergy{300_GeV};
    constexpr auto reseedSeed{123456789ull};
    const auto protonMomentum{Projectile::MomentumPerNucleon(*G4Proton::Proton(), kineticEnergy)};
    const auto protonID{Projectile::CRMCID(*G4Proton::Proton())};
    const auto nitrogenID{nitrogenTarget.CRMCID()};
    Mustard::Env::RandomEngine().seed(reseedSeed);
    const auto reseededFirst{service.InelasticCrossSection(protonMomentum, protonID, nitrogenID)};
    Mustard::Env::RandomEngine().seed(reseedSeed);
    const auto reseededSecond{service.InelasticCrossSection(protonMomentum, protonID, nitrogenID)};
    if (reseededFirst != reseededSecond) {
        Mustard::PrintLn("Reseeding the random engine with the same seed changed the EPOS.LHC-R cross section.");
        return EXIT_FAILURE;
    }
    const std::array<std::pair<const G4ParticleDefinition*, Nuclide>, 6> cases{
        {
         {G4Proton::Proton(), protonTarget},
         {G4Proton::Proton(), nitrogenTarget},
         {G4Neutron::Neutron(), nitrogenTarget},
         {G4PionPlus::PionPlus(), nitrogenTarget},
         {G4KaonZeroLong::KaonZeroLong(), nitrogenTarget},
         {G4Alpha::Alpha(), protonTarget},
         }
    };
    for (auto&& [particle, target] : cases) {
        const auto crossSection{service.InelasticCrossSection(
            Projectile::MomentumPerNucleon(*particle, kineticEnergy),
            Projectile::CRMCID(*particle), target.CRMCID())};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::PrintLn("Invalid EPOS.LHC-R cross section for {}: {} mb.",
                             particle->GetParticleName(), crossSection / CLHEP::millibarn);
            return EXIT_FAILURE;
        }
    }

    Mustard::PrintLn("EPOS.LHC-R cross-section checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
