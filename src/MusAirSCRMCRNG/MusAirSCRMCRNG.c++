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

#include "MusAirSCRMCRNG/MusAirSCRMCRNG.h++"

#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Math/Random/Distribution/Uniform.h++"

namespace MusAirSCRMCRNG {

extern "C" {

auto dranf_(double*) -> double {
    Mustard::Random::Uniform<double> uniform{};
    auto& engine{Mustard::Env::RandomEngine()};
    auto value{uniform(engine)};
    while (value == 0.) {
        value = uniform(engine);
    }
    return value;
}

auto rmmard_(double* vector, int* length, int*) -> void {
    Mustard::Random::Uniform<double> uniform{};
    auto& engine{Mustard::Env::RandomEngine()};
    for (int i{}; i < *length; ++i) {
        auto value{uniform(engine)};
        while (value == 0.) {
            value = uniform(engine);
        }
        vector[i] = value;
    }
}

auto ranfgt_(double* seed) -> void {
    *seed = 1.;
}

auto ranfst_(double*) -> void {}

auto ranfcv_(double*) -> void {}

auto ranfini_(double*, int*, int*) -> void {}

} // extern "C"

} // namespace MusAirSCRMCRNG
