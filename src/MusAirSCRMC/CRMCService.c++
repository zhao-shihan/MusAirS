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
#include "MusAirSCRMC/Nuclide.h++"

#include "CRMCinterface.h"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/IO/PrettyLog.h++"
#include "Mustard/Utility/PhysicalConstant.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "gsl/gsl"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace MusAirSCRMC {

class CRMCService::Impl {
public:
    explicit Impl(Options options);
    auto ProjectileSupported(int pdgID) const -> bool;
    auto TargetSupported(int pdgID) const -> bool;
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    auto InelasticCrossSectionFast(double momentumPerNucleon, int projectileID, int targetID) -> double;
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    auto EnvironmentPath(gsl::czstring description, gsl::czstring environmentVariable) -> std::filesystem::path;
    auto ParamFilePath() -> std::filesystem::path;
    template<std::invocable AFunctor>
    auto SilenceCRMC(AFunctor&& function) -> decltype(auto);

    static auto CRMCProjectileID(int projectileID) -> int;
    static auto CRMCTargetID(int targetID) -> int;
    static auto VerboseOutput() -> bool;
    static auto ToFortranString(std::string_view value) -> std::array<char, 1000>;

private:
    Options fOptions;         ///< Model-specific CRMC initialization options.
    CRMCinterface fInterface; ///< CRMC library interface.
    CRMCdata fData;           ///< CRMC shared event buffer.
    bool fVerboseOutput;      ///< Whether CRMC output is shown.

    static constexpr auto fgProtonPDGID{2212};  ///< PDG ID of the proton.
    static constexpr auto fgNeutronPDGID{2112}; ///< PDG ID of the neutron.
};

// CRMC writes directly to Fortran unit 6; restoring after every call also
// flushes its diagnostics in verbose mode.
template<std::invocable AFunctor>
auto CRMCService::Impl::SilenceCRMC(AFunctor&& function) -> decltype(auto) {
    if (not fVerboseOutput) {
        fInterface.quiet();
    }
    const auto restoreOutput{gsl::finally([this] { fInterface.restore_output(); })};
    return std::forward<AFunctor>(function)();
}

CRMCService::CRMCService(Options options) :
    fImpl{std::make_unique<Impl>(std::move(options))} {}

CRMCService::~CRMCService() = default;

auto CRMCService::ProjectileSupported(int pdgID) const -> bool {
    return fImpl->ProjectileSupported(pdgID);
}

auto CRMCService::TargetSupported(int pdgID) const -> bool {
    return fImpl->TargetSupported(pdgID);
}

auto CRMCService::InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double {
    return fImpl->InelasticCrossSection(momentumPerNucleon, projectileID, targetID);
}

auto CRMCService::InelasticCrossSectionFast(double momentumPerNucleon, int projectileID, int targetID) -> double {
    return fImpl->InelasticCrossSectionFast(momentumPerNucleon, projectileID, targetID);
}

auto CRMCService::Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    fImpl->Generate(pzPerNucleon, projectileID, targetID, out);
}

CRMCService::Impl::Impl(Options options) :
    fOptions{std::move(options)},
    fInterface{},
    fData{},
    fVerboseOutput{VerboseOutput()} {
    if (not Mustard::Env::MonteCarloEnv::Available()) {
        Mustard::Throw<std::runtime_error>(
            "CRMC requires a Monte Carlo environment with a unified random engine.");
    }
    const auto paramFile{ParamFilePath()};
    if (not fInterface.init(fOptions.model)) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "Cannot initialize the {} CRMC interface.", fOptions.modelName));
    }
    SilenceCRMC([&] {
        const auto param{ToFortranString(paramFile.string())};
        auto output{ToFortranString("")};
        // CRMC's Fortran seeding and sequence calls are no-ops; its draws come
        // from the unified Mustard engine.
        fInterface.crmc_init(fOptions.initializationEnergy / CLHEP::GeV, 1, fOptions.model, 0, 0, param.data(), output.data(), 0);
    });
}

