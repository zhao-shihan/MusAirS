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

#include "Mustard/Data/Model.h++"
#include "Mustard/Data/Object/Field.h++"

#include "muc/array"

#include <cstdint>
#include <string>

namespace MusAirS::Data {

/// @brief State of a track at its creation, shared by Track and TrackRecord.
struct TrackInitialState final
    : Mustard::Data::Model<
          Mustard::Data::Field<float, "t0", float, "[ns] Initial time">,
          Mustard::Data::Field<muc::array3f, "x0", muc::array3f, "[mm] Initial position">,
          Mustard::Data::Field<float, "Ek0", float, "[MeV] Initial kinetic energy">,
          Mustard::Data::Field<muc::array3f, "p0", muc::array3f, "[MeV/c] Initial momentum">,
          Mustard::Data::Field<muc::array3f, "Sigma0", muc::array3f, "Initial spin direction">,
          Mustard::Data::Field<float, "Helicity0", float, "Initial helicity">> {};

/// @brief State of a track at its end, shared by Track and TrackRecord.
struct TrackFinalState final
    : Mustard::Data::Model<
          Mustard::Data::Field<float, "t", float, "[ns] Final time">,
          Mustard::Data::Field<muc::array3f, "x", muc::array3f, "[mm] Final position">,
          Mustard::Data::Field<float, "Ek", float, "[MeV] Final kinetic energy">,
          Mustard::Data::Field<muc::array3f, "p", muc::array3f, "[MeV/c] Final momentum">,
          Mustard::Data::Field<muc::array3f, "Sigma", muc::array3f, "Final spin direction">,
          Mustard::Data::Field<float, "Helicity", float, "Final helicity">,
          Mustard::Data::Field<float, "Zenith", float, "Final cos(zenith angle)">,
          Mustard::Data::Field<float, "phi", float, "[rad] Final azimuth angle">,
          Mustard::Data::Field<float, "TrkLen", float, "[mm] Track total length">> {};

/// @brief Track data written to the output.
///
/// All floating-point payloads are float: they are assigned from Geant4's
/// double values and never read back for computation, and the output stores
/// float anyway, so a wider in-memory payload would only cost memory.
struct Track final
    : Mustard::Data::Model<
          Mustard::Data::Field<int, "EvtID", std::int32_t, "Event ID">,
          Mustard::Data::Field<int, "ParTrkID", std::int32_t, "Parent track ID">,
          Mustard::Data::Field<int, "ParPDGID", std::int32_t, "Parent PDG ID">,
          Mustard::Data::Field<std::string, "CreatProc", std::string, "Track creator process">,
          Mustard::Data::Field<int, "TrkID", std::int32_t, "Track ID">,
          Mustard::Data::Field<int, "PDGID", std::int32_t, "Particle PDG ID">,
          TrackInitialState,
          TrackFinalState,
          Mustard::Data::Field<std::string, "KillProc", std::string, "Track killer process">,
          Mustard::Data::Field<float, "Weight", float, "Track weight">> {};

/// @brief Compact per-track record buffered while an event is being tracked.
///
/// One record is kept for every Geant4 track, indexed by track ID (row = ID - 1),
/// so a record costs a contiguous 128 bytes instead of a separately allocated
/// full Track tuple (208 bytes) with two process-name strings and a hash-map entry.
///
/// Process names are interned as 16-bit codes (see TrackingAction) and converted
/// back to strings when a Track is materialized for the output. Fields that are
/// constant within an event (EvtID), derivable from the track ID (TrkID), or
/// derivable from the parent (ParPDGID) are not stored; they are filled at the
/// same time.
struct TrackRecord final
    : Mustard::Data::Model<
          Mustard::Data::Field<int, "ParTrkID", std::int32_t, "Parent track ID">,
          Mustard::Data::Field<short, "CreatProc", std::int16_t, "Track creator process code">,
          Mustard::Data::Field<int, "PDGID", std::int32_t, "Particle PDG ID">,
          TrackInitialState,
          TrackFinalState,
          Mustard::Data::Field<short, "KillProc", std::int16_t, "Track killer process code">,
          Mustard::Data::Field<float, "Weight", float, "Track weight">> {};

} // namespace MusAirS::Data
