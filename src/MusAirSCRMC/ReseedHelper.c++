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

#include "MusAirSCRMC/ReseedHelper.h++"

#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Parallel/ReseedRandomEngine.h++"

#include <cstdint>

namespace MusAirSCRMC {

ReseedHelper::ReseedHelper() :
    fCallback{} {}

auto ReseedHelper::RegisterCallback(Callback callback) -> void {
    fCallback = callback;
}

auto ReseedHelper::Reseed() -> void {
    if (fCallback == nullptr) {
        return;
    }
    const auto material{Mustard::Parallel::impl::DrawSeedMaterial<std::uint64_t>(
        [] { return Mustard::Env::RandomEngine()(); })};
    std::uint64_t seed{};
    if (Mustard::Parallel::impl::ReseedNeeded()) {
        seed = Mustard::Parallel::impl::RankSeed(material, fgMaxSeed);
    } else {
        seed = 1 + material % fgMaxSeed;
    }
    fCallback(seed);
}

auto ReseedHelper::UnregisterCallback() -> void {
    fCallback = nullptr;
}

} // namespace MusAirSCRMC