auto CRMCService::Impl::ProjectileSupported(int pdgID) const -> bool {
    if (pdgID == 0) {
        return false;
    }
    if (std::abs(pdgID) < Nuclide::PDGIonBase()) {
        return std::ranges::find(fOptions.supportedHadronProjectiles, pdgID) !=
               fOptions.supportedHadronProjectiles.end();
    }
    if (pdgID <= Nuclide::PDGIonBase()) {
        return false;
    }
    const auto nuclide{Nuclide::FromPDGID(pdgID)};
    return nuclide.a > 1 and nuclide.z > 0 and nuclide.z <= nuclide.a and
           nuclide.a <= fOptions.maxSupportedNucleusMassNumber and
           nuclide.PDGID() == pdgID;
}

auto CRMCService::Impl::TargetSupported(int pdgID) const -> bool {
    if (pdgID == fgProtonPDGID or pdgID == fgNeutronPDGID) {
        return true;
    }
    if (pdgID <= Nuclide::PDGIonBase()) {
        return false;
    }
    return ProjectileSupported(pdgID);
}

auto CRMCService::Impl::InelasticCrossSection(
    double momentumPerNucleon, int projectileID, int targetID) -> double {
    Expects(ProjectileSupported(projectileID));
    Expects(TargetSupported(targetID));
    const auto crmcProjectileID{CRMCProjectileID(projectileID)};
    const auto crmcTargetID{CRMCTargetID(targetID)};
    return SilenceCRMC([&] {
        fInterface.crmc_set(fOptions.crossSectionEventCount, momentumPerNucleon / CLHEP::GeV, 0., crmcProjectileID, crmcTargetID);
        double total{}, inelastic{}, elastic{}, doubleDiffractive{}, singleDiffractive{}, slope{};
        double totalAA{}, inelasticAA{}, elasticAA{};
        fInterface.crmc_xsection(
            total, inelastic, elastic, doubleDiffractive, singleDiffractive, slope,
            totalAA, inelasticAA, elasticAA);
        // CRMC returns sigineaa when either mass number is greater than one.
        // Supported hadron PDG IDs are below the lightest nuclear identifier;
        // larger IDs in the nuclear range are decoded here.
        int projectileA{1};
        if (crmcProjectileID >= Nuclide{1, 1}.CRMCID()) {
            projectileA = Nuclide::FromCRMCID(crmcProjectileID).a;
        }
        const auto targetA{targetID == fgProtonPDGID or targetID == fgNeutronPDGID ? 1 : Nuclide::FromPDGID(targetID).a};
        const auto crossSection{targetA > 1 or projectileA > 1 ? inelasticAA : inelastic};
        return crossSection * CLHEP::millibarn;
    });
}

auto CRMCService::Impl::InelasticCrossSectionFast(
    double momentumPerNucleon, int projectileID, int targetID) -> double {
    Expects(ProjectileSupported(projectileID));
    Expects(TargetSupported(targetID));
    const auto crmcProjectileID{CRMCProjectileID(projectileID)};
    const auto crmcTargetID{CRMCTargetID(targetID)};
    return SilenceCRMC([&] {
        fInterface.crmc_set(fOptions.crossSectionEventCount, momentumPerNucleon / CLHEP::GeV, 0., crmcProjectileID, crmcTargetID);
        return fInterface.crmc_inelastic_xs() * CLHEP::millibarn;
    });
}

