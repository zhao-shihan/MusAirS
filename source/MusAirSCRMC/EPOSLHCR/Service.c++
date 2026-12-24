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

#include "MusAirSCRMC/EPOSLHCR/Configuration.h++"
#include "MusAirSCRMC/EPOSLHCR/Service.h++"
#include "MusAirSCRMC/Nuclide.h++"

#include "CRMCinterface.h"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/Utility/PhysicalConstant.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4Run.hh"
#include "G4RunManager.hh"

#include "mp1/mp1.hpp"

#include "envparse/parse.h++"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace MusAirSCRMC::EPOSLHCR {

class Service::Impl {
public:
    explicit Impl(Variant variant);
    auto ProjectileSupported(int pdgID) const -> bool;
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    auto ReseedForRun() -> void;
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    static auto EnvironmentPath(std::string_view description,
                                std::string_view environmentVariable) -> std::filesystem::path;
    static auto ParamFilePath() -> std::filesystem::path;
    static auto DataDir() -> std::filesystem::path;
    static auto ToFortranString(std::string_view value) -> std::array<char, 1000>;

private:
    CRMCinterface fInterface; ///< CRMC library interface.
    CRMCdata fData;           ///< CRMC shared event buffer.
    int fLastRunID;           ///< Geant4 run ID already seeded, or -1.

    static constexpr int fgInitialSeed{1};                 ///< Initial CRMC seed.
    static constexpr std::uint64_t fgMaxSeed{999'999'999}; ///< Exclusive upper bound of the run seed.
    // CRMC's crmc_set event count selects the cross-section/hadronic-event
    // path; it is not a Monte Carlo precision control. The cross-section path
    // uses one event request, and the hadronic path uses two (the event count
    // expected by the generation interface).
    static constexpr int fgHadronicInteractionEventCount{2}; ///< Event count for hadronic generation.
    static constexpr int fgCrossSectionEventCount{1};        ///< Event count for cross-section calculation.
};

Service::Service(Variant variant) :
    fImpl{std::make_unique<Impl>(variant)} {}

Service::~Service() = default;

auto Service::ProjectileSupported(int pdgID) const -> bool {
    return fImpl->ProjectileSupported(pdgID);
}

auto Service::InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double {
    return fImpl->InelasticCrossSection(momentumPerNucleon, projectileID, targetID);
}

auto Service::Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    fImpl->Generate(pzPerNucleon, projectileID, targetID, out);
}

Service::Impl::Impl(Variant variant) :
    fInterface{},
    fData{},
    fLastRunID{-1} {
    const auto paramFile{ParamFilePath()};
    DataDir();
    const auto model{static_cast<int>(variant)};
    if (not fInterface.init(model)) {
        Mustard::Geant4X::Exception<FatalException>("Cannot initialize the CRMC interface.");
    }
    const auto param{ToFortranString(paramFile.string())};
    auto output{ToFortranString("")};
    fInterface.crmc_init(30000., fgInitialSeed, model, 0, 0, param.data(), output.data(), 0);
}

auto Service::Impl::ProjectileSupported(int pdgID) const -> bool {
    if (fInterface.crmc_pid == nullptr or pdgID == 0) {
        return false;
    }
    if (std::abs(pdgID) > Nuclide::PDGIonBase()) {
        // Anti-nuclei are not supported by the EPOS.LHC-R integration.
        if (pdgID < 0) {
            return false;
        }
        const auto nuclide{Nuclide::FromPDGID(pdgID)};
        if (nuclide.z <= 0 or nuclide.a <= 0 or nuclide.z > nuclide.a or
            nuclide.a > Configuration::maxNucleusMassNumber) {
            return false;
        }
        // Positive nuclei up to Configuration::maxNucleusMassNumber are
        // supported for final states; only the light ions in the configuration's
        // table projectile list have a CRMC cross-section table.
    } else {
        // Hadrons cover p/n, pi+/-, K+/- and K0L/K0S. EPOS.LHC-R itself can
        // also handle pi0, K0/anti-K0 and anti-nucleons, but those species are
        // not part of the table/runtime integration.
        constexpr int pi{211};
        constexpr int kaon{321};
        constexpr int kaon0Long{130};
        constexpr int kaon0Short{310};
        constexpr int neutron{2112};
        constexpr int proton{2212};
        const auto supported{
            pdgID == proton or pdgID == neutron or
            pdgID == pi or pdgID == -pi or
            pdgID == kaon or pdgID == -kaon or
            pdgID == kaon0Long or pdgID == kaon0Short};
        if (not supported) {
            return false;
        }
    }
    return fInterface.crmc_pid("pdg", "nxs", pdgID, 3, 3) != 0;
}

auto Service::Impl::InelasticCrossSection(
    double momentumPerNucleon, int projectileID, int targetID) -> double {
    fInterface.crmc_set(fgCrossSectionEventCount, momentumPerNucleon / CLHEP::GeV, 0., projectileID, targetID);
    double total{}, inelastic{}, elastic{}, doubleDiffractive{}, singleDiffractive{}, slope{};
    double totalAA{}, inelasticAA{}, elasticAA{};
    fInterface.crmc_xsection(
        total, inelastic, elastic, doubleDiffractive, singleDiffractive, slope,
        totalAA, inelasticAA, elasticAA);
    // CRMC returns sigineaa when either mass number is greater than one.
    // Supported hadron PDG IDs are below the lightest nuclear identifier;
    // larger IDs in the nuclear range are decoded here.
    auto projectileA{1};
    if (projectileID >= Nuclide{1, 1}.CRMCID()) {
        projectileA = Nuclide::FromCRMCID(projectileID).a;
    }
    const auto targetA{Nuclide::FromCRMCID(targetID).a};
    const auto crossSection{targetA > 1 or projectileA > 1 ? inelasticAA : inelastic};
    return crossSection * CLHEP::millibarn;
}

