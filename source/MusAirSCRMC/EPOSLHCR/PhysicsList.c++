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

#include "MusAirSCRMC/EPOSLHCR/PhysicsList.h++"

#include "FTFP_BERT.hh"
#include "FTFP_INCLXX.hh"
#include "FTFQGSP_BERT.hh"
#include "QGSP_BERT.hh"
#include "QGSP_INCLXX.hh"

#include "G4PhysListStamper.hh"

namespace MusAirSCRMC::EPOSLHCR::impl {

// G4PhysListRegistry stores a pointer to each stamper, so the stampers must
// have static storage duration for the lifetime of the process.
class PhysicsListRegistration {
private:
    static const G4PhysListStamper<PhysicsList<FTFP_BERT, Variant::Full>> fgFTFPBertFull;
    static const G4PhysListStamper<PhysicsList<FTFP_BERT, Variant::NoHS>> fgFTFPBertNoHS;
    static const G4PhysListStamper<PhysicsList<QGSP_BERT, Variant::Full>> fgQGSPBertFull;
    static const G4PhysListStamper<PhysicsList<QGSP_BERT, Variant::NoHS>> fgQGSPBertNoHS;
    static const G4PhysListStamper<PhysicsList<FTFQGSP_BERT, Variant::Full>> fgFTFQGSPBertFull;
    static const G4PhysListStamper<PhysicsList<FTFQGSP_BERT, Variant::NoHS>> fgFTFQGSPBertNoHS;
    static const G4PhysListStamper<PhysicsList<FTFP_INCLXX, Variant::Full>> fgFTFPInclXXFull;
    static const G4PhysListStamper<PhysicsList<FTFP_INCLXX, Variant::NoHS>> fgFTFPInclXXNoHS;
    static const G4PhysListStamper<PhysicsList<QGSP_INCLXX, Variant::Full>> fgQGSPInclXXFull;
    static const G4PhysListStamper<PhysicsList<QGSP_INCLXX, Variant::NoHS>> fgQGSPInclXXNoHS;
};

const G4PhysListStamper<PhysicsList<FTFP_BERT, Variant::Full>>
    PhysicsListRegistration::fgFTFPBertFull{"EPOS.LHC-R_FTFP_BERT"};
const G4PhysListStamper<PhysicsList<FTFP_BERT, Variant::NoHS>>
    PhysicsListRegistration::fgFTFPBertNoHS{"EPOS.LHC-R-noHS_FTFP_BERT"};
const G4PhysListStamper<PhysicsList<QGSP_BERT, Variant::Full>>
    PhysicsListRegistration::fgQGSPBertFull{"EPOS.LHC-R_QGSP_BERT"};
const G4PhysListStamper<PhysicsList<QGSP_BERT, Variant::NoHS>>
    PhysicsListRegistration::fgQGSPBertNoHS{"EPOS.LHC-R-noHS_QGSP_BERT"};
const G4PhysListStamper<PhysicsList<FTFQGSP_BERT, Variant::Full>>
    PhysicsListRegistration::fgFTFQGSPBertFull{"EPOS.LHC-R_FTFQGSP_BERT"};
const G4PhysListStamper<PhysicsList<FTFQGSP_BERT, Variant::NoHS>>
    PhysicsListRegistration::fgFTFQGSPBertNoHS{"EPOS.LHC-R-noHS_FTFQGSP_BERT"};
const G4PhysListStamper<PhysicsList<FTFP_INCLXX, Variant::Full>>
    PhysicsListRegistration::fgFTFPInclXXFull{"EPOS.LHC-R_FTFP_INCLXX"};
const G4PhysListStamper<PhysicsList<FTFP_INCLXX, Variant::NoHS>>
    PhysicsListRegistration::fgFTFPInclXXNoHS{"EPOS.LHC-R-noHS_FTFP_INCLXX"};
const G4PhysListStamper<PhysicsList<QGSP_INCLXX, Variant::Full>>
    PhysicsListRegistration::fgQGSPInclXXFull{"EPOS.LHC-R_QGSP_INCLXX"};
const G4PhysListStamper<PhysicsList<QGSP_INCLXX, Variant::NoHS>>
    PhysicsListRegistration::fgQGSPInclXXNoHS{"EPOS.LHC-R-noHS_QGSP_INCLXX"};

} // namespace MusAirSCRMC::EPOSLHCR::impl
