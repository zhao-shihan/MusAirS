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

#include "MusAirS/Physics/CRMC/CRMCConcept.h++"
#include "MusAirS/Physics/CRMC/HadronicInteraction.h++"
#include "MusAirS/Physics/CRMC/TransitionMessenger.h++"

#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4HadronicInteraction.hh"
#include "G4HadronicParameters.hh"
#include "G4HadronicProcess.hh"
#include "G4HadronicProcessType.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4ProcessManager.hh"
#include "G4ProcessVector.hh"
#include "G4String.hh"
#include "G4TheoFSGenerator.hh"
#include "G4VHadronPhysics.hh"

#include "gtl/phmap.hpp"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace MusAirS::inline Physics::CRMC {

/// @brief Hadron physics constructor that attaches a CRMC model to hadronic model groups.
///
/// When ConstructProcess is called, the physics constructor scans Geant4's
/// inelastic hadronic processes by shared high-energy string model, validates
/// each whole group, replaces the high-energy string range above the
/// transition upper edge, and registers one model for the group. Low-energy
/// models and the reference cross sections remain unchanged. Photons, leptons,
/// and projectiles unsupported by the model are left to the reference models.
/// The transition range defaults to policy-defined values and can be changed
/// with the unit-bearing `TransitionMin` and `TransitionMax` commands in the
/// policy-defined UI directory.
/// @tparam APolicy CRMC model policy.
template<CRMCPolicy APolicy>
class HadronPhysics : public G4VHadronPhysics {
public:
    /// @brief Construct the CRMC model physics constructor.
    /// @param policy Model policy.
    /// @param variant Model variant.
    /// @param verbose Geant4 verbose level.
    explicit HadronPhysics(APolicy policy, typename APolicy::Variant variant, int verbose = 0);

    /// @brief Construct particles; the CRMC model adds no new particle definitions.
    auto ConstructParticle() -> void override {}
    /// @brief Attach the CRMC model to validated hadronic model groups.
    auto ConstructProcess() -> void override;

    /// @brief Return the lower edge of the transition range.
    auto TransitionMin() const -> auto { return fTransitionMin; }
    /// @brief Set the lower edge of the transition range.
    /// @param value New lower edge; it must not overlap the lower-energy models.
    auto TransitionMin(double value) -> void;
    /// @brief Return the upper edge of the transition range.
    auto TransitionMax() const -> auto { return fTransitionMax; }
    /// @brief Set the upper edge of the transition range.
    /// @param value New upper edge; it must stay below the high-energy models' upper limits.
    auto TransitionMax(double value) -> void;

    /// @brief Return the model policy.
    auto Policy() const -> const auto& { return fPolicy; }

private:
    /// @brief Find and register the CRMC model for the owned model groups.
    auto RegisterModels() -> void;

private:
    APolicy fPolicy;
    std::unique_ptr<typename APolicy::Service> fService;
    std::vector<std::unique_ptr<HadronicInteraction<APolicy>>> fModelData;
    std::vector<G4HadronicInteraction*> fHighModelData;
    double fTransitionMin;
    double fTransitionMax;
    double fMaxEnergy;
    double fTransitionMinLimit;
    double fTransitionMaxLimit;
    std::unique_ptr<TransitionMessenger<APolicy>> fMessenger;
    bool fProcessConstructed;
};

} // namespace MusAirS::inline Physics::CRMC

#include "MusAirS/Physics/CRMC/HadronPhysics.inl"
