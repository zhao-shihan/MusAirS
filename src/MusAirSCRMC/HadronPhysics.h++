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
#include "MusAirSCRMC/HadronicInteraction.h++"
#include "MusAirSCRMC/InelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/InelasticCrossSectionTable.h++"
#include "MusAirSCRMC/IonInelasticCrossSectionDataSet.h++"
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSCRMC/TransitionMessenger.h++"

#include "Mustard/Geant4X/Management/Exception.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "G4CrossSectionDataStore.hh"
#include "G4Element.hh"
#include "G4HadronicInteraction.hh"
#include "G4HadronicParameters.hh"
#include "G4HadronicProcess.hh"
#include "G4HadronicProcessType.hh"
#include "G4Isotope.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4ProcessManager.hh"
#include "G4ProcessVector.hh"
#include "G4String.hh"
#include "G4TheoFSGenerator.hh"
#include "G4TransportationManager.hh"
#include "G4VHadronPhysics.hh"
#include "G4VPhysicalVolume.hh"

#include "gtl/phmap.hpp"

#include "gsl/gsl"

#include "fmt/format.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace MusAirSCRMC {

/// @brief Hadron physics constructor that attaches a CRMC model to hadronic model groups.
///
/// When ConstructProcess is called, the constructor scans Geant4's inelastic
/// hadronic processes by shared high-energy string model, validates the group
/// structure and requires at least one CRMC-supported projectile, caps the
/// high-energy string model at the transition upper edge, and registers one
/// model instance for the group. For projectiles in the
/// configuration's projectilesWithCRMCXS list, it also loads the pre-generated
/// CRMC inelastic cross-section table and installs a data set: the Geant4
/// cross section is used below the transition lower edge, the Geant4 and CRMC
/// cross sections are blended over the transition range, and the CRMC
/// isotope-level cross section is used above it. Low-energy models and the
/// Geant4 cross sections below the transition remain unchanged. The shared
/// ion inelastic process gets a data set that chooses the table or the fast
/// CRMC cross section for each dynamically created ion.
///
/// Other model-supported positive projectiles use the CRMC final-state model and
/// the fast CRMC cross section (up to the model's mass-number limit). A group
/// can contain both CRMC-supported and CRMC-unsupported projectiles; the
/// unsupported ones fall back to the original high-energy model above the
/// transition upper edge. Elastic scattering is not replaced and keeps the
/// Geant4 models and cross sections. Photons, leptons and projectiles unsupported
/// by the model use the Geant4 path; unsupported members of an otherwise
/// eligible group use the original high-energy model through the adapter's
/// fallback above the transition upper edge. For each projectile in
/// projectilesWithCRMCXS and each target isotope present in a placed geometry
/// material (main world and parallel worlds), the loaded table must contain an
/// entry; otherwise table validation is fatal.
///
/// The transition range defaults to configuration-defined values and can be
/// changed with the unit-bearing `TransitionMin` and `TransitionMax` commands in
/// the configuration-defined UI directory. An invalid range is fatal.
/// @tparam AConfiguration CRMC model configuration.
template<CRMCConfiguration AConfiguration>
class HadronPhysics : public G4VHadronPhysics {
public:
    /// @brief Construct a variantless CRMC model physics constructor.
    /// @param verbose Geant4 verbose level.
    explicit HadronPhysics(int verbose = 0)
        requires CRMCVariantlessConfiguration<AConfiguration>;
    /// @brief Construct the CRMC model physics constructor for one model variant.
    /// @param variant Model variant.
    /// @param verbose Geant4 verbose level.
    template<typename AVariant>
        requires CRMCVariantConfigurationFor<AConfiguration, AVariant>
    explicit HadronPhysics(AVariant variant, int verbose = 0);

    /// @brief Construct particles; the CRMC model adds no new particle definitions.
    auto ConstructParticle() -> void override {}
    /// @brief Attach the CRMC model to validated hadronic model groups.
    auto ConstructProcess() -> void override;

    /// @brief Return the lower edge of the transition range.
    auto TransitionMin() const -> auto { return fTransitionMin; }
    /// @brief Set the lower edge of the transition range.
    /// @param value New lower edge; validated at construction or after the physics is built.
    auto TransitionMin(double value) -> void;
    /// @brief Return the upper edge of the transition range.
    auto TransitionMax() const -> auto { return fTransitionMax; }
    /// @brief Set the upper edge of the transition range.
    /// @param value New upper edge; validated at construction or after the physics is built.
    auto TransitionMax(double value) -> void;

private:
    /// @brief One inelastic process and its projectile.
    struct ProcessEntry {
        G4HadronicProcess* process;             ///< Inelastic process to attach the model to.
        const G4ParticleDefinition* projectile; ///< Projectile the process belongs to.
    };

    /// @brief Inelastic processes sharing one high-energy string model instance.
    struct ModelGroup {
        explicit ModelGroup(double highModelMax);
        auto Eligible() const -> bool { return ineligibleReason.empty(); }

    public:
        std::vector<ProcessEntry> entries; ///< Processes in the group.
        double lowerModelMax;              ///< Largest upper limit among the lower-energy models.
        double highModelMax;               ///< Upper limit of the high-energy model.
        std::string ineligibleReason;      ///< Why the group cannot use the model, or empty if eligible.
    };

