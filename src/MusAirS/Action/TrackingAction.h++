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

#include "MusAirS/Data/Track.h++"

#include "Mustard/Data/Object/Tuple.h++"
#include "Mustard/Env/ObjectRegistry/PassiveSingleton.h++"
#include "Mustard/Memory/Allocator.h++"

#include "G4ThreeVector.hh"
#include "G4UserTrackingAction.hh"

#include "gtl/btree.hpp"
#include "gtl/phmap.hpp"

#include <cstdint>
#include <string>
#include <vector>

class G4VProcess;

namespace MusAirS::inline Action {

class TrackingAction final : public Mustard::Env::PassiveSingleton<TrackingAction>,
                             public G4UserTrackingAction {
public:
    using TrackDataType = gtl::btree_map< // btree_map is more memory-efficient than flat_hash_map, which is essential for large showers.
        int, Mustard::Data::Tuple<Data::TrackRecord>, gtl::Less<int>,
        Mustard::Allocator<std::pair<const int, Mustard::Data::Tuple<Data::TrackRecord>>>>;

public:
    TrackingAction();

    auto PreUserTrackingAction(const G4Track* track) -> void override;
    auto PostUserTrackingAction(const G4Track* track) -> void override;

    auto ClearTrackData() -> void { fTrackData.clear(); }
    auto TrackData() -> auto& { return fTrackData; }

    auto ResetProcessTable() -> void;
    auto ProcessCode(const G4VProcess* process) -> short;
    auto ProcessName(short code) const -> const auto& { return fProcessName[code]; }

    static auto PrimaryCreatorCode() -> short { return 0; }
    static auto GroundHitCode() -> short { return 1; }

private:
    auto UpdateTrackData(const G4Track& track) -> void;

private:
    G4ThreeVector fVertexSigma;
    TrackDataType fTrackData;

    gtl::flat_hash_map<const G4VProcess*, short> fProcessCode;
    std::vector<std::string> fProcessName;
};

} // namespace MusAirS::inline Action
