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

#include "Mustard/Env/ObjectRegistry/Singleton.h++"

#include <cstdint>

namespace MusAirSCRMC {

/// @brief Process-wide helper for reseeding the active CRMC model at run start.
///
/// The CRMC backend registers a callback when it is constructed; the run
/// manager calls Reseed() at the beginning of every Geant4 run. Reseed()
/// distributes a distinct seed to each MPI rank and passes the calling rank's
/// seed to the callback. A null callback is valid when no CRMC model is active.
class ReseedHelper final : public Mustard::Env::Singleton<ReseedHelper> {
    friend Mustard::Env::SingletonFactory;

public:
    using Callback = void (*)(std::uint64_t); ///< Callback invoked with the run seed.

private:
    ReseedHelper();

public:
    /// @brief Register the CRMC model callback.
    /// @param callback Callback to call on each run start.
    auto RegisterCallback(Callback callback) -> void;
    /// @brief Distribute run seeds and reseed the active CRMC model.
    auto Reseed() -> void;
    /// @brief Unregister the CRMC model callback.
    auto UnregisterCallback() -> void;

    /// @brief Return the largest CRMC seed accepted by the reseed interface.
    /// @return Largest CRMC seed.
    static constexpr auto MaxSeed() -> auto { return fgMaxSeed; }

private:
    Callback fCallback; ///< Active CRMC model callback.

    static constexpr std::uint64_t fgMaxSeed{999'999'999}; ///< Largest CRMC seed.
};

} // namespace MusAirSCRMC
