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

#include "MusAirSCRMC/CRMCService.h++"
#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"
#include "MusAirSCRMC/EPOSLHCR/Variant.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/Testing/TestEPOSLHCRCrossSection/TestEPOSLHCRCrossSection.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleDefinition.hh"
#include "G4Proton.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VUserDetectorConstruction.hh"

#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <utility>

namespace MusAirS::Testing {

namespace {
namespace TestEPOSLHCRCrossSectionSection {

/// @brief Dummy detector with an empty world required to initialize the Geant4 run manager.
class DummyDetectorConstruction : public G4VUserDetectorConstruction {
public:
    auto Construct() -> G4VPhysicalVolume* override;
};

auto DummyDetectorConstruction::Construct() -> G4VPhysicalVolume* {
    const auto solid{new G4Box("world", 1. * m, 1. * m, 1. * m)};
    const auto logical{new G4LogicalVolume(solid, G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic"), "world")};
    return new G4PVPlacement{nullptr, {}, logical, "world", nullptr, false, 0};
}

auto InitializeGeant4() -> std::unique_ptr<G4RunManager> {
    auto runManager{std::make_unique<G4RunManager>()};
    runManager->SetUserInitialization(new DummyDetectorConstruction);
    runManager->SetUserInitialization(new FTFP_BERT);
    runManager->Initialize();
    return runManager;
}

} // namespace TestEPOSLHCRCrossSectionSection
} // namespace

TestEPOSLHCRCrossSection::TestEPOSLHCRCrossSection() :
    Subprogram{"TestEPOSLHCRCrossSection", "Test the EPOS.LHC-R full cross-section service."} {}

auto TestEPOSLHCRCrossSection::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    const auto runManager{TestEPOSLHCRCrossSectionSection::InitializeGeant4()};
    using namespace Mustard::LiteralUnit;

    using MusAirSCRMC::Nuclide;
    using MusAirSCRMC::Projectile;
    using MusAirSCRMC::EPOSLHCR::Configuration;
    MusAirSCRMC::CRMCService service{Configuration::ServiceOptions(MusAirSCRMC::EPOSLHCR::Variant::Full)};
    const Nuclide heaviestNuclide{82, Configuration::maxSupportedNucleusMassNumber};
    const Nuclide tooHeavyNuclide{82, Configuration::maxSupportedNucleusMassNumber + 1};
    const Nuclide lead209Nuclide{82, 209};
    if (service.ProjectileSupported(0) or
        service.ProjectileSupported(111) or
        service.ProjectileSupported(311) or
        service.ProjectileSupported(-311) or
        service.ProjectileSupported(-130) or
        service.ProjectileSupported(-310) or
        service.ProjectileSupported(tooHeavyNuclide.PDGID()) or
        service.ProjectileSupported(-heaviestNuclide.PDGID()) or
        service.ProjectileSupported(Nuclide{1, 1}.PDGID()) or
        service.ProjectileSupported(Nuclide{0, 1}.PDGID()) or
        not service.ProjectileSupported(-2212) or
        not service.ProjectileSupported(-2112) or
        not service.ProjectileSupported(-211) or
        not service.ProjectileSupported(lead209Nuclide.PDGID()) or
        not service.ProjectileSupported(heaviestNuclide.PDGID())) {
        Mustard::PrintLn("The EPOS.LHC-R projectile-support boundary checks are incorrect.");
        return EXIT_FAILURE;
    }

    for (auto&& projectileID : Configuration::supportedHadronProjectiles) {
        if (not service.ProjectileSupported(projectileID)) {
            Mustard::PrintLn("EPOS.LHC-R does not support hadron projectile PDG ID {}.", projectileID);
            return EXIT_FAILURE;
        }
    }
    for (auto&& projectileID : Configuration::projectilesWithCRMCXS) {
        if (not service.ProjectileSupported(projectileID)) {
            Mustard::PrintLn("EPOS.LHC-R does not support projectile PDG ID {} with a CRMC cross-section table.", projectileID);
            return EXIT_FAILURE;
        }
    }

