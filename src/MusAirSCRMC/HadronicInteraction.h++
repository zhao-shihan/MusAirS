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

#include "MusAirSCRMC/CRMCConcept.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"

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

namespace MusAirSCRMC {

/// @brief Geant4 hadronic-interaction adapter for a CRMC model service.
///
/// The interaction is registered in place of the high-energy string model for a
/// shared Geant4 model group. It converts the model's final states, received
/// through CRMC, into Geant4 secondaries and deposits locally any initial
/// energy that the final state does not represent: the energy of particles
/// without a Geant4 definition and a missing nuclear-remnant energy. This also
/// protects the unknown-particle case from Geant4's fatal-energy resampling
/// check.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class HadronicInteraction : public G4HadronicInteraction {
public:
    /// @brief Construct the adapter for a model service.
    /// @param service Model service.
    explicit HadronicInteraction(typename AConfiguration::Service& service);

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
    ///
    /// When a model final state requires a local energy deposit (an unmapped
    /// particle or a missing nuclear remnant), the Geant4 energy-resampling
    /// check is disabled because the deposit is accounted for by Geant4's
    /// event-level energy balance.
    /// @return Relative and absolute energy-check levels.
    auto GetFatalEnergyCheckLevels() const -> const std::pair<double, double> override;

private:
    static auto ParticleDefinition(int pdgID) -> G4ParticleDefinition*;

private:
    typename AConfiguration::Service& fService;                                ///< CRMC model service.
    G4HadFinalState fFinalState;                                               ///< Reused Geant4 final state.
    std::vector<typename AConfiguration::Service::FinalState> fFinalStateList; ///< Reused model final-state buffer.
    bool fUnknownDropped;                                                      ///< Whether the last interaction dropped an unknown particle.
    bool fEnergyDeficit;                                                       ///< Whether the last interaction deposited a significant energy deficit locally.
    gtl::flat_hash_map<int, int> fUnknownCount;                                ///< Number of dropped particles per PDG ID.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/HadronicInteraction.inl"
