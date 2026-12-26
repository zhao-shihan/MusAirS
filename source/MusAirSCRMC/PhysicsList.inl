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

namespace MusAirSCRMC {

template<CRMCConfiguration AConfiguration, typename ABase, auto AVariant>
PhysicsList<AConfiguration, ABase, AVariant>::PhysicsList(int verbose) :
    ABase{verbose} {
    if constexpr (std::is_same_v<decltype(AVariant), NoVariant>) {
        this->RegisterPhysics(new HadronPhysics<AConfiguration>{verbose});
    } else {
        this->RegisterPhysics(new HadronPhysics<AConfiguration>{AVariant, verbose});
    }
}

} // namespace MusAirSCRMC
