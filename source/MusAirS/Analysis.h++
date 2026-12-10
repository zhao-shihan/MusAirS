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

#include "MusAirS/Action/PrimaryGeneratorAction.h++"
#include "MusAirS/Action/TrackingAction.h++"
#include "MusAirS/Data/PrimaryVertex.h++"
#include "MusAirS/Data/Track.h++"

#include "Mustard/Data/Object/Tuple.h++"
#include "Mustard/Data/Processing/Writer.h++"
#include "Mustard/Memory/Allocator.h++"
#include "Mustard/Simulation/AnalysisBase.h++"

#include "gtl/phmap.hpp"
#include "gtl/vector.hpp"

#include <optional>
#include <unordered_map>

namespace MusAirS {

class Analysis final : public Mustard::Simulation::AnalysisBase<Analysis, "MusAirS"> {
public:
    Analysis();

    auto SubmitPrimaryVertexData(const typename PrimaryGeneratorAction::PrimaryVertexDataType& data) -> void { fPrimaryVertexData = &data; }
    auto SubmitTrackData(typename TrackingAction::TrackDataType& data) -> void { fTrackData = &data; }
    auto AddGroundHitTrackID(int trackID) -> void { fGroundHitTrackIDData.push_back(trackID); }

private:
    auto RunBeginUserAction(int runID) -> void override;
    auto EventEndUserAction() -> void override;
    auto RunEndUserAction(int) -> void override;

    using ReactionChain = gtl::flat_hash_set<int, gtl::Hash<int>, gtl::EqualTo<int>, Mustard::Allocator<int>>;
    using ReactionChainCollection = gtl::flat_hash_map<int, ReactionChain, gtl::Hash<int>, gtl::EqualTo<int>, Mustard::Allocator<std::pair<const int, ReactionChain>>>;
    auto BuildReactionChainCollection() -> ReactionChainCollection;
    auto BuildReactionChainCollectionImpl(int trackID, ReactionChain& chain) -> void;

    auto TrackAt(int trackID) -> Mustard::Data::Tuple<Data::TrackRecord>*;
    auto FillTrack(Mustard::Data::Tuple<Data::Track>& track, int trackID, int eventID) -> void;

private:
    int fCurrentRunID;

    std::optional<Mustard::Data::Writer<Data::PrimaryVertex>> fPrimaryVertexOutput;
    std::unordered_map<int, Mustard::Data::Writer<Data::Track>> fReactionChainOutput;

    const typename PrimaryGeneratorAction::PrimaryVertexDataType* fPrimaryVertexData;
    typename TrackingAction::TrackDataType* fTrackData;
    gtl::vector<int> fGroundHitTrackIDData;
};

} // namespace MusAirS
