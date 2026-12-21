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

namespace MusAirS::inline Physics::CRMC {

template<CRMCPolicy APolicy, typename ABase, APolicy::Variant AVariant>
PhysicsList<APolicy, ABase, AVariant>::PhysicsList(int verbose) :
    MusAirS::PhysicsList<ABase>{verbose} {
    this->RegisterPhysics(new HadronPhysics<APolicy>{APolicy{}, AVariant, verbose});
}

} // namespace MusAirS::inline Physics::CRMC
