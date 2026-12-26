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

#include "MusAirSCRMC/QGSJETIII/PhysicsList.h++"

#include "FTFP_BERT.hh"
#include "FTFP_INCLXX.hh"
#include "FTFQGSP_BERT.hh"
#include "QGSP_BERT.hh"
#include "QGSP_INCLXX.hh"

#include "G4PhysListStamper.hh"

namespace MusAirSCRMC::QGSJETIII::impl {

// G4PhysListRegistry stores a pointer to each stamper, so the stampers must
// have static storage duration for the lifetime of the process.
class PhysicsListRegistration {
private:
    static const G4PhysListStamper<PhysicsList<FTFP_BERT>> fgFTFPBert;
    static const G4PhysListStamper<PhysicsList<QGSP_BERT>> fgQGSPBert;
    static const G4PhysListStamper<PhysicsList<FTFQGSP_BERT>> fgFTFQGSPBert;
    static const G4PhysListStamper<PhysicsList<FTFP_INCLXX>> fgFTFPInclXX;
    static const G4PhysListStamper<PhysicsList<QGSP_INCLXX>> fgQGSPInclXX;
};

const G4PhysListStamper<PhysicsList<FTFP_BERT>>
    PhysicsListRegistration::fgFTFPBert{"QGSJET-III_FTFP_BERT"};
const G4PhysListStamper<PhysicsList<QGSP_BERT>>
    PhysicsListRegistration::fgQGSPBert{"QGSJET-III_QGSP_BERT"};
const G4PhysListStamper<PhysicsList<FTFQGSP_BERT>>
    PhysicsListRegistration::fgFTFQGSPBert{"QGSJET-III_FTFQGSP_BERT"};
const G4PhysListStamper<PhysicsList<FTFP_INCLXX>>
    PhysicsListRegistration::fgFTFPInclXX{"QGSJET-III_FTFP_INCLXX"};
const G4PhysListStamper<PhysicsList<QGSP_INCLXX>>
    PhysicsListRegistration::fgQGSPInclXX{"QGSJET-III_QGSP_INCLXX"};

} // namespace MusAirSCRMC::QGSJETIII::impl
