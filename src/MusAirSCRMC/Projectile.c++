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

#include "G4IonTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"

#include "gsl/gsl"

#include <cstdlib>
#include <limits>

namespace MusAirSCRMC {

auto Projectile::TargetPDGID(int z, int a) -> int {
    Expects((a == 1 and (z == 0 or z == 1)) or (a > 1 and 1 <= z and z <= a));
    if (z == 1 and a == 1) {
        return fgProtonPDGID;
    }
    if (z == 0 and a == 1) {
        return fgNeutronPDGID;
    }
    return Nuclide{z, a}.PDGID();
}

auto Projectile::ParticleDefinition(int pdgID) -> const G4ParticleDefinition* {
    if (pdgID == 0 or pdgID == std::numeric_limits<int>::min()) {
        return nullptr;
    }
    const auto particleTable{G4ParticleTable::GetParticleTable()};
    const auto ionID{std::abs(pdgID)};
    if (ionID < Nuclide::PDGIonBase()) {
        return particleTable->FindParticle(pdgID);
    }
    if (ionID == Nuclide::PDGIonBase()) {
        return nullptr;
    }
    const auto nuclide{Nuclide::FromPDGID(ionID)};
    if (nuclide.a <= 1 or nuclide.z <= 0 or nuclide.z > nuclide.a or
        nuclide.PDGID() != ionID) {
        return nullptr;
    }
    if (const auto particle{particleTable->FindParticle(pdgID)}) {
        return particle;
    }
    if (pdgID < 0) {
        return nullptr;
    }
    const auto ion{particleTable->GetIonTable()->GetIon(nuclide.z, nuclide.a)};
    if (ion != nullptr and ion->GetPDGEncoding() == pdgID) {
        return ion;
    }
    return nullptr;
}

auto Projectile::DecomposeNucleus(int pdgID) -> std::optional<NucleonContent> {
    if (pdgID == std::numeric_limits<int>::min()) {
        return std::nullopt;
    }
    const auto ionID{std::abs(pdgID)};
    if (ionID <= Nuclide::PDGIonBase()) {
        return std::nullopt;
    }
    const auto nuclide{Nuclide::FromPDGID(ionID)};
    if (nuclide.a <= 1 or nuclide.z > nuclide.a or nuclide.PDGID() != ionID) {
        return std::nullopt;
    }
    const auto antiNucleus{pdgID < 0};
    return NucleonContent{
        antiNucleus ? -fgProtonPDGID : fgProtonPDGID,
        antiNucleus ? -fgNeutronPDGID : fgNeutronPDGID,
        nuclide.z,
        nuclide.a - nuclide.z};
}

} // namespace MusAirSCRMC
