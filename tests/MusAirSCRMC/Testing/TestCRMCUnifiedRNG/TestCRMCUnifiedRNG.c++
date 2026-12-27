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

#include "MusAirSCRMC/Testing/TestCRMCUnifiedRNG/TestCRMCUnifiedRNG.h++"

#include "MusAirSCRMCRNG/MusAirSCRMCRNG.h++"
#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/IO/Print.h++"

#include <array>
#include <cstdlib>

namespace MusAirS::Testing {

TestCRMCUnifiedRNG::TestCRMCUnifiedRNG() :
    Subprogram{"TestCRMCUnifiedRNG", "Test the unified CRMC random-number entry points."} {}

auto TestCRMCUnifiedRNG::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};

    using namespace MusAirSCRMCRNG;
    auto failed{false};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    const auto seedEngine{[](auto seed) {
        Mustard::Env::RandomEngine().seed(seed);
    }};

    std::array<double, 16> firstDraws{};
    std::array<double, 16> secondDraws{};
    seedEngine(12345);
    for (auto&& value : firstDraws) {
        value = dranf_(nullptr);
    }
    seedEngine(12345);
    for (auto&& value : secondDraws) {
        value = dranf_(nullptr);
    }
    check(firstDraws == secondDraws);
    bool allInRange{true};
    for (const auto value : firstDraws) {
        allInRange = allInRange and value > 0. and value < 1.;
    }
    check(allInRange);
    check(firstDraws.front() != firstDraws.back());

    std::array<double, 16> rmmardDraws{};
    int length{static_cast<int>(rmmardDraws.size())};
    int sequence{1};
    seedEngine(12345);
    rmmard_(&rmmardDraws[0], &length, &sequence);
    check(rmmardDraws == firstDraws);

    std::array<double, 16> ignoredSequenceDraws{};
    int otherSequence{2};
    seedEngine(12345);
    rmmard_(&ignoredSequenceDraws[0], &length, &otherSequence);
    check(ignoredSequenceDraws == firstDraws);

    double placeholderSeed{123.};
    int initSequence{7};
    int initOption{1};
    seedEngine(12345);
    ranfgt_(&placeholderSeed);
    check(placeholderSeed == 1.);
    ranfst_(&placeholderSeed);
    ranfcv_(&placeholderSeed);
    ranfini_(&placeholderSeed, &initSequence, &initOption);
    std::array<double, 16> afterNoOpDraws{};
    for (auto&& value : afterNoOpDraws) {
        value = dranf_(nullptr);
    }
    check(afterNoOpDraws == firstDraws);

    if (failed) {
        Mustard::PrintLn("The unified CRMC random-number checks failed.");
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("Unified CRMC random-number checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
