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

#include "MusAirS/Physics/CRMC/EPOSLHCR/PhysicsLists.h++"

#include "G4PhysListStamper.hh"

namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR {

namespace impl {

// Registration objects must have static storage duration for the Geant4
// physics-list registry. Keeping them as static members avoids namespace-scope
// variable definitions; the class itself is implementation detail.
class EPOSLHCRRegistration {
private:
    static const G4PhysListStamper<EPOSLHCR_FTFP_BERT> fgEPOSLHCRFTFPBERT;
    static const G4PhysListStamper<EPOSLHCR_noHadResc_FTFP_BERT> fgEPOSLHCRNoHadRescFTFPBERT;
    static const G4PhysListStamper<EPOSLHCR_QGSP_BERT> fgEPOSLHCRQGSPBERT;
    static const G4PhysListStamper<EPOSLHCR_noHadResc_QGSP_BERT> fgEPOSLHCRNoHadRescQGSPBERT;
    static const G4PhysListStamper<EPOSLHCR_FTFQGSP_BERT> fgEPOSLHCRFTFQGSPBERT;
    static const G4PhysListStamper<EPOSLHCR_noHadResc_FTFQGSP_BERT> fgEPOSLHCRNoHadRescFTFQGSPBERT;
    static const G4PhysListStamper<EPOSLHCR_FTFP_INCLXX> fgEPOSLHCRFTFPINCLXX;
    static const G4PhysListStamper<EPOSLHCR_noHadResc_FTFP_INCLXX> fgEPOSLHCRNoHadRescFTFPINCLXX;
    static const G4PhysListStamper<EPOSLHCR_QGSP_INCLXX> fgEPOSLHCRQGSPINCLXX;
    static const G4PhysListStamper<EPOSLHCR_noHadResc_QGSP_INCLXX> fgEPOSLHCRNoHadRescQGSPINCLXX;
};

const G4PhysListStamper<EPOSLHCR_FTFP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRFTFPBERT{"EPOS.LHC-R_FTFP_BERT"};
const G4PhysListStamper<EPOSLHCR_noHadResc_FTFP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRNoHadRescFTFPBERT{"EPOS.LHC-R-noHadResc_FTFP_BERT"};
const G4PhysListStamper<EPOSLHCR_QGSP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRQGSPBERT{"EPOS.LHC-R_QGSP_BERT"};
const G4PhysListStamper<EPOSLHCR_noHadResc_QGSP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRNoHadRescQGSPBERT{"EPOS.LHC-R-noHadResc_QGSP_BERT"};
const G4PhysListStamper<EPOSLHCR_FTFQGSP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRFTFQGSPBERT{"EPOS.LHC-R_FTFQGSP_BERT"};
const G4PhysListStamper<EPOSLHCR_noHadResc_FTFQGSP_BERT>
    EPOSLHCRRegistration::fgEPOSLHCRNoHadRescFTFQGSPBERT{"EPOS.LHC-R-noHadResc_FTFQGSP_BERT"};
const G4PhysListStamper<EPOSLHCR_FTFP_INCLXX>
    EPOSLHCRRegistration::fgEPOSLHCRFTFPINCLXX{"EPOS.LHC-R_FTFP_INCLXX"};
const G4PhysListStamper<EPOSLHCR_noHadResc_FTFP_INCLXX>
    EPOSLHCRRegistration::fgEPOSLHCRNoHadRescFTFPINCLXX{"EPOS.LHC-R-noHadResc_FTFP_INCLXX"};
const G4PhysListStamper<EPOSLHCR_QGSP_INCLXX>
    EPOSLHCRRegistration::fgEPOSLHCRQGSPINCLXX{"EPOS.LHC-R_QGSP_INCLXX"};
const G4PhysListStamper<EPOSLHCR_noHadResc_QGSP_INCLXX>
    EPOSLHCRRegistration::fgEPOSLHCRNoHadRescQGSPINCLXX{"EPOS.LHC-R-noHadResc_QGSP_INCLXX"};

} // namespace impl

} // namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR
