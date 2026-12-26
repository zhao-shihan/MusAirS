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

#include "MusAirS/Detector/Definition/Earth.h++"
#include "MusAirS/Detector/Description/Earth.h++"
#include "MusAirS/Detector/Description/World.h++"

#include "Mustard/Utility/LiteralUnit.h++"

#include "G4Box.hh"
#include "G4GeometryTolerance.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4Transform3D.hh"

namespace MusAirS::Detector::Definition {

auto Earth::Construct(bool checkOverlaps) -> void {
    const auto& earth{Description::Earth::Instance()};
    const auto& world{Description::World::Instance()};

    using namespace Mustard::LiteralUnit::Length;
    using namespace Mustard::LiteralUnit::Density;
    const auto halfThickness{1e3 * G4GeometryTolerance::GetInstance()->GetSurfaceTolerance() + 50_m};
    const auto solid{Make<G4Box>(
        earth.Name(),
        world.Width() / 2,
        world.Width() / 2,
        halfThickness)};
    // Build a solid-density air material explicitly: inheriting G4_AIR's gas
    // state would give the wrong density-effect parameters at 1 g/cm^3. The
    // G4Material defaults keep NTP temperature and pressure.
    const auto air{G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR")};
    const auto earthMaterial(new G4Material{"EarthMaterial", 1_g_cm3, air, kStateSolid});
    const auto logic{Make<G4LogicalVolume>(
        solid,
        earthMaterial,
        earth.Name())};
    Make<G4PVPlacement>(
        G4TranslateZ3D{-halfThickness + earth.GroundAltitude()},
        logic,
        earth.Name(),
        Mother().LogicalVolume(),
        false,
        0,
        checkOverlaps);
}

} // namespace MusAirS::Detector::Definition
