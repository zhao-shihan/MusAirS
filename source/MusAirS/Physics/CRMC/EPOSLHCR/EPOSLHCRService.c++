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

#include "MusAirS/Physics/CRMC/EPOSLHCR/EPOSLHCRService.h++"
#include "MusAirS/Physics/CRMC/IonID.h++"
#include "MusAirS/Physics/CRMC/ReseedHook.h++"

#include "CRMCinterface.h"
#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/Utility/PhysicalConstant.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "mp1/mp1.hpp"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR {

class EPOSLHCRService::Impl {
public:
    explicit Impl(EPOSLHCRVariant variant);
    auto Variant() const -> EPOSLHCRVariant;
    auto ProjectileSupported(int pdgID) const -> bool;
    auto Reseed(std::uint32_t seed) -> void;
    auto ReseedForRun() -> void;
    auto Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void;

private:
    static auto ExecutableDir() -> std::filesystem::path;
    static auto ParamFilePath() -> std::filesystem::path;
    static auto DataDir(const std::filesystem::path& paramFile) -> std::filesystem::path;
    static auto CheckData(const std::filesystem::path& paramFile, const std::filesystem::path& dataDir) -> void;
    static auto ModelID(EPOSLHCRVariant variant) -> int;
    static auto ToFortranString(std::string_view value) -> std::array<char, 1000>;

private:
    CRMCinterface fInterface;
    CRMCdata fData;
    EPOSLHCRVariant fVariant;

    static constexpr auto fgInitialSeed{1};
    static constexpr auto fgMaxSeed{999'999'999u};
    static constexpr auto fgHadronicInteractionEventCount{2};
};

EPOSLHCRService::Impl::Impl(EPOSLHCRVariant variant) :
    fInterface{},
    fData{},
    fVariant{variant} {
    const auto paramFile{ParamFilePath()};
    const auto dataDir{DataDir(paramFile)};
    CheckData(paramFile, dataDir);
    const auto model{ModelID(fVariant)};
    if (not fInterface.init(model)) {
        Mustard::Geant4X::Exception<FatalException>("Cannot initialize the CRMC interface.");
    }
    const auto param{ToFortranString(paramFile.string())};
    auto output{ToFortranString("")};
    fInterface.crmc_init(30000., fgInitialSeed, model, 0, 0, param.data(), output.data(), 0);
}

auto EPOSLHCRService::Impl::Variant() const -> EPOSLHCRVariant {
    return fVariant;
}

auto EPOSLHCRService::Impl::ProjectileSupported(int pdgID) const -> bool {
    if (fInterface.crmc_pid == nullptr or pdgID == 0) {
        return false;
    }
    const auto absPDGID{std::abs(pdgID)};
    if (absPDGID > IonID::Base()) {
        // CRMC's nuclear-ID conversion does not handle anti-nuclei consistently
        // (anti-He3 and anti-alpha map to 0, anti-deuteron to an unrelated code).
        if (pdgID < 0) {
            return false;
        }
    } else {
        // EPOS.LHC-R is validated here only for nucleons, pions, and kaons.
        // CRMC's PDG conversion also accepts leptons, photons, hyperons,
        // charmed hadrons, and bottom hadrons, but those either have no EPOS.LHC-R
        // class or are not constructed with their own mass by crmc_set.
        enum { pi0 = 111,
               pi = 211,
               kaon0 = 311,
               kaon = 321,
               kaon0Long = 130,
               kaon0Short = 310,
               neutron = 2112,
               proton = 2212 };
        const auto supported{
            absPDGID == pi0 or absPDGID == pi or
            absPDGID == kaon0 or absPDGID == kaon or
            absPDGID == kaon0Long or absPDGID == kaon0Short or
            absPDGID == neutron or absPDGID == proton};
        if (not supported) {
            return false;
        }
    }
    return fInterface.crmc_pid("pdg", "nxs", pdgID, 3, 3) != 0;
}

