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
#include "MusAirS/Physics/CRMC/IonID.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4DynamicParticle.hh"
#include "G4HadFinalState.hh"
#include "G4HadProjectile.hh"
#include "G4HadronicInteraction.hh"
#include "G4IonTable.hh"
#include "G4LorentzVector.hh"
#include "G4NucleiProperties.hh"
#include "G4Nucleus.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4String.hh"

#include "gtl/phmap.hpp"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace MusAirS::inline Physics::CRMC {

/// @brief Geant4 hadronic-interaction adapter for a CRMC model service.
///
/// The interaction is registered in place of the high-energy string model for a
/// shared Geant4 model group. It converts the model's final states, received
/// through CRMC, into Geant4 secondaries, deposits energy of particles without
/// a Geant4 definition locally, and protects the latter case from Geant4's
/// fatal-energy resampling check.
/// @tparam APolicy CRMC model policy.
template<CRMCPolicy APolicy>
class HadronicInteraction : public G4HadronicInteraction {
public:
    /// @brief Construct the adapter for a model policy and service.
    /// @param policy Model policy.
    /// @param service Model service.
    explicit HadronicInteraction(const APolicy& policy, typename APolicy::Service& service);

    /// @brief Generate Geant4 secondaries for one model interaction.
    /// @param projectile Incident projectile in the local frame.
    /// @param target Target nucleus.
    /// @return The final state owned by the model.
    auto ApplyYourself(const G4HadProjectile& projectile, G4Nucleus& target) -> G4HadFinalState* override;
    /// @brief Check whether the model applies to a projectile.
    /// @param projectile Incident projectile.
    /// @param target Target nucleus.
    /// @return Whether the projectile is supported by the model.
    auto IsApplicable(const G4HadProjectile& projectile, G4Nucleus& target) -> bool override;
    /// @brief Return the Geant4 fatal energy-check levels.
    /// @return Relative and absolute energy-check levels.
    auto GetFatalEnergyCheckLevels() const -> const std::pair<double, double> override;

private:
    static auto ParticleDefinition(int pdgID) -> G4ParticleDefinition*;
    static auto ProjectileID(const G4ParticleDefinition& projectile) -> int;

private:
    const APolicy& fPolicy;
    typename APolicy::Service& fService;
    G4HadFinalState fFinalState;
    std::vector<typename APolicy::Service::FinalState> fFinalStateData;
    bool fUnknownDropped;
    gtl::flat_hash_map<int, int> fUnknownCount;
};

} // namespace MusAirS::inline Physics::CRMC

#include "MusAirS/Physics/CRMC/HadronicInteraction.inl"
