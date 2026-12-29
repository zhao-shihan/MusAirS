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

#include "MusAirS/Action/TrackingAction.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4Event.hh"
#include "G4EventManager.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"

#include "fmt/format.h"

#include <cmath>
#include <iterator>
#include <limits>
#include <numbers>

namespace MusAirS::inline Action {

TrackingAction::TrackingAction() :
    PassiveSingleton{this},
    G4UserTrackingAction{},
    fVertexSigma{},
    fTrackData{},
    fProcessCode{},
    fProcessName{} {
    ResetProcessTable();
}

auto TrackingAction::PreUserTrackingAction(const G4Track* track) -> void {
    fVertexSigma = track->GetPolarization();
}

auto TrackingAction::PostUserTrackingAction(const G4Track* track) -> void {
    UpdateTrackData(*track);
}

auto TrackingAction::ResetProcessTable() -> void {
    fProcessCode.clear();
    fProcessName = {"|0>", "<0|"};
}

auto TrackingAction::ProcessCode(const G4VProcess* process) -> short {
    if (process == nullptr) {
        return PrimaryCreatorCode();
    }
    if (const auto it{fProcessCode.find(process)};
        it != fProcessCode.end()) [[likely]] {
        return it->second;
    }
    if (ssize(fProcessName) > std::numeric_limits<short>::max()) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.TrackingAction.ProcessTableOverflow",
            "Process table overflow. Too many unique processes.");
    }
    const auto code{static_cast<short>(fProcessName.size())};
    fProcessName.emplace_back(process->GetProcessName());
    fProcessCode.emplace(process, code);
    return code;
}

auto TrackingAction::UpdateTrackData(const G4Track& g4Track) -> void {
    const auto eventID{G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID()};
    const auto trackID{g4Track.GetTrackID()};
    const auto& particle{*g4Track.GetDefinition()};
    const auto& step{*g4Track.GetStep()};
    const auto killerProcess{step.GetPostStepPoint()->GetProcessDefinedStep()};
    if (killerProcess == nullptr) [[unlikely]] {
        Mustard::Geant4X::Exception<JustWarning>(
            "MusAirS.TrackingAction.MissingStepDefiningProcess",
            fmt::format(
                "Event {} track {} (PDG ID: {}) has no step-defining process and is not recorded.",
                eventID, trackID, particle.GetPDGEncoding()));
        return;
    }

    const auto creatorProcess{g4Track.GetCreatorProcess()};
    const auto vertexEk{g4Track.GetVertexKineticEnergy()};
    const auto vertexMomentum{g4Track.GetVertexMomentumDirection() * std::sqrt(vertexEk * (vertexEk + 2 * particle.GetPDGMass()))};
    auto momentumDirection{g4Track.GetMomentumDirection()}; // usually normalized; a few processes (e.g. G4GammaConversionToMuons) reset it to zero
    if (momentumDirection.mag2() == 0) [[unlikely]] {
        momentumDirection = step.GetPreStepPoint()->GetMomentumDirection();
    }

    // Records are keyed by track ID, so a track killed before it is tracked
    // (for instance by the stacking action) simply has no record.
    const auto [it, inserted]{fTrackData.try_emplace(trackID)};
    if (not inserted) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(
            "MusAirS.TrackingAction.DuplicateTrack",
            fmt::format("Track {} appeared twice. This should not happen.", trackID));
        return;
    }
    auto& track{it->second};

    F<"ParTrkID">(track) = creatorProcess ? g4Track.GetParentID() : -1;
    F<"CreatProc">(track) = ProcessCode(creatorProcess);
    F<"PDGID">(track) = particle.GetPDGEncoding();
    F<"t0">(track) = g4Track.GetGlobalTime() - g4Track.GetLocalTime();
    F<"x0">(track) = g4Track.GetVertexPosition();
    F<"Ek0">(track) = vertexEk;
    F<"p0">(track) = vertexMomentum;
    F<"Sigma0">(track) = fVertexSigma;
    F<"Helicity0">(track) = g4Track.GetVertexMomentumDirection() * fVertexSigma;
    F<"t">(track) = g4Track.GetGlobalTime();
    F<"x">(track) = g4Track.GetPosition();
    F<"Ek">(track) = g4Track.GetKineticEnergy();
    F<"p">(track) = g4Track.GetMomentum();
    F<"Sigma">(track) = g4Track.GetPolarization();
    F<"Helicity">(track) = momentumDirection * g4Track.GetPolarization();
    F<"Zenith">(track) = -momentumDirection.z();
    F<"phi">(track) = std::atan2(momentumDirection.x(), momentumDirection.y()) + std::numbers::pi;
    F<"TrkLen">(track) = g4Track.GetTrackLength();
    F<"KillProc">(track) = ProcessCode(killerProcess); // if killed at the ground, will be <0| in event end analysis
    F<"Weight">(track) = g4Track.GetWeight();
}

} // namespace MusAirS::inline Action
