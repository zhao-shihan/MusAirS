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

#pragma once

#include "MusAirS/Detector/Description/Atmosphere.h++"
#include "MusAirS/Detector/Description/Earth.h++"
#include "MusAirS/Detector/Description/Field.h++"
#include "MusAirS/Detector/Description/World.h++"
#include "MusAirS/Messenger/NumericMessenger.h++"

#include "Mustard/Env/ObjectRegistry/PassiveSingleton.h++"

#include "G4VUserDetectorConstruction.hh"

#include <memory>
#include <tuple>

namespace Mustard::Detector::Definition {
class DefinitionBase;
} // namespace Mustard::Detector::Definition

namespace MusAirS {

inline namespace Action {

class DetectorConstruction final : public Mustard::Env::PassiveSingleton<DetectorConstruction>,
                                   public G4VUserDetectorConstruction {
public:
    DetectorConstruction(bool checkOverlap);

    auto DeltaChord(double val) -> void { fDeltaChord = val; }
    auto DeltaIntersection(double val) -> void { fDeltaIntersection = val; }
    auto DeltaOneStep(double val) -> void { fDeltaOneStep = val; }
    auto MinDriverStep(double val) -> void { fMinDriverStep = val; }

    auto Construct() -> G4VPhysicalVolume* override;

public:
    using ProminentDescription = std::tuple<
        Detector::Description::Atmosphere,
        Detector::Description::Earth,
        Detector::Description::Field,
        Detector::Description::World>;

private:
    bool fCheckOverlap;

    double fDeltaChord;
    double fDeltaIntersection;
    double fDeltaOneStep;
    double fMinDriverStep;

    std::unique_ptr<Mustard::Detector::Definition::DefinitionBase> fWorld;

    NumericMessenger::Register<DetectorConstruction> fNumericMessengerRegister;
};

} // namespace Action

} // namespace MusAirS
