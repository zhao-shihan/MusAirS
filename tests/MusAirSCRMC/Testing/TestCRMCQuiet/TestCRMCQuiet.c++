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

#include "MusAirSCRMC/CRMCService.h++"
#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/Testing/TestCRMCQuiet/TestCRMCQuiet.h++"

#include "Mustard/CLI/MonteCarloCLI.h++"
#include "Mustard/Env/MPIMonteCarloEnv.h++"
#include "Mustard/IO/PrettyLog.h++"
#include "Mustard/IO/Print.h++"
#include "Mustard/Utility/ClassSemanticHelper.h++"
#include "Mustard/Utility/LiteralUnit.h++"

#include "G4Proton.hh"

#include "gsl/gsl"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

namespace MusAirS::Testing {

namespace {
namespace TestCRMCQuietSection {

class StdoutCapture : public Mustard::NoncopyableBase {
public:
    StdoutCapture();
    ~StdoutCapture();

    auto Finish() -> std::string;

private:
    int fSaved;       ///< Saved standard-output file descriptor.
    std::FILE* fFile; ///< Temporary capture file.
};

StdoutCapture::StdoutCapture() :
    fSaved{-1},
    fFile{} {
    std::fflush(stdout);
    std::cout.flush();
    fFile = std::tmpfile();
    if (fFile == nullptr) {
        Mustard::Throw<std::runtime_error>("Cannot create a temporary file for standard-output capture.");
    }
    fSaved = dup(STDOUT_FILENO);
    if (fSaved < 0) {
        std::fclose(fFile);
        fFile = nullptr;
        Mustard::Throw<std::runtime_error>("Cannot duplicate standard output for capture.");
    }
    if (dup2(fileno(fFile), STDOUT_FILENO) < 0) {
        close(fSaved);
        fSaved = -1;
        std::fclose(fFile);
        fFile = nullptr;
        Mustard::Throw<std::runtime_error>("Cannot redirect standard output for capture.");
    }
}

StdoutCapture::~StdoutCapture() {
    if (fSaved >= 0) {
        std::fflush(stdout);
        std::cout.flush();
        dup2(fSaved, STDOUT_FILENO);
        close(fSaved);
        fSaved = -1;
    }
    if (fFile != nullptr) {
        std::fclose(fFile);
        fFile = nullptr;
    }
}

auto StdoutCapture::Finish() -> std::string {
    std::fflush(stdout);
    std::cout.flush();
    if (fSaved < 0) {
        Mustard::Throw<std::runtime_error>("Standard-output capture has already finished.");
    }
    if (dup2(fSaved, STDOUT_FILENO) < 0) {
        Mustard::Throw<std::runtime_error>("Cannot restore standard output after capture.");
    }
    close(fSaved);
    fSaved = -1;
    std::string output{};
    std::rewind(fFile);
    std::array<char, 4096> buffer{};
    while (true) {
        const auto count{std::fread(buffer.data(), 1, buffer.size(), fFile)};
        if (count == 0) {
            break;
        }
        output.append(buffer.data(), count);
    }
    std::fclose(fFile);
    fFile = nullptr;
    return output;
}

auto WriteSentinel() -> void {
    std::fputs("sentinel\n", stdout);
    std::fflush(stdout);
}

auto ContainsSentinel(const std::string& output) -> bool {
    return output.find("sentinel\n") != std::string::npos;
}

auto GenerateOne(MusAirSCRMC::CRMCService& service, int projectileID, int targetID, double pzPerNucleon) -> std::string {
    std::vector<MusAirSCRMC::CRMCService::FinalState> finalState{};
    StdoutCapture capture{};
    service.Generate(pzPerNucleon, projectileID, targetID, finalState);
    WriteSentinel();
    const auto output{capture.Finish()};
    if (finalState.empty()) {
        Mustard::Throw<std::runtime_error>("CRMC generated no final-state particles in the output-silencing test.");
    }
    return output;
}

} // namespace TestCRMCQuietSection
} // namespace

TestCRMCQuiet::TestCRMCQuiet() :
    Subprogram{"TestCRMCQuiet", "Test CRMC output silencing controlled by MUSAIRS_CRMC_VERBOSE."} {}

auto TestCRMCQuiet::Main(int argc, char* argv[]) const -> int {
    Mustard::CLI::MonteCarloCLI<> cli;
    Mustard::Env::MPIMonteCarloEnv env{argc, argv, cli};
    using namespace Mustard::LiteralUnit;
    using MusAirSCRMC::CRMCService;
    using namespace TestCRMCQuietSection;

    const gsl::czstring verboseValue{std::getenv("MUSAIRS_CRMC_VERBOSE")};
    const auto verbose{verboseValue != nullptr and verboseValue[0] == '1' and verboseValue[1] == '\0'};
    const auto options{MusAirSCRMC::EPOSLHCR::Configuration::ServiceOptions(MusAirSCRMC::EPOSLHCR::Variant::Full)};

    std::unique_ptr<CRMCService> service{};
    std::string initOutput{};
    {
        StdoutCapture capture{};
        service = std::make_unique<CRMCService>(options);
        WriteSentinel();
        initOutput = capture.Finish();
    }
    bool failed{};
    const auto check{[&failed](bool condition) {
        failed = failed or not condition;
    }};
    constexpr auto sentinel{"sentinel\n"};
    check(verbose ? ContainsSentinel(initOutput) : initOutput == sentinel);
    const auto pzPerNucleon{MusAirSCRMC::Projectile::MomentumPerNucleon(*G4Proton::Proton(), 300_GeV)};
    const auto targetID{MusAirSCRMC::Projectile::TargetPDGID(7, 14)};
    const auto checkEventOutput{[&](const std::string& output) {
        check(verbose ? (ContainsSentinel(output) and output.find("seedj:") != std::string::npos) : output == sentinel);
    }};
    const auto firstOutput{GenerateOne(*service, 2212, targetID, pzPerNucleon)};
    checkEventOutput(firstOutput);
    const auto secondOutput{GenerateOne(*service, 2212, targetID, pzPerNucleon)};
    checkEventOutput(secondOutput);
    if (failed) {
        Mustard::PrintLn("CRMC output-silencing checks failed for MUSAIRS_CRMC_VERBOSE={} "
                         "(initialization output has {} byte(s), first-event output has {} byte(s), "
                         "second-event output has {} byte(s)).",
                         verboseValue == nullptr ? "<unset>" : verboseValue,
                         ssize(initOutput), ssize(firstOutput), ssize(secondOutput));
        return EXIT_FAILURE;
    }
    Mustard::PrintLn("CRMC output-silencing checks passed for MUSAIRS_CRMC_VERBOSE={}.",
                     verboseValue == nullptr ? "<unset>" : verboseValue);
    return EXIT_SUCCESS;
}

} // namespace MusAirS::Testing
