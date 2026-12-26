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

#include <cstdlib>

namespace MusAirSCRMC::EPOSLHCR {

// clang-format off
Service::Service(Variant variant) :
    fBackend{{static_cast<int>(variant), Configuration::initializationEnergy,
              Configuration::hadronicEventCount, Configuration::crossSectionEventCount,
              Configuration::name, Configuration::environmentScriptName}} {}
// clang-format on

auto Service::ProjectileSupported(int pdgID) const -> bool {
    if (pdgID == 0) [[unlikely]] {
        return false;
    }
    if (std::abs(pdgID) > Nuclide::PDGIonBase()) {
        // Anti-nuclei are not supported by the EPOS.LHC-R integration.
        if (pdgID < 0) [[unlikely]] {
            return false;
        }
        const auto nuclide{Nuclide::FromPDGID(pdgID)};
        if (nuclide.z <= 0 or nuclide.a <= 0 or nuclide.z > nuclide.a or
            nuclide.a > Configuration::maxNucleusMassNumber) [[unlikely]] {
            return false;
        }
        // Positive nuclei up to Configuration::maxNucleusMassNumber are
        // supported for final states; only the light ions in the configuration's
        // table projectile list have a CRMC cross-section table.
    } else {
        // Hadrons cover p/n, pi+/-, K+/- and K0L/K0S. EPOS.LHC-R itself can
        // also handle pi0, K0/anti-K0 and anti-nucleons, but those species are
        // not part of the table/runtime integration.
        constexpr auto pi{211};
        constexpr auto kaon{321};
        constexpr auto kaon0Long{130};
        constexpr auto kaon0Short{310};
        constexpr auto neutron{2112};
        constexpr auto proton{2212};
        const auto supported{
            pdgID == proton or pdgID == neutron or
            pdgID == pi or pdgID == -pi or
            pdgID == kaon or pdgID == -kaon or
            pdgID == kaon0Long or pdgID == kaon0Short};
        if (not supported) {
            return false;
        }
    }
    return fBackend.KnownProjectile(pdgID);
}

} // namespace MusAirSCRMC::EPOSLHCR
