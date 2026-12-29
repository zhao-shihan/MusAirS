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
#include "MusAirSCRMC/CRMCService.h++"
#include "MusAirSCRMC/Nuclide.h++"
#include "MusAirSCRMC/Projectile.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4DynamicParticle.hh"
#include "G4HadFinalState.hh"
#include "G4HadProjectile.hh"
#include "G4HadronicInteraction.hh"
#include "G4LorentzVector.hh"
#include "G4NucleiProperties.hh"
#include "G4Nucleus.hh"
#include "G4String.hh"

#include "gtl/phmap.hpp"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace MusAirSCRMC {

/// @brief Geant4 hadronic-interaction adapter for a CRMC service.
///
/// The interaction is registered in place of the high-energy string model for a
/// shared Geant4 model group. It converts the model's final states, received
/// through CRMC, into Geant4 secondaries. Nuclear clusters without a Geant4
/// definition are expanded into their constituent (anti)nucleons. This
/// expansion is a kinematic approximation: the nucleons share the cluster
/// energy and momentum equally, and Geant4 projects each nucleon onto its PDG
/// mass shell. That projection can change the total three-momentum; for very
/// soft nucleons, it can also increase their energy. CRMC forms nuclear-cluster
/// masses from free-nucleon mass sums, so the mass difference is usually small.
/// Energy that the final state does not represent, including the energy of
/// other particles without a Geant4 definition and a missing nuclear-remnant
/// energy, is deposited locally. This also protects the unknown-particle case
/// from Geant4's fatal-energy resampling check.
///
/// Projectiles unsupported by the CRMC model are delegated to the original
/// high-energy model above the transition upper edge. This lets one shared
/// Geant4 model group contain CRMC-supported and CRMC-unsupported projectiles:
/// the original high-energy model handles the unsupported projectiles below
/// the transition upper edge and again above it through this fallback, up to
/// the original high-energy model maximum.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class HadronicInteraction : public G4HadronicInteraction {
public:
    /// @brief Construct the adapter for a CRMC service.
    /// @param service CRMC service.
    /// @param fallback Original high-energy model used for unsupported projectiles.
    explicit HadronicInteraction(CRMCService& service, G4HadronicInteraction* fallback = nullptr);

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
    /// When a model final state requires a local energy deposit (a dropped
    /// particle or a missing nuclear remnant), the Geant4 energy-resampling
    /// check is disabled because the deposit is accounted for by Geant4's
    /// event-level energy balance.
    /// @return Relative and absolute energy-check levels.
    auto GetFatalEnergyCheckLevels() const -> const std::pair<double, double> override;
    /// @brief Return the Geant4 energy-momentum check levels.
    /// @return The fallback model's levels for a fallback interaction, or the base levels.
    auto GetEnergyMomentumCheckLevels() const -> std::pair<double, double> override;

private:
    CRMCService& fService;                                ///< CRMC service.
    G4HadronicInteraction* fFallback;                     ///< Original high-energy model, or nullptr.
    double fFallbackMaxEnergy;                            ///< Original high-energy model maximum energy.
    G4HadFinalState fFinalState;                          ///< Reused Geant4 final state.
    std::vector<CRMCService::FinalState> fFinalStateList; ///< Reused model final-state buffer.
    bool fUnknownDropped;                                 ///< Whether the last interaction dropped an unknown particle.
    bool fEnergyDeficit;                                  ///< Whether the last interaction deposited a significant energy deficit locally.
    bool fFallbackUsed;                                   ///< Whether the last interaction used the fallback model.
    gtl::flat_hash_map<int, int> fUnknownCount;           ///< Number of dropped particles per PDG ID.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/HadronicInteraction.inl"
