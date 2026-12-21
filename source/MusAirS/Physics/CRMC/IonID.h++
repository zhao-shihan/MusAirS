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

#include <utility>

namespace MusAirS::inline Physics::CRMC {

/// @brief CRMC nuclear and PDG ion identifier encoding helpers.
class IonID {
public:
    /// @brief Return the PDG ion identifier base.
    static constexpr auto Base() -> auto { return fgIonIDBase; }

    /// @brief Encode a CRMC nuclear identifier.
    /// @param z Atomic number.
    /// @param a Mass number.
    /// @return CRMC identifier Z*10000+A*10.
    static constexpr auto Encode(int z, int a) -> int { return z * fgIonIDBaseZ + a * fgIonIDBaseA; }

    /// @brief Decode a CRMC nuclear identifier.
    /// @param id CRMC nuclear identifier Z*10000+A*10.
    /// @return Atomic and mass numbers.
    static constexpr auto Decode(int id) -> std::pair<int, int> { return {id / fgIonIDBaseZ, (id % fgIonIDBaseZ) / fgIonIDBaseA}; }

    /// @brief Decode a PDG ion identifier.
    /// @param pdgID PDG ion identifier.
    /// @return Atomic and mass numbers.
    static constexpr auto DecodePDG(int pdgID) -> std::pair<int, int> { return Decode(pdgID - fgIonIDBase); }

private:
    IonID() = delete;

private:
    static constexpr auto fgIonIDBase{1'000'000'000};
    static constexpr auto fgIonIDBaseZ{10'000};
    static constexpr auto fgIonIDBaseA{10};
};

} // namespace MusAirS::inline Physics::CRMC
