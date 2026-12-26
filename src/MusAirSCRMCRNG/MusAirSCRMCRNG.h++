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

namespace MusAirSCRMCRNG {

/// @brief CRMC random-number entry points backed by the unified Mustard engine.
///
/// CRMC is built with CRMC_EXT_RNDM and calls these Fortran-ABI functions.
/// CRMC's sequence, seeding and state save/restore calls are no-ops.
extern "C" {
/// @brief Draw a uniform random number in [0, 1).
auto dranf_(double* dummy) -> double;
/// @brief Fill @p vector with uniform random numbers in [0, 1).
auto rmmard_(double* vector, int* length, int* sequence) -> void;
auto ranfgt_(double* seed) -> void;
auto ranfst_(double* seed) -> void;
auto ranfcv_(double* seed) -> void;
auto ranfini_(double* seed, int* sequence, int* option) -> void;
} // extern "C"

} // namespace MusAirSCRMCRNG