auto EPOSLHCRService::Impl::Reseed(std::uint32_t seed) -> void {
    if (seed == 0 or seed > fgMaxSeed) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format("The EPOS.LHC-R seed {} is outside the valid range [1, {}].", seed, fgMaxSeed));
    }
    fInterface.reseed(static_cast<double>(seed));
}

auto EPOSLHCRService::Impl::ReseedForRun() -> void {
    const auto n{mp1::available() ? static_cast<std::uint64_t>(mp1::comm_world().size()) : std::uint64_t{1}};
    const auto r{mp1::available() ? static_cast<std::uint64_t>(mp1::comm_world().rank()) : std::uint64_t{0}};
    if (n == 0 or n > fgMaxSeed) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format("Cannot partition EPOS.LHC-R seeds for {} MPI ranks.", n));
    }
    const auto span{fgMaxSeed / n};
    const auto material{Mustard::Env::RandomEngine()()};
    const auto seed{std::uint64_t{1} + r * span + material % span};
    Reseed(static_cast<std::uint32_t>(seed));
}

auto EPOSLHCRService::Impl::Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    if (projectileID == 0) {
        Mustard::Geant4X::Exception<FatalException>("The EPOS.LHC-R projectile ID must not be zero.");
    }
    fInterface.crmc_set(fgHadronicInteractionEventCount, pzPerNucleon, 0., projectileID, targetID);
    fData.Clean();
    fInterface.crmc_generate(
        0, 1, fData.fNParticles, fData.fImpactParameter, fData.fPartId[0],
        fData.fPartPx[0], fData.fPartPy[0], fData.fPartPz[0],
        fData.fPartEnergy[0], fData.fPartMass[0], fData.fPartStatus[0]);
    const auto particleCount{fData.fNParticles};
    if (particleCount == 0) {
        Mustard::Geant4X::Exception<FatalException>(
            "EPOS.LHC-R produced no final-state particles; the HEPEVT capacity may have been exceeded. "
            "Increase the HEPEVT capacity and reinstall CRMC.");
    }
    if (particleCount < 0 or
        particleCount > static_cast<int>(CRMCdata::fMaxParticles)) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "EPOS.LHC-R produced {} particles, exceeding the configured HEPEVT capacity {}. "
            "Increase the HEPEVT capacity and reinstall CRMC.",
            particleCount, CRMCdata::fMaxParticles));
    }

    out.clear();
    out.reserve(particleCount);
    for (int i{}; i < particleCount; ++i) {
        if (fData.fPartStatus[i] != 1) {
            continue;
        }
        const auto id{fData.fPartId[i]};
        const Mustard::VectorLor momentum{fData.fPartPx[i], fData.fPartPy[i], fData.fPartPz[i], fData.fPartEnergy[i]};

        if (id > IonID::Base()) {
            const auto [z, a]{IonID::DecodePDG(id)};
            if (z == 0 and a > 1) {
                const auto expected{a * Mustard::PhysicalConstant::neutron_mass_c2 / CLHEP::GeV};
                if (std::abs(momentum.m() - expected) <= 1e-3 * expected) {
                    const auto neutronMomentum{momentum * (1. / a)};
                    for (int j{}; j < a; ++j) {
                        out.push_back({2112, neutronMomentum});
                    }
                    continue;
                }
            }
        }
        out.push_back({id, momentum});
    }
}

auto EPOSLHCRService::Impl::ExecutableDir() -> std::filesystem::path {
    return std::filesystem::canonical("/proc/self/exe").parent_path();
}

