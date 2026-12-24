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
#include "G4ThreeVector.hh"
#include "G4VCrossSectionDataSet.hh"
#include "Randomize.hh"

#include "fmt/format.h"

#include <algorithm>
#include <memory>
#include <utility>

namespace MusAirSCRMC {

/// @brief Geant4 inelastic cross-section data set for a CRMC model.
///
/// All energies use Geant4 energy units and all cross sections Geant4 area
/// units. Below the transition lower edge the data set transparently proxies
/// the last reference data set, leaving Geant4's target isotope selection and
/// element/isotope branching unchanged. Within the transition range it keeps
/// the reference component and blends in the CRMC cross section with the same
/// energy weight as the final-state model; target isotope probabilities follow
/// the blended rates (1-w)σ_ref and wσ_CRMC. Above the transition upper edge it
/// uses the CRMC isotope-level cross section.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class InelasticCrossSectionDataSet : public G4VCrossSectionDataSet {
public:
    /// @brief Construct the data set for one inelastic process.
    /// @param table Shared cross-section table.
    /// @param projectile Projectile definition.
    /// @param referenceStore Owning snapshot of the original reference data sets.
    /// @param transitionMin Current lower transition edge in Geant4 energy units.
    /// @param transitionMax Current upper transition edge in Geant4 energy units.
    /// @throws Mustard::Geant4X::Exception<FatalException> if the reference store is empty.
    InelasticCrossSectionDataSet(const InelasticCrossSectionTable& table,
                                 const G4ParticleDefinition& projectile,
                                 std::unique_ptr<G4CrossSectionDataStore> referenceStore,
                                 double transitionMin,
                                 double transitionMax);

    /// @brief Geant4 element-level applicability.
    auto IsElementApplicable(const G4DynamicParticle* projectile,
                             int z,
                             const G4Material* material = nullptr) -> bool override;
    /// @brief Geant4 isotope-level applicability.
    auto IsIsoApplicable(const G4DynamicParticle* projectile,
                         int z,
                         int a,
                         const G4Element* element = nullptr,
                         const G4Material* material = nullptr) -> bool override;
    /// @brief Geant4 element-level cross section.
    /// @note Above the transition upper edge Geant4 uses the isotope-level branch;
    ///       a direct element-level call there returns the pure CRMC element cross section.
    auto GetElementCrossSection(const G4DynamicParticle* projectile,
                                int z,
                                const G4Material* material = nullptr) -> double override;
    /// @brief Geant4 isotope-level cross section.
    auto GetIsoCrossSection(const G4DynamicParticle* projectile,
                            int z,
                            int a,
                            const G4Isotope* isotope = nullptr,
                            const G4Element* element = nullptr,
                            const G4Material* material = nullptr) -> double override;
    /// @brief Select a target isotope by the applicable reference or blended rates.
    auto SelectIsotope(const G4Element* element, double kineticEnergy, double logKineticEnergy) -> const G4Isotope* override;

    /// @brief Set the lower transition edge in Geant4 energy units.
    /// @param value New lower edge.
    auto TransitionMin(double value) -> void;
    /// @brief Set the upper transition edge in Geant4 energy units.
    /// @param value New upper edge.
    auto TransitionMax(double value) -> void;

private:
    auto FindElement(int z, const G4Material* material) const -> const G4Element*;
    auto ReferenceElementCrossSection(const G4DynamicParticle& projectile,
                                      const G4Element& element,
                                      const G4Material* material) const -> double;
    auto ElementCrossSectionRates(const G4DynamicParticle& projectile,
                                  const G4Element& element,
                                  const G4Material* material,
                                  double energy) const -> std::pair<double, double>;
    auto CRMCElementCrossSection(const G4Element& element, double energy) const -> double;
    auto SampleCRMCIsotope(const G4Element& element, double energy) const -> const G4Isotope*;
    auto TransitionWeight(double energy) const -> double;

private:
    const InelasticCrossSectionTable& fTable;                 ///< Shared cross-section table.
    int fProjectileID;                                        ///< CRMC projectile identifier.
    int fProjectileMassNumber;                                ///< Projectile mass number.
    const G4ParticleDefinition* fProjectileDefinition;        ///< Projectile definition.
    std::unique_ptr<G4CrossSectionDataStore> fReferenceStore; ///< Owning snapshot of the reference data sets.
    G4VCrossSectionDataSet* fReferenceLast;                   ///< Last reference data set in the snapshot.
    double fTransitionMin;                                    ///< Lower transition edge.
    double fTransitionMax;                                    ///< Upper transition edge.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/InelasticCrossSectionDataSet.inl"