auto Service::Impl::ReseedForRun() -> void {
    auto worldSize{std::uint64_t{1}};
    auto worldRank{std::uint64_t{0}};
    if (mp1::available()) {
        worldSize = static_cast<std::uint64_t>(mp1::comm_world().size());
        worldRank = static_cast<std::uint64_t>(mp1::comm_world().rank());
    }
    const auto span{fgMaxSeed / worldSize};
    const auto material{Mustard::Env::RandomEngine()()};
    const auto seed{std::uint64_t{1} + worldRank * span + material % span};
    fInterface.reseed(static_cast<double>(seed));
}

auto Service::Impl::Generate(
    double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    const auto run{G4RunManager::GetRunManager()->GetCurrentRun()};
    if (run != nullptr and run->GetRunID() != fLastRunID) {
        ReseedForRun();
        fLastRunID = run->GetRunID();
    }
    fInterface.crmc_set(fgHadronicInteractionEventCount, pzPerNucleon / CLHEP::GeV, 0., projectileID, targetID);
    fData.Clean();
    fInterface.crmc_generate(
        0, 1, fData.fNParticles, fData.fImpactParameter, fData.fPartId[0],
        fData.fPartPx[0], fData.fPartPy[0], fData.fPartPz[0],
        fData.fPartEnergy[0], fData.fPartMass[0], fData.fPartStatus[0]);
    const auto particleCount{fData.fNParticles};
    if (particleCount == 0) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "{} produced no final-state particles; the HEPEVT capacity may have been exceeded. "
            "Increase the HEPEVT capacity and reinstall CRMC.",
            Configuration::name));
    }
    if (particleCount < 0 or
        particleCount > static_cast<int>(CRMCdata::fMaxParticles)) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "{} produced {} particles, exceeding the configured HEPEVT capacity {}. "
            "Increase the HEPEVT capacity and reinstall CRMC.",
            Configuration::name, particleCount, CRMCdata::fMaxParticles));
    }

    out.clear();
    out.reserve(particleCount);
    for (int i{}; i < particleCount; ++i) {
        if (fData.fPartStatus[i] != 1) {
            continue;
        }
        const auto id{fData.fPartId[i]};
        const Mustard::VectorLor momentumGeV{
            fData.fPartPx[i], fData.fPartPy[i], fData.fPartPz[i], fData.fPartEnergy[i]};

        // CRMC encodes a neutral nuclear cluster as (Z, A) = (0, A). Split it
        // into free neutrons when its invariant mass matches A neutron masses.
        if (id > Nuclide::PDGIonBase()) {
            const auto nuclide{Nuclide::FromPDGID(id)};
            if (nuclide.z == 0 and nuclide.a > 1) {
                const auto expected{nuclide.a * Mustard::PhysicalConstant::neutron_mass_c2 / CLHEP::GeV};
                if (std::abs(momentumGeV.m() - expected) <= 1e-3 * expected) {
                    const auto neutronMomentumGeV{momentumGeV * (1. / nuclide.a)};
                    for (int j{}; j < nuclide.a; ++j) {
                        out.push_back({2112, neutronMomentumGeV * CLHEP::GeV});
                    }
                    continue;
                }
            }
        }
        out.push_back({id, momentumGeV * CLHEP::GeV});
    }
}

auto Service::Impl::EnvironmentPath(
    std::string_view description,
    std::string_view environmentVariable) -> std::filesystem::path {
    std::string value;
    try {
        value = envparse::parse<envparse::not_set_option::left_blank>(
            fmt::format("${{{}}}", environmentVariable));
    } catch (const std::exception& error) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "Cannot parse the {} environment variable {}. Its value must use ${{...}} syntax: {}. "
            "Source the {} environment script.",
            description, environmentVariable, error.what(), Configuration::environmentScriptName));
    }
    if (value.empty()) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} environment variable {} is not set. Source the {} environment script.",
            description, environmentVariable, Configuration::environmentScriptName));
    }
    return std::filesystem::path{value};
}

auto Service::Impl::ParamFilePath() -> std::filesystem::path {
    const auto path{EnvironmentPath("CRMC parameter file", "MUSAIRS_CRMC_PARAM_FILE")};
    std::error_code error;
    if (not std::filesystem::is_regular_file(path, error) or error) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC parameter file '{}' from MUSAIRS_CRMC_PARAM_FILE is not a regular file. "
            "Source the {} environment script.",
            path.string(), Configuration::environmentScriptName));
    }
    return path;
}

auto Service::Impl::DataDir() -> std::filesystem::path {
    const auto path{EnvironmentPath("CRMC data directory", "MUSAIRS_CRMC_DATA_DIR")};
    std::error_code error;
    if (not std::filesystem::is_directory(path, error) or error) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC data directory '{}' from MUSAIRS_CRMC_DATA_DIR is not a directory. "
            "Source the {} environment script.",
            path.string(), Configuration::environmentScriptName));
    }
    return path;
}

auto Service::Impl::ToFortranString(std::string_view value) -> std::array<char, 1000> {
    // CRMC's Fortran interface expects 1000-character, space-padded strings.
    std::array<char, 1000> result{};
    result.fill(' ');
    std::copy_n(value.begin(), std::min(value.size(), result.size()), result.begin());
    return result;
}

} // namespace MusAirSCRMC::EPOSLHCR