    const auto protonTarget{Projectile::TargetPDGID(1, 1)};
    const auto neutronTarget{Projectile::TargetPDGID(0, 1)};
    const auto nitrogenTarget{Projectile::TargetPDGID(7, 14)};
    if (service.TargetSupported(0) or
        service.TargetSupported(-2212) or
        service.TargetSupported(tooHeavyNuclide.PDGID()) or
        not service.TargetSupported(protonTarget) or
        not service.TargetSupported(neutronTarget) or
        not service.TargetSupported(nitrogenTarget) or
        not service.TargetSupported(heaviestNuclide.PDGID())) {
        Mustard::PrintLn("The EPOS.LHC-R target-support boundary checks are incorrect.");
        return EXIT_FAILURE;
    }
    const auto kineticEnergy{300_GeV};
    constexpr auto reseedSeed{123456789ull};
    const auto protonMomentum{Projectile::MomentumPerNucleon(*G4Proton::Proton(), kineticEnergy)};
    const auto protonID{G4Proton::Proton()->GetPDGEncoding()};
    Mustard::Env::RandomEngine().seed(reseedSeed);
    const auto reseededFirst{service.InelasticCrossSection(protonMomentum, protonID, nitrogenTarget)};
    Mustard::Env::RandomEngine().seed(reseedSeed);
    const auto reseededSecond{service.InelasticCrossSection(protonMomentum, protonID, nitrogenTarget)};
    if (reseededFirst != reseededSecond) {
        Mustard::PrintLn("Reseeding the random engine with the same seed changed the EPOS.LHC-R cross section.");
        return EXIT_FAILURE;
    }
    const std::array<std::pair<const G4ParticleDefinition*, int>, 2> cases{
        {
         {G4Proton::Proton(), protonTarget},
         {G4Proton::Proton(), neutronTarget},
         }
    };
    for (auto&& [particle, target] : cases) {
        const auto crossSection{service.InelasticCrossSection(
            Projectile::MomentumPerNucleon(*particle, kineticEnergy),
            particle->GetPDGEncoding(), target)};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::PrintLn("Invalid EPOS.LHC-R cross section for {}: {} mb.",
                             particle->GetParticleName(), crossSection / CLHEP::millibarn);
            return EXIT_FAILURE;
        }
    }
    for (auto&& projectileID : Configuration::projectilesWithCRMCXS) {
        const auto particle{Projectile::ParticleDefinition(projectileID)};
        if (particle == nullptr) {
            Mustard::PrintLn("No Geant4 particle definition for EPOS.LHC-R projectile PDG ID {}.", projectileID);
            return EXIT_FAILURE;
        }
        const auto crossSection{service.InelasticCrossSection(
            Projectile::MomentumPerNucleon(*particle, kineticEnergy), projectileID, nitrogenTarget)};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::PrintLn("Invalid EPOS.LHC-R cross section for projectile PDG ID {} on nitrogen: {} mb.",
                             projectileID, crossSection / CLHEP::millibarn);
            return EXIT_FAILURE;
        }
    }
    for (auto&& projectileID : std::array{1000060120, -2212, heaviestNuclide.PDGID()}) {
        const auto particle{Projectile::ParticleDefinition(projectileID)};
        if (particle == nullptr) {
            Mustard::PrintLn("No Geant4 particle definition for EPOS.LHC-R fast-cross-section projectile PDG ID {}.", projectileID);
            return EXIT_FAILURE;
        }
        const auto crossSection{service.InelasticCrossSectionFast(
            Projectile::MomentumPerNucleon(*particle, kineticEnergy), projectileID, nitrogenTarget)};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::PrintLn("Invalid EPOS.LHC-R fast cross section for projectile PDG ID {} on nitrogen: {} mb.",
                             projectileID, crossSection / CLHEP::millibarn);
            return EXIT_FAILURE;
        }
    }
    Mustard::PrintLn("EPOS.LHC-R cross-section checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
