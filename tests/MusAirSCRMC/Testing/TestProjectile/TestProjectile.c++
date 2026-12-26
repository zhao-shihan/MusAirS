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

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4Alpha.hh"
#include "G4AntiNeutron.hh"
#include "G4AntiProton.hh"
#include "G4Deuteron.hh"
#include "G4DynamicParticle.hh"
#include "G4He3.hh"
#include "G4KaonMinus.hh"
#include "G4KaonPlus.hh"
#include "G4KaonZeroLong.hh"
#include "G4KaonZeroShort.hh"
#include "G4Neutron.hh"
#include "G4ParticleDefinition.hh"
#include "G4PionMinus.hh"
#include "G4PionPlus.hh"
#include "G4Proton.hh"
#include "G4ThreeVector.hh"
#include "G4Triton.hh"

#include <cmath>
#include <cstdlib>

namespace MusAirS::Testing {

namespace {
namespace TestProjectileSection {

auto IsClose(double actual, double expected, double relativeTolerance) -> bool {
    return std::abs(actual - expected) <= relativeTolerance * std::abs(expected);
}

} // namespace TestProjectileSection
} // namespace

TestProjectile::TestProjectile() :
    Subprogram{"TestProjectile", "Test CRMC projectile helper units and identifiers."} {}

auto TestProjectile::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;

    using MusAirSCRMC::Nuclide;
    using MusAirSCRMC::Projectile;
    using TestProjectileSection::IsClose;

    const auto proton{G4Proton::Proton()};
    const auto neutron{G4Neutron::Neutron()};
    const auto alpha{G4Alpha::Alpha()};
    if (Projectile::CRMCID(*proton) != 2212 or
        Projectile::CRMCID(*neutron) != 2112 or
        Projectile::CRMCID(*G4PionPlus::PionPlus()) != 211 or
        Projectile::CRMCID(*G4PionMinus::PionMinus()) != -211 or
        Projectile::CRMCID(*G4KaonPlus::KaonPlus()) != 321 or
        Projectile::CRMCID(*G4KaonMinus::KaonMinus()) != -321 or
        Projectile::CRMCID(*G4KaonZeroLong::KaonZeroLong()) != 130 or
        Projectile::CRMCID(*G4KaonZeroShort::KaonZeroShort()) != 310 or
        Projectile::CRMCID(*G4Deuteron::Deuteron()) != Nuclide{1, 2}.CRMCID() or
        Projectile::CRMCID(*G4Triton::Triton()) != Nuclide{1, 3}.CRMCID() or
        Projectile::CRMCID(*G4He3::He3()) != Nuclide{2, 3}.CRMCID() or
        Projectile::CRMCID(*alpha) != Nuclide{2, 4}.CRMCID() or
        Projectile::CRMCID(*G4AntiProton::AntiProton()) != -2212 or
        Projectile::CRMCID(*G4AntiNeutron::AntiNeutron()) != -2112) {
        Mustard::PrintLn("Unexpected CRMC projectile identifier mapping.");
        return EXIT_FAILURE;
    }

    if (Projectile::MassNumber(*proton) != 1 or
        Projectile::MassNumber(*G4Deuteron::Deuteron()) != 2 or
        Projectile::MassNumber(*G4Triton::Triton()) != 3 or
        Projectile::MassNumber(*G4He3::He3()) != 3 or
        Projectile::MassNumber(*alpha) != 4) {
        Mustard::PrintLn("Unexpected CRMC projectile mass number.");
        return EXIT_FAILURE;
    }
    if (not IsClose(Projectile::MassPerNucleon(*proton), 0.938272046_GeV, 1e-6) or
        not IsClose(Projectile::MassPerNucleon(*alpha), 3.727379_GeV / 4., 1e-6)) {
        Mustard::PrintLn("Unexpected CRMC projectile mass per nucleon in Geant4 units.");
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

    Mustard::PrintLn("CRMC projectile helper checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