auto EPOSLHCRService::Impl::ParamFilePath() -> std::filesystem::path {
#if MUSAIRS_CRMC_FROM_SOURCE
    const auto exeDir{ExecutableDir()};
    const std::array<std::filesystem::path, 2> paramFileCandidate{
        exeDir / MUSAIRS_CRMC_BUILD_PARAM_RELATIVE,
        exeDir / MUSAIRS_CRMC_INSTALL_PARAM_RELATIVE};
    for (auto&& candidate : std::as_const(paramFileCandidate)) {
        if (std::filesystem::is_regular_file(candidate)) {
            return std::filesystem::weakly_canonical(candidate);
        }
    }
    Mustard::Geant4X::Exception<FatalException>(fmt::format(
        "Cannot find the CRMC parameter file relative to the executable at '{}' "
        "(tried '{}' and '{}').",
        exeDir.c_str(), paramFileCandidate[0].c_str(), paramFileCandidate[1].c_str()));
    return {};
#else
    return std::filesystem::path{MUSAIRS_CRMC_SYSTEM_PARAM_FILE};
#endif
}

auto EPOSLHCRService::Impl::DataDir(const std::filesystem::path& paramFile) -> std::filesystem::path {
#if MUSAIRS_CRMC_FROM_SOURCE
    return paramFile.parent_path();
#else
    (void)paramFile;
    return std::filesystem::path{MUSAIRS_CRMC_SYSTEM_DATA_DIR};
#endif
}

auto EPOSLHCRService::Impl::CheckData(const std::filesystem::path& paramFile, const std::filesystem::path& dataDir) -> void {
    static constexpr std::array<std::string_view, 11> tableName{
        "epos.inics", "epos.inics.nf", "epos.inidi", "epos.iniev", "epos.inirj",
        "epos.inirj.nf", "epos.initl", "idt.dt", "idresi.dt", "idky5.dt", "tables.dat"};
    std::string missing{};
    if (not std::filesystem::is_regular_file(paramFile)) {
        missing += " '";
        missing += paramFile.string();
        missing += "'";
    }
    for (auto&& table : std::as_const(tableName)) {
        const auto path{dataDir / table};
        if (not std::filesystem::is_regular_file(path)) {
            missing += " '";
            missing += path.string();
            missing += "'";
        }
    }
    if (not missing.empty()) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC data directory '{}' is incomplete; missing:{}.",
            dataDir.c_str(), missing));
    }
}

auto EPOSLHCRService::Impl::ModelID(EPOSLHCRVariant variant) -> int {
    switch (variant) {
    case EPOSLHCRVariant::Full:
        return 0;
    case EPOSLHCRVariant::NoHadronicRescattering:
        return 1;
    }
    Mustard::Geant4X::Exception<FatalException>("Unknown EPOS.LHC-R variant.");
    return -1;
}

auto EPOSLHCRService::Impl::ToFortranString(std::string_view value) -> std::array<char, 1000> {
    std::array<char, 1000> result{};
    result.fill(' ');
    if (std::ssize(value) > std::ssize(result)) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC string '{}' has length {}, exceeding the Fortran buffer size {}.",
            value, std::ssize(value), std::ssize(result)));
    }
    std::copy_n(value.begin(), std::ssize(value), result.begin());
    return result;
}

EPOSLHCRService::EPOSLHCRService(EPOSLHCRVariant variant) :
    PassiveSingleton{this},
    fImpl{std::make_unique<Impl>(variant)} {
    ReseedHook::Set(+[] {
        if (EPOSLHCRService::Available()) {
            EPOSLHCRService::Instance().ReseedForRun();
        }
    });
}

EPOSLHCRService::~EPOSLHCRService() {
    ReseedHook::Clear();
}

auto EPOSLHCRService::Variant() const -> EPOSLHCRVariant {
    return fImpl->Variant();
}

auto EPOSLHCRService::ProjectileSupported(int pdgID) const -> bool {
    return fImpl->ProjectileSupported(pdgID);
}

auto EPOSLHCRService::Reseed(std::uint32_t seed) -> void {
    fImpl->Reseed(seed);
}

auto EPOSLHCRService::ReseedForRun() -> void {
    fImpl->ReseedForRun();
}

auto EPOSLHCRService::Generate(double pzPerNucleon, int projectileID, int targetID, std::vector<FinalState>& out) -> void {
    fImpl->Generate(pzPerNucleon, projectileID, targetID, out);
}

} // namespace MusAirS::inline Physics::CRMC::inline EPOSLHCR
