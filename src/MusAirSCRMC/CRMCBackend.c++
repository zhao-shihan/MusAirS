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

#include "MusAirSCRMC/CRMCBackend.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/ReseedHelper.h++"

#include "CRMCinterface.h"
#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/Utility/PhysicalConstant.h++"

#include "CLHEP/Units/SystemOfUnits.h"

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
#include <utility>
#include <vector>

namespace MusAirSCRMC {

class CRMCBackend::Impl {
public:
    explicit Impl(Options options);
    ~Impl();
    auto KnownProjectile(int pdgID) const -> bool;
    auto Reseed(std::uint64_t seed) -> void;
    auto InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double;
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    auto EnvironmentPath(std::string_view description,
                         std::string_view environmentVariable) -> std::filesystem::path;
    auto ParamFilePath() -> std::filesystem::path;

    static auto ToFortranString(std::string_view value) -> std::array<char, 1000>;
    static auto ReseedActive(std::uint64_t seed) -> void;

private:
    Options fOptions;         ///< Model-specific CRMC initialization options.
    CRMCinterface fInterface; ///< CRMC library interface.
    CRMCdata fData;           ///< CRMC shared event buffer.

    static Impl* fgActive; ///< Active CRMC backend for run-start reseeding.
};

CRMCBackend::CRMCBackend(Options options) :
    fImpl{std::make_unique<Impl>(std::move(options))} {}

CRMCBackend::~CRMCBackend() = default;

auto CRMCBackend::KnownProjectile(int pdgID) const -> bool {
    return fImpl->KnownProjectile(pdgID);
}

auto CRMCBackend::Reseed(std::uint64_t seed) -> void {
    fImpl->Reseed(seed);
}

auto CRMCBackend::InelasticCrossSection(double momentumPerNucleon, int projectileID, int targetID) -> double {
    return fImpl->InelasticCrossSection(momentumPerNucleon, projectileID, targetID);
}

auto CRMCBackend::Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    fImpl->Generate(pzPerNucleon, projectileID, targetID, out);
}

CRMCBackend::Impl* CRMCBackend::Impl::fgActive{};

CRMCBackend::Impl::Impl(Options options) :
    fOptions{std::move(options)},
    fInterface{},
    fData{} {
    const auto paramFile{ParamFilePath()};
    if (not fInterface.init(fOptions.model)) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "Cannot initialize the {} CRMC interface.", fOptions.modelName));
    }
    // CRMC, EPOS and URQMD print startup banners and URQMD initialization
    // messages directly to Fortran unit 6; redirect it so MPI runs stay quiet.
    fInterface.quiet();
    const auto param{ToFortranString(paramFile.string())};
    auto output{ToFortranString("")};
    fInterface.crmc_init(fOptions.initializationEnergy / CLHEP::GeV, 1, fOptions.model, 0, 0, param.data(), output.data(), 0);
    fgActive = this;
    ReseedHelper::Instance().RegisterCallback(&Impl::ReseedActive);
}

CRMCBackend::Impl::~Impl() {
    if (fgActive == this) {
        fgActive = nullptr;
        if (ReseedHelper::Available()) {
            ReseedHelper::Instance().UnregisterCallback();
        }
    }
}

auto CRMCBackend::Impl::KnownProjectile(int pdgID) const -> bool {
    return fInterface.crmc_pid != nullptr and pdgID != 0 and
           fInterface.crmc_pid("pdg", "nxs", pdgID, 3, 3) != 0;
}

auto CRMCBackend::Impl::Reseed(std::uint64_t seed) -> void {
    // Run seeds already lie in [1, MaxSeed()]; keep them unchanged so distinct
    // ranks do not collapse onto the same CRMC seed.
    const auto maxSeed{ReseedHelper::MaxSeed()};
    const auto normalized{seed == 0 ? maxSeed : 1 + (seed - 1) % maxSeed};
    fInterface.reseed(static_cast<double>(normalized));
}

auto CRMCBackend::Impl::InelasticCrossSection(
    double momentumPerNucleon, int projectileID, int targetID) -> double {
    fInterface.crmc_set(fOptions.crossSectionEventCount, momentumPerNucleon / CLHEP::GeV, 0., projectileID, targetID);
    double total{}, inelastic{}, elastic{}, doubleDiffractive{}, singleDiffractive{}, slope{};
    double totalAA{}, inelasticAA{}, elasticAA{};
    fInterface.crmc_xsection(
        total, inelastic, elastic, doubleDiffractive, singleDiffractive, slope,
        totalAA, inelasticAA, elasticAA);
    // CRMC returns sigineaa when either mass number is greater than one.
    // Supported hadron PDG IDs are below the lightest nuclear identifier;
    // larger IDs in the nuclear range are decoded here.
    int projectileA{1};
    if (projectileID >= Nuclide{1, 1}.CRMCID()) {
        projectileA = Nuclide::FromCRMCID(projectileID).a;
    }
    const auto targetA{Nuclide::FromCRMCID(targetID).a};
    const auto crossSection{targetA > 1 or projectileA > 1 ? inelasticAA : inelastic};
    return crossSection * CLHEP::millibarn;
}

auto CRMCBackend::Impl::Generate(
    double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    fInterface.crmc_set(fOptions.hadronicEventCount, pzPerNucleon / CLHEP::GeV, 0., projectileID, targetID);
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
            fOptions.modelName));
    }
    if (particleCount < 0 or
        particleCount > static_cast<int>(CRMCdata::fMaxParticles)) {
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
                        out.push_back({2112, neutronMomentum});
                    }
                    continue;
                }
            }
        }
        out.push_back({id, momentum});
    }
}

auto CRMCBackend::Impl::EnvironmentPath(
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
            description, environmentVariable, error.what(), fOptions.environmentScriptName));
    }
    if (value.empty()) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} environment variable {} is not set. Source the {} environment script.",
            description, environmentVariable, fOptions.environmentScriptName));
    }
    return std::filesystem::path{value};
}

auto CRMCBackend::Impl::ParamFilePath() -> std::filesystem::path {
    const auto path{EnvironmentPath("CRMC parameter file", "MUSAIRS_CRMC_PARAM_FILE")};
    std::error_code error;
    if (not std::filesystem::is_regular_file(path, error) or error) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC parameter file '{}' from MUSAIRS_CRMC_PARAM_FILE is not a regular file. "
            "Source the {} environment script.",
            path.string(), fOptions.environmentScriptName));
    }
    return path;
}

auto CRMCBackend::Impl::ToFortranString(std::string_view value) -> std::array<char, 1000> {
    // CRMC's Fortran interface expects 1000-character, space-padded strings.
    std::array<char, 1000> result{};
    result.fill(' ');
    std::copy_n(value.begin(), std::min(value.size(), result.size()), result.begin());
    return result;
}

auto CRMCBackend::Impl::ReseedActive(std::uint64_t seed) -> void {
    if (fgActive != nullptr) {
        fgActive->Reseed(seed);
    }
}

} // namespace MusAirSCRMC
