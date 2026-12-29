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

#include "MusAirS/Action/PrimaryGeneratorAction.h++"
#include "MusAirS/Action/TrackingAction.h++"
#include "MusAirS/Analysis.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4Event.hh"
#include "G4EventManager.hh"

#include "fmt/format.h"

#include <algorithm>

namespace MusAirS {

Analysis::Analysis() :
    AnalysisBase{this},
    fCurrentRunID{},
    fPrimaryVertexWriter{},
    fReactionChainWriter{},
    fPrimaryVertexData{},
    fTrackData{},
    fGroundHitTrackIDData{} {}

auto Analysis::RunBeginUserAction(int runID) -> void {
    fCurrentRunID = runID;
    if (PrimaryGeneratorAction::Instance().SavePrimaryVertexData()) {
        fPrimaryVertexWriter.emplace(fmt::format("G4Run{}-PrimaryVertex", runID));
    }
}

auto Analysis::EventEndUserAction() -> void {
    if (fPrimaryVertexWriter) {
        fPrimaryVertexWriter->Fill(*fPrimaryVertexData);
    }
    const auto eventID{G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID()};
    for (auto&& [pdgID, chain] : BuildReactionChainCollection()) {
        auto it{fReactionChainWriter.try_emplace(pdgID, fmt::format("G4Run{}-ReactionChain({})", fCurrentRunID, pdgID)).first};
        auto& output{it->second};
        // Sort by track ID so that the parents always precede their children
        // and the output does not depend on the hash container's iteration order
        gtl::vector<int> sorted(chain.begin(), chain.end());
        std::ranges::sort(sorted);
        // The writer copies each entry into its own buffers, so one tuple is
        // reused instead of materializing every entry of the chain at once
        Mustard::Data::Tuple<Data::Track> track;
        for (const auto trackID : sorted) {
            FillTrack(track, trackID, eventID);
            output.Fill(track);
        }
    }
    fPrimaryVertexData = {};
    fTrackData = {};
    fGroundHitTrackIDData = {};
}

auto Analysis::RunEndUserAction(int) -> void {
    // Writing is handled by the writers' destructors, so destroy them here,
    // before the analysis base closes the output file.
    fPrimaryVertexWriter.reset();
    fReactionChainWriter.clear();
}

auto Analysis::BuildReactionChainCollection() -> ReactionChainCollection {
    ReactionChainCollection chain;
    for (auto trackID : fGroundHitTrackIDData) {
        const auto track{TrackAt(trackID)};
        if (track == nullptr) [[unlikely]] {
            Mustard::Geant4X::Exception<FatalException>(
                "MusAirS.Analysis.GroundHitTrackNotFound",
                fmt::format("Run {}: ground hit track {} is not in the track data.", fCurrentRunID, trackID));
            continue;
        }
        F<"KillProc">(*track) = TrackingAction::GroundHitCode(); // track is killed at the ground
        BuildReactionChainCollectionImpl(trackID, chain[F<"PDGID">(*track)]);
    }
    return chain;
}

auto Analysis::BuildReactionChainCollectionImpl(int trackID, ReactionChain& chain) -> void {
    const auto track{TrackAt(trackID)};
    if (track == nullptr) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.Analysis.TrackNotFound",
            fmt::format("Run {}: track {} is not in the track data.", fCurrentRunID, trackID));
        return;
    }
    if (const auto parTrkID{F<"ParTrkID">(*track)};
        parTrkID != -1) {
        if (TrackAt(parTrkID) == nullptr) [[unlikely]] {
            Mustard::Geant4X::Exception<FatalException>(
                "MusAirS.Analysis.ParentTrackNotFound",
                fmt::format(
                    "Run {}: parent track {} of track {} is not in the track data.",
                    fCurrentRunID, *parTrkID, trackID));
            return;
        }
        // Trace recursively
        BuildReactionChainCollectionImpl(parTrkID, chain);
    }
    // Insert into reaction chain
    chain.emplace(trackID);
}

auto Analysis::TrackAt(int trackID) -> Mustard::Data::Tuple<Data::TrackRecord>* {
    const auto it{fTrackData->find(trackID)};
    return it == fTrackData->end() ? nullptr : &it->second;
}

auto Analysis::FillTrack(Mustard::Data::Tuple<Data::Track>& track, int trackID, int eventID) -> void {
    const auto& record{*TrackAt(trackID)};
    const auto parTrkID{F<"ParTrkID">(record)};
    const auto parent{parTrkID == -1 ? nullptr : TrackAt(parTrkID)};
    const auto& trackingAction{TrackingAction::Instance()};

    F<"EvtID">(track) = eventID;
    F<"ParTrkID">(track) = parTrkID;
    F<"ParPDGID">(track) = parent ? *F<"PDGID">(*parent) : 0;
    F<"CreatProc">(track) = trackingAction.ProcessName(F<"CreatProc">(record));
    F<"TrkID">(track) = trackID;
    F<"PDGID">(track) = F<"PDGID">(record);
    F<"t0">(track) = F<"t0">(record);
    F<"x0">(track) = F<"x0">(record);
    F<"Ek0">(track) = F<"Ek0">(record);
    F<"p0">(track) = F<"p0">(record);
    F<"Sigma0">(track) = F<"Sigma0">(record);
    F<"Helicity0">(track) = F<"Helicity0">(record);
    F<"t">(track) = F<"t">(record);
    F<"x">(track) = F<"x">(record);
    F<"Ek">(track) = F<"Ek">(record);
    F<"p">(track) = F<"p">(record);
    F<"Sigma">(track) = F<"Sigma">(record);
    F<"Helicity">(track) = F<"Helicity">(record);
    F<"Zenith">(track) = F<"Zenith">(record);
    F<"phi">(track) = F<"phi">(record);
    F<"TrkLen">(track) = F<"TrkLen">(record);
    F<"KillProc">(track) = trackingAction.ProcessName(F<"KillProc">(record));
    F<"Weight">(track) = F<"Weight">(record);
}

} // namespace MusAirS
