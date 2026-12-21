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

namespace MusAirS::inline Physics::CRMC {

/// @brief Process-wide hook for reseeding the selected CRMC model for a run.
///
/// The selected model service registers its run-reseed callback here. The hook
/// does not track or validate the number of selected CRMC models.
class ReseedHook {
public:
    /// @brief Register the callback used to reseed the selected model.
    /// @param callback Callback to invoke for a new run.
    static auto Set(void (*callback)()) -> void;
    /// @brief Reseed the selected model for a new run.
    static auto Run() -> void;
    /// @brief Clear the registered callback.
    static auto Clear() -> void;

private:
    ReseedHook() = delete;

private:
    static void (*fgCallback)();
};

} // namespace MusAirS::inline Physics::CRMC
