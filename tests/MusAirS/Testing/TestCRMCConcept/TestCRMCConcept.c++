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

#include "MusAirS/Physics/CRMC/CRMCConcept.h++"
#include "MusAirS/Testing/TestCRMCConcept/TestCRMCConcept.h++"

#include "Mustard/CLI/BasicCLI.h++"
#include "Mustard/Env/BasicEnv.h++"
#include "Mustard/IO/Print.h++"

#include <cstdlib>
#include <string_view>
#include <vector>

namespace MusAirS::Testing {

enum struct MockVariant {
    Full,
};

class MockService {
public:
    struct FinalState {
        int pdgID;
        double momentum;
    };

    MockService() = default;
    explicit MockService(MockVariant) {}

    auto ProjectileSupported(int) const -> bool { return true; }
    auto Generate(double, int, int, std::vector<FinalState>&) -> void {}
};

struct MockPolicy {
    using Service = MockService;
    using Variant = MockVariant;
    std::string_view name{"Mock"};               ///< Model name.
    std::string_view commandDirectory{"/Mock/"}; ///< UI directory.
    double maxEnergy{1.};                        ///< Maximum energy.
    double defaultTransitionMin{0.1};            ///< Default lower transition edge.
    double defaultTransitionMax{0.2};            ///< Default upper transition edge.
};

static_assert(CRMC::CRMCService<MockService>);
static_assert(CRMC::CRMCPolicy<MockPolicy>);

TestCRMCConcept::TestCRMCConcept() :
    Subprogram{"TestCRMCConcept", "Test the CRMC service and policy concepts."} {}

auto TestCRMCConcept::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::BasicCLI<> cli;
    Mustard::Env::BasicEnv env{argc, argv, cli};
    Mustard::PrintLn("CRMC concept checks passed.");
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
