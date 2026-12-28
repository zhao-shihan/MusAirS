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
#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/Projectile.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4CrossSectionDataStore.hh"
#include "G4DynamicParticle.hh"
#include "G4Element.hh"
#include "G4Isotope.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4VCrossSectionDataSet.hh"

#include "fmt/format.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <utility>

namespace MusAirSCRMC {

/// @brief Geant4 inelastic cross-section data set for dynamically created ions.
///
/// One data set is installed on the shared GenericIon inelastic process. Unlike
/// the table-bound data set, it reads the projectile from each Geant4 query:
/// projectiles with a full table entry use that table, other projectiles that
/// CRMC supports use the fast `crmc_inelastic_xs` value, and unsupported
/// projectiles keep the Geant4 cross section. Below the transition lower edge
/// the data set proxies the original Geant4 data sets. Within the transition
/// range it blends the Geant4 and CRMC isotope-level cross sections; above the
/// transition upper edge it uses the CRMC value. This data set always uses the
/// isotope-level path above the transition lower edge, so a projectile-specific
/// cross section is available for target isotope selection.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class IonInelasticCrossSectionDataSet : public G4VCrossSectionDataSet {
public:
    /// @brief Construct the data set for the shared ion inelastic process.
    /// @param table Shared cross-section table.
    /// @param service CRMC service used for the fast cross section.
    /// @param geant4Store Owning snapshot of the original Geant4 data sets.
    /// @param transitionMin Current lower transition edge in Geant4 energy units.
    /// @param transitionMax Current upper transition edge in Geant4 energy units.
    /// @throws Mustard::Geant4X::Exception<FatalException> if the Geant4 store is empty.
    IonInelasticCrossSectionDataSet(const InelasticCrossSectionTable& table, CRMCService& service,
                                    std::unique_ptr<G4CrossSectionDataStore> geant4Store,
                                    double transitionMin, double transitionMax);

    /// @brief Geant4 element-level applicability.
    auto IsElementApplicable(const G4DynamicParticle* projectile, int z, const G4Material* material = nullptr) -> bool override;
    /// @brief Geant4 isotope-level applicability.
    auto IsIsoApplicable(const G4DynamicParticle* projectile, int z, int a,
                         const G4Element* element = nullptr, const G4Material* material = nullptr) -> bool override;
    /// @brief Geant4 element-level cross section.
    auto GetElementCrossSection(const G4DynamicParticle* projectile, int z,
                                const G4Material* material = nullptr) -> double override;
    /// @brief Geant4 isotope-level cross section.
    auto GetIsoCrossSection(const G4DynamicParticle* projectile, int z, int a,
                            const G4Isotope* isotope = nullptr, const G4Element* element = nullptr, const G4Material* material = nullptr) -> double override;
    /// @brief Select a target isotope.
    /// @note Above the transition lower edge Geant4 uses isotope-level cross
    ///       sections instead; this method delegates to the Geant4 data set.
    auto SelectIsotope(const G4Element* element, double kineticEnergy, double logKineticEnergy) -> const G4Isotope* override;

    /// @brief Set the lower transition edge in Geant4 energy units.
    /// @param value New lower edge.
    auto TransitionMin(double value) -> void { fTransitionMin = value; }
    /// @brief Set the upper transition edge in Geant4 energy units.
    /// @param value New upper edge.
    auto TransitionMax(double value) -> void { fTransitionMax = value; }

private:
    auto FindElement(int z, const G4Material* material) const -> const G4Element*;
    auto ProjectileApplicable(int projectileID) const -> bool;
    auto CRMCCrossSection(int projectileID, int targetID, double energy,
                          const G4ParticleDefinition& definition) -> double;
    auto TransitionWeight(double energy) const -> double;

private:
    const InelasticCrossSectionTable& fTable;              ///< Shared cross-section table.
    CRMCService& fService;                                 ///< CRMC service.
    std::unique_ptr<G4CrossSectionDataStore> fGeant4Store; ///< Owning snapshot of the Geant4 data sets.
    G4VCrossSectionDataSet* fGeant4Last;                   ///< Last Geant4 data set in the snapshot.
    double fTransitionMin;                                 ///< Lower transition edge.
    double fTransitionMax;                                 ///< Upper transition edge.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/IonInelasticCrossSectionDataSet.inl"