auto CRMCService::Impl::Generate(
    double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    Expects(ProjectileSupported(projectileID));
    Expects(TargetSupported(targetID));
    const auto crmcProjectileID{CRMCProjectileID(projectileID)};
    const auto crmcTargetID{CRMCTargetID(targetID)};
    SilenceCRMC([&] {
        fInterface.crmc_set(fOptions.hadronicEventCount, pzPerNucleon / CLHEP::GeV, 0., crmcProjectileID, crmcTargetID);
        fData.Clean();
        fInterface.crmc_generate(
            0, 1, fData.fNParticles, fData.fImpactParameter, fData.fPartId[0],
            fData.fPartPx[0], fData.fPartPy[0], fData.fPartPz[0],
            fData.fPartEnergy[0], fData.fPartMass[0], fData.fPartStatus[0]);
    });
    const auto particleCount{fData.fNParticles};
    if (particleCount == 0) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "{} produced no final-state particles; the HEPEVT capacity may have been exceeded. "
            "Increase the HEPEVT capacity and reinstall CRMC.",
            fOptions.modelName));
    }
    if (particleCount < 0 or particleCount > static_cast<int>(CRMCdata::fMaxParticles)) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "{} produced {} particles, exceeding the configured HEPEVT capacity {}. "
            "Increase the HEPEVT capacity and reinstall CRMC.",
            fOptions.modelName, particleCount, CRMCdata::fMaxParticles));
    }

    out.clear();
    out.reserve(particleCount);
    for (int i{}; i < particleCount; ++i) {
        if (fData.fPartStatus[i] != 1) {
            continue;
        }
        const auto id{fData.fPartId[i]};
        const Mustard::VectorLor momentum{
            fData.fPartPx[i] * CLHEP::GeV, fData.fPartPy[i] * CLHEP::GeV,
            fData.fPartPz[i] * CLHEP::GeV, fData.fPartEnergy[i] * CLHEP::GeV};

        // CRMC encodes a neutral nuclear cluster as (Z, A) = (0, A). Split it
        // into free neutrons when its invariant mass matches A neutron masses.
        if (id > Nuclide::PDGIonBase()) {
            const auto nuclide{Nuclide::FromPDGID(id)};
            if (nuclide.z == 0 and nuclide.a > 1) {
                const auto expected{nuclide.a * Mustard::PhysicalConstant::neutron_mass_c2};
                if (std::abs(momentum.m() - expected) <= 1e-3 * expected) {
                    const auto neutronMomentum{momentum * (1. / nuclide.a)};
                    for (int j{}; j < nuclide.a; ++j) {
                        out.push_back({fgNeutronPDGID, neutronMomentum});
                    }
                    continue;
                }
            }
        }
        out.push_back({id, momentum});
    }
}

auto CRMCService::Impl::EnvironmentPath(
    gsl::czstring description, gsl::czstring environmentVariable) -> std::filesystem::path {
    const gsl::czstring value{std::getenv(environmentVariable)};
    if (value == nullptr or value[0] == '\0') [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} environment variable {} is not set. Source the {} environment script.",
            description, environmentVariable, fOptions.environmentScriptName));
    }
    return std::filesystem::path{value};
}

auto CRMCService::Impl::ParamFilePath() -> std::filesystem::path {
    const auto path{EnvironmentPath("CRMC parameter file", "MUSAIRS_CRMC_PARAM_FILE")};
    std::error_code error;
    if (not std::filesystem::is_regular_file(path, error) or error) [[unlikely]] {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC parameter file '{}' from MUSAIRS_CRMC_PARAM_FILE is not a regular file. "
            "Source the {} environment script.",
            path.string(), fOptions.environmentScriptName));
    }
    return path;
}

auto CRMCService::Impl::CRMCProjectileID(int projectileID) -> int {
    if (std::abs(projectileID) < Nuclide::PDGIonBase()) {
        return projectileID;
    }
    Expects(projectileID > Nuclide::PDGIonBase());
    const auto nuclide{Nuclide::FromPDGID(projectileID)};
    Ensures(nuclide.a > 1);
    Ensures(nuclide.z > 0);
    Ensures(nuclide.z <= nuclide.a);
    Ensures(nuclide.PDGID() == projectileID);
    return nuclide.CRMCID();
}

auto CRMCService::Impl::CRMCTargetID(int targetID) -> int {
    if (targetID == fgProtonPDGID or targetID == fgNeutronPDGID) {
        return targetID;
    }
    Expects(targetID > Nuclide::PDGIonBase());
    const auto nuclide{Nuclide::FromPDGID(targetID)};
    Ensures(nuclide.a > 1);
    Ensures(nuclide.z > 0);
    Ensures(nuclide.z <= nuclide.a);
    Ensures(nuclide.PDGID() == targetID);
    return nuclide.CRMCID();
}

auto CRMCService::Impl::VerboseOutput() -> bool {
    const gsl::czstring value{std::getenv("MUSAIRS_CRMC_VERBOSE")};
    return value != nullptr and value[0] == '1' and value[1] == '\0';
}

auto CRMCService::Impl::ToFortranString(std::string_view value) -> std::array<char, 1000> {
    // CRMC's Fortran interface expects 1000-character, space-padded strings.
    std::array<char, 1000> result{};
    result.fill(' ');
    std::copy_n(value.begin(), std::min(value.size(), result.size()), result.begin());
    return result;
}

} // namespace MusAirSCRMC