    using ModelGroupMap = gtl::flat_hash_map<G4HadronicInteraction*, ModelGroup>;
    using HighModelSet = gtl::flat_hash_set<G4HadronicInteraction*>;
    using CrossSectionEntries = std::vector<ProcessEntry>;
    using CandidateHighModels = std::vector<G4HadronicInteraction*>;

private:
    /// @brief Return min(configuration maximum energy, current Geant4 hadronic maximum energy).
    auto CurrentMaxEnergy() const -> double;
    /// @brief Validate the transition range against energy-range and configuration limits.
    auto ValidateBasicTransition() const -> void;
    /// @brief Validate the transition range against discovered models and the table.
    auto ValidateTransitionLimits() const -> void;
    /// @brief Validate the complete transition range.
    auto CheckTransition() const -> void;
    /// @brief Apply the current transition range to models, high-energy models and data sets.
    auto ApplyTransition() -> void;
    /// @brief Scan inelastic processes and collect them by high-energy model.
    /// @return Model groups and high-energy models that appear more than once in a process.
    auto CollectModelGroups() const -> std::pair<ModelGroupMap, HighModelSet>;
    /// @brief Select eligible model groups and update the transition limits.
    /// @param groups Collected model groups.
    /// @param invalidHighModels High-energy models excluded by multiple-model processes.
    /// @return Candidate high-energy models and the number of skipped groups.
    auto SelectModelGroups(const ModelGroupMap& groups, const HighModelSet& invalidHighModels) -> std::pair<CandidateHighModels, int>;
    /// @brief Select process entries whose projectile has a CRMC cross-section table.
    /// @param candidates Eligible high-energy models.
    /// @param groups Collected model groups.
    /// @return Process entries with a projectile in projectilesWithCRMCXS.
    auto SelectCrossSectionEntries(const CandidateHighModels& candidates, const ModelGroupMap& groups) const -> CrossSectionEntries;
    /// @brief Select shared ion-inelastic processes for the dynamic ion data set.
    /// @param candidates Eligible high-energy models.
    /// @param groups Collected model groups.
    /// @return Process entries for the GenericIon placeholder.
    auto SelectIonCrossSectionEntries(const CandidateHighModels& candidates, const ModelGroupMap& groups) const -> CrossSectionEntries;
    /// @brief Load the cross-section table and validate its model and projectile set.
    /// @return Path of the loaded table.
    auto LoadCrossSectionTable() -> std::filesystem::path;
    /// @brief Validate the table targets against placed geometry materials.
    /// @param tableFile Path of the loaded table, used in error messages.
    auto ValidateTableTargets(const std::filesystem::path& tableFile) const -> void;
    /// @brief Install CRMC cross-section data sets on the selected processes.
    /// @param entries Process entries whose projectile has a CRMC cross-section table.
    /// @param tableFile Path of the loaded table, used in the log message.
    auto InstallCrossSectionDataSets(const CrossSectionEntries& entries, const std::filesystem::path& tableFile) -> void;
    /// @brief Install dynamic ion cross-section data sets on the shared ion process.
    /// @param entries Process entries for the GenericIon placeholder.
    auto InstallIonCrossSectionDataSets(const CrossSectionEntries& entries) -> void;
    /// @brief Register one CRMC interaction instance per candidate model group.
    /// @param candidates Eligible high-energy models.
    /// @param groups Collected model groups.
    /// @return Number of registered model groups.
    auto RegisterHadronicInteractions(const CandidateHighModels& candidates, const ModelGroupMap& groups) -> int;
    /// @brief Find and register the CRMC model for the owned model groups.
    auto RegisterModels() -> void;

    /// @brief Return the path of the pre-generated inelastic cross-section table.
    static auto TableFilePath() -> std::filesystem::path;
    /// @brief Return the materials used by placed geometry volumes.
    static auto GeometryMaterials() -> std::vector<const G4Material*>;
    /// @brief Recursively collect materials from a placed volume tree.
    static auto CollectVolumeMaterials(const G4VPhysicalVolume& volume, std::vector<const G4Material*>& materials) -> void;

private:
    std::unique_ptr<CRMCService> fService;                                                                  ///< CRMC service.
    std::vector<std::unique_ptr<HadronicInteraction<AConfiguration>>> fCRMCModels;                          ///< Registered CRMC models.
    std::vector<G4HadronicInteraction*> fHighEnergyModels;                                                  ///< Capped high-energy models.
    std::unique_ptr<InelasticCrossSectionTable> fCrossSectionTable;                                         ///< Shared cross-section table.
    std::vector<std::unique_ptr<InelasticCrossSectionDataSet<AConfiguration>>> fCrossSectionDataSets;       ///< Installed cross-section data sets.
    std::vector<std::unique_ptr<IonInelasticCrossSectionDataSet<AConfiguration>>> fIonCrossSectionDataSets; ///< Installed dynamic ion data sets.
    double fTransitionMin;                                                                                  ///< Lower edge of the transition range.
    double fTransitionMax;                                                                                  ///< Upper edge of the transition range.
    double fMaxEnergy;                                                                                      ///< Effective maximum energy of the model.
    double fTransitionMinLimit;                                                                             ///< Lower bound on the transition lower edge.
    double fTransitionMaxLimit;                                                                             ///< Upper bound on the transition upper edge.
    std::unique_ptr<TransitionMessenger<AConfiguration>> fMessenger;                                        ///< Transition range UI messenger.
    bool fProcessConstructed;                                                                               ///< Whether ConstructProcess has run.
};

} // namespace MusAirSCRMC

#include "MusAirSCRMC/HadronPhysics.inl"
