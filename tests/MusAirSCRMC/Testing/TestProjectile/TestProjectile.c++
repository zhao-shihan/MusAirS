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
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/Testing/TestProjectile/TestProjectile.h++"

#include "FTFP_BERT.hh"
#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4Alpha.hh"
#include "G4Box.hh"
#include "G4Deuteron.hh"
#include "G4DynamicParticle.hh"
#include "G4He3.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleDefinition.hh"
#include "G4Proton.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Triton.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VUserDetectorConstruction.hh"

#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>

namespace MusAirS::Testing {

namespace {
namespace TestProjectileSection {

/// @brief Dummy detector with an empty world required to initialize the Geant4 run manager.
class ParticleTableDummyDetectorConstruction : public G4VUserDetectorConstruction {
public:
    auto Construct() -> G4VPhysicalVolume* override;
};

auto ParticleTableDummyDetectorConstruction::Construct() -> G4VPhysicalVolume* {
    const auto solid{new G4Box("world", 1. * m, 1. * m, 1. * m)};
    const auto logical{new G4LogicalVolume(solid, G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic"), "world")};
    return new G4PVPlacement{nullptr, {}, logical, "world", nullptr, false, 0};
}

auto InitializeParticleTable() -> std::unique_ptr<G4RunManager> {
    auto runManager{std::make_unique<G4RunManager>()};
    runManager->SetUserInitialization(new ParticleTableDummyDetectorConstruction);
    runManager->SetUserInitialization(new FTFP_BERT);
    runManager->Initialize();
    return runManager;
}

auto IsClose(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

} // namespace TestProjectileSection
} // namespace

TestProjectile::TestProjectile() :
    Subprogram{"TestProjectile", "Test projectile helpers and canonical PDG identifiers."} {}

auto TestProjectile::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    const auto runManager{TestProjectileSection::InitializeParticleTable()};

    using MusAirSCRMC::Nuclide;
    using MusAirSCRMC::Projectile;
    using TestProjectileSection::IsClose;

    const auto proton{G4Proton::Proton()};
    const auto deuteron{G4Deuteron::Deuteron()};
    const auto triton{G4Triton::Triton()};
    const auto he3{G4He3::He3()};
    const auto alpha{G4Alpha::Alpha()};
    constexpr int deuteronID{
        Nuclide{1, 2}
            .PDGID()
    };
    constexpr int tritonID{
        Nuclide{1, 3}
            .PDGID()
    };
    constexpr int he3ID{
        Nuclide{2, 3}
            .PDGID()
    };
    constexpr int alphaID{
        Nuclide{2, 4}
            .PDGID()
    };

    if (Projectile::TargetPDGID(1, 1) != 2212 or
        Projectile::TargetPDGID(0, 1) != 2112 or
        Projectile::TargetPDGID(1, 2) != deuteronID or
        Projectile::TargetPDGID(7, 14) != Nuclide{7, 14}.PDGID() or
        Projectile::TargetPDGID(2, 4) != alphaID) {
        Mustard::PrintLn("Unexpected canonical target PDG identifier.");
        return EXIT_FAILURE;
    }

    const std::array<int, 12> projectileIDs{
        -321, -211, 130, 211, 310, 321, 2112, 2212,
        deuteronID, tritonID, he3ID, alphaID};
    for (auto&& id : projectileIDs) {
        const auto definition{Projectile::ParticleDefinition(id)};
        if (definition == nullptr or definition->GetPDGEncoding() != id) {
            Mustard::PrintLn("No matching Geant4 particle definition for PDG ID {}.", id);
            return EXIT_FAILURE;
        }
    }
    const std::array<int, 2> heavyIonIDs{
        Nuclide{6, 12}
            .PDGID(),
        Nuclide{7, 14}
            .PDGID()
    };
    for (auto&& ionID : heavyIonIDs) {
        const auto definition{Projectile::ParticleDefinition(ionID)};
        if (definition == nullptr or definition->GetPDGEncoding() != ionID) {
            Mustard::PrintLn("No matching Geant4 ion definition for PDG ID {}.", ionID);
            return EXIT_FAILURE;
        }
    }
    if (Projectile::ParticleDefinition(0) != nullptr or
        Projectile::ParticleDefinition(10'020) != nullptr or
        Projectile::ParticleDefinition(Nuclide{0, 1}.PDGID()) != nullptr or
        Projectile::ParticleDefinition(Nuclide{1, 1}.PDGID()) != nullptr or
        Projectile::ParticleDefinition(123'456'789) != nullptr) {
        Mustard::PrintLn("Unexpected Geant4 particle definition for an invalid or non-canonical PDG ID.");
        return EXIT_FAILURE;
    }

    if (Projectile::MassNumber(*proton) != 1 or
        Projectile::MassNumber(*deuteron) != 2 or
        Projectile::MassNumber(*triton) != 3 or
        Projectile::MassNumber(*he3) != 3 or
        Projectile::MassNumber(*alpha) != 4) {
        Mustard::PrintLn("Unexpected projectile mass number.");
        return EXIT_FAILURE;
    }
    if (not IsClose(Projectile::MassPerNucleon(*proton), 0.938272046_GeV, 1e-6) or
        not IsClose(Projectile::MassPerNucleon(*alpha), 3.727379_GeV / 4., 1e-6)) {
        Mustard::PrintLn("Unexpected projectile mass per nucleon in Geant4 units.");
        return EXIT_FAILURE;
    }

    const G4ThreeVector direction{0., 0., 1.};
    const G4DynamicParticle protonProjectile{proton, direction, 300_GeV};
    const G4DynamicParticle alphaProjectile{alpha, direction, 1600_GeV};
    if (not IsClose(Projectile::KineticEnergyPerNucleon(protonProjectile), 300_GeV, 1e-12) or
        not IsClose(Projectile::KineticEnergyPerNucleon(alphaProjectile), 400_GeV, 1e-12)) {
        Mustard::PrintLn("Unexpected projectile kinetic energy per nucleon.");
        return EXIT_FAILURE;
    }
    if (not IsClose(Projectile::MomentumPerNucleon(*proton, 300_GeV),
                    300.936809_GeV, 1e-5) or
        not IsClose(Projectile::MomentumPerNucleon(*alpha, 400_GeV),
                    400.930762_GeV, 1e-5) or
        not IsClose(Projectile::MomentumPerNucleon(Projectile::MassPerNucleon(*alpha), 400_GeV),
                    400.930762_GeV, 1e-5)) {
        Mustard::PrintLn("Unexpected projectile momentum per nucleon in Geant4 units.");
        return EXIT_FAILURE;
    }

    Mustard::PrintLn("Projectile helper checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
