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

namespace MusAirSCRMC {

template<CRMCConfiguration AConfiguration>
HadronPhysics<AConfiguration>::HadronPhysics(int verbose) :
    G4VHadronPhysics{G4String{AConfiguration::name}, verbose},
    fService{std::make_unique<typename AConfiguration::Service>()},
    fCRMCModels{},
    fHighEnergyModels{},
    fCrossSectionTable{},
    fCrossSectionDataSets{},
    fTransitionMin{AConfiguration::defaultTransitionMin},
    fTransitionMax{AConfiguration::defaultTransitionMax},
    fMaxEnergy{CurrentMaxEnergy()},
    fTransitionMinLimit{},
    fTransitionMaxLimit{std::numeric_limits<double>::infinity()},
    fMessenger{std::make_unique<TransitionMessenger<AConfiguration>>(*this)},
    fProcessConstructed{} {}

template<CRMCConfiguration AConfiguration>
template<typename AVariant>
    requires std::constructible_from<typename AConfiguration::Service, AVariant>
HadronPhysics<AConfiguration>::HadronPhysics(AVariant variant, int verbose) :
    G4VHadronPhysics{G4String{AConfiguration::name}, verbose},
    fService{std::make_unique<typename AConfiguration::Service>(std::move(variant))},
    fCRMCModels{},
    fHighEnergyModels{},
    fCrossSectionTable{},
    fCrossSectionDataSets{},
    fTransitionMin{AConfiguration::defaultTransitionMin},
    fTransitionMax{AConfiguration::defaultTransitionMax},
    fMaxEnergy{CurrentMaxEnergy()},
    fTransitionMinLimit{},
    fTransitionMaxLimit{std::numeric_limits<double>::infinity()},
    fMessenger{std::make_unique<TransitionMessenger<AConfiguration>>(*this)},
    fProcessConstructed{} {}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::ConstructProcess() -> void {
    if (fProcessConstructed) [[unlikely]] {
        return;
    }
    const auto hadronicMax{G4HadronicParameters::Instance()->GetMaxEnergy()};
    if (hadronicMax > AConfiguration::maxEnergy) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The Geant4 hadronic maximum energy {:.6g} GeV exceeds the {} limit {:.6g} GeV; "
            "reduce /process/had/maxEnergy.",
            hadronicMax / CLHEP::GeV, AConfiguration::name,
            AConfiguration::maxEnergy / CLHEP::GeV));
    }
    fMaxEnergy = CurrentMaxEnergy();
    ValidateBasicTransition();
    RegisterModels();
    fProcessConstructed = true;
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::TransitionMin(double value) -> void {
    fMaxEnergy = CurrentMaxEnergy();
    fTransitionMin = value;
    if (fProcessConstructed) {
        CheckTransition();
        ApplyTransition();
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::TransitionMax(double value) -> void {
    fMaxEnergy = CurrentMaxEnergy();
    fTransitionMax = value;
    if (fProcessConstructed) {
        CheckTransition();
        ApplyTransition();
    }
}

template<CRMCConfiguration AConfiguration>
HadronPhysics<AConfiguration>::ModelGroup::ModelGroup(double highModelMax) :
    entries{},
    lowerModelMax{},
    highModelMax{highModelMax},
    ineligibleReason{} {}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::CurrentMaxEnergy() const -> double {
    return std::min(AConfiguration::maxEnergy, G4HadronicParameters::Instance()->GetMaxEnergy());
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::ValidateBasicTransition() const -> void {
    if (not std::isfinite(fTransitionMin) or not std::isfinite(fTransitionMax) or
        fTransitionMin <= 0 or fTransitionMin >= fTransitionMax) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition lower edge {:.6g} GeV must be positive and below the upper edge {:.6g} GeV.",
            AConfiguration::name, fTransitionMin / CLHEP::GeV, fTransitionMax / CLHEP::GeV));
    }
    if (fTransitionMin < AConfiguration::minTransitionEnergy) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition lower edge {:.6g} GeV must be at least {:.6g} GeV.",
            AConfiguration::name, fTransitionMin / CLHEP::GeV,
            AConfiguration::minTransitionEnergy / CLHEP::GeV));
    }
    if (fTransitionMax >= fMaxEnergy) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition upper edge {:.6g} GeV must be below the {} maximum {:.6g} GeV.",
            AConfiguration::name, fTransitionMax / CLHEP::GeV,
            AConfiguration::name, fMaxEnergy / CLHEP::GeV));
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::ValidateTransitionLimits() const -> void {
    if (fTransitionMinLimit > 0 and fTransitionMin <= fTransitionMinLimit) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition lower edge {:.6g} GeV must be above the lower-energy model limit {:.6g} GeV.",
            AConfiguration::name, fTransitionMin / CLHEP::GeV,
            fTransitionMinLimit / CLHEP::GeV));
    }
    if (std::isfinite(fTransitionMaxLimit) and fTransitionMax >= fTransitionMaxLimit) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition upper edge {:.6g} GeV must be below the high-energy model maximum {:.6g} GeV.",
            AConfiguration::name, fTransitionMax / CLHEP::GeV,
            fTransitionMaxLimit / CLHEP::GeV));
    }
    if (fCrossSectionTable != nullptr and
        (fCrossSectionTable->EnergyMin() > fTransitionMin or
         fCrossSectionTable->EnergyMax() < fMaxEnergy)) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} cross-section table range [{:.6g}, {:.6g}] GeV per nucleon does not cover "
            "the required range [{:.6g}, {:.6g}] GeV per nucleon.",
            AConfiguration::name,
            fCrossSectionTable->EnergyMin() / CLHEP::GeV,
            fCrossSectionTable->EnergyMax() / CLHEP::GeV,
            fTransitionMin / CLHEP::GeV, fMaxEnergy / CLHEP::GeV));
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::CheckTransition() const -> void {
    ValidateBasicTransition();
    ValidateTransitionLimits();
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::ApplyTransition() -> void {
    for (auto&& model : fCRMCModels) {
        model->SetMinEnergy(fTransitionMin);
    }
    for (auto&& high : std::as_const(fHighEnergyModels)) {
        high->SetMaxEnergy(fTransitionMax);
    }
    for (auto&& dataSet : fCrossSectionDataSets) {
        dataSet->TransitionMin(fTransitionMin);
        dataSet->TransitionMax(fTransitionMax);
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::CollectModelGroups() const -> std::pair<ModelGroupMap, HighModelSet> {
    ModelGroupMap groups{};
    HighModelSet invalidHighModels{};

    const auto hadronicParticle{[](const G4ParticleDefinition& particle) {
        const auto& type{particle.GetParticleType()};
        return type == "baryon" or type == "meson" or type == "nucleus" or type == "ion";
    }};

    const auto particleTable{G4ParticleTable::GetParticleTable()};
    const auto particleIterator{particleTable->GetIterator()};
    particleIterator->reset();
    while ((*particleIterator)()) {
        const auto particle{particleIterator->value()};
        if (not hadronicParticle(*particle)) {
            continue;
        }
        const auto processManager{particle->GetProcessManager()};
        if (processManager == nullptr) [[unlikely]] {
            continue;
        }
        const auto processVector{processManager->GetProcessList()};
        if (processVector == nullptr) [[unlikely]] {
            continue;
        }
        const auto processCount{std::ssize(*processVector)};
        for (int i{}; i < processCount; ++i) {
            const auto process{dynamic_cast<G4HadronicProcess*>((*processVector)[i])};
            if (process == nullptr or process->GetProcessSubType() != fHadronInelastic) {
                continue;
            }
            const auto& interactionList{process->GetHadronicInteractionList()};
            std::vector<G4HadronicInteraction*> highModels{};
            for (auto&& model : std::as_const(interactionList)) {
                if (model->GetMaxEnergy() > fTransitionMax) {
                    highModels.push_back(model);
                }
            }
            if (ssize(highModels) > 1) [[unlikely]] {
                invalidHighModels.insert(highModels.begin(), highModels.end());
                continue;
            }
            if (highModels.empty()) {
                continue;
            }
            const auto high{highModels.front()};
            auto& group{groups.try_emplace(high, high->GetMaxEnergy()).first->second};
            group.entries.push_back({process, particle});

            if (dynamic_cast<const G4TheoFSGenerator*>(high) == nullptr) {
                group.ineligibleReason = fmt::format(
                    "the high-energy model '{}' is not a high-energy string generator", high->GetModelName());
            }
            for (auto&& model : std::as_const(interactionList)) {
                if (model != high) {
                    group.lowerModelMax = std::max(group.lowerModelMax, model->GetMaxEnergy());
                }
            }
            const auto pdgID{particle->GetPDGEncoding()};
            if (pdgID != 0 and not fService->ProjectileSupported(pdgID)) {
                group.ineligibleReason = fmt::format(
                    "the projectile '{}' is not supported by {}", particle->GetParticleName(), AConfiguration::name);
            }
        }
    }
    return {std::move(groups), std::move(invalidHighModels)};
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::SelectModelGroups(
    const ModelGroupMap& groups, const HighModelSet& invalidHighModels) -> std::pair<CandidateHighModels, int> {
    CandidateHighModels candidates{};
    candidates.reserve(groups.size());
    int skippedGroupCount{};
    for (auto&& [high, group] : groups) {
        if (invalidHighModels.contains(high)) [[unlikely]] {
            ++skippedGroupCount;
            Mustard::MasterPrintLn<'I'>(
                "{}: skipping the '{}' group because a process has multiple high-energy models.",
                AConfiguration::name, high->GetModelName());
            continue;
        }
        if (not group.Eligible()) {
            ++skippedGroupCount;
            Mustard::MasterPrintLn<'I'>(
                "{}: skipping the '{}' group: {}.",
                AConfiguration::name, high->GetModelName(), group.ineligibleReason);
            continue;
        }
        candidates.push_back(high);
        fTransitionMinLimit = std::max(fTransitionMinLimit, group.lowerModelMax);
        fTransitionMaxLimit = std::min(fTransitionMaxLimit, group.highModelMax);
    }
    return {std::move(candidates), skippedGroupCount};
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::SelectCrossSectionEntries(
    const CandidateHighModels& candidates, const ModelGroupMap& groups) const -> CrossSectionEntries {
    CrossSectionEntries entries{};
    const auto& tableProjectiles{AConfiguration::tableProjectiles};
    for (auto&& high : candidates) {
        for (auto&& entry : groups.at(high).entries) {
            const auto pdgID{entry.projectile->GetPDGEncoding()};
            if (pdgID == 0) [[unlikely]] {
                continue;
            }
            if (pdgID < 0 and std::abs(pdgID) > Nuclide::PDGIonBase()) [[unlikely]] {
                continue;
            }
            if (std::ranges::find(tableProjectiles, Projectile::CRMCID(*entry.projectile)) ==
                tableProjectiles.end()) {
                continue;
            }
            entries.push_back(entry);
        }
    }
    return entries;
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::LoadCrossSectionTable() -> std::filesystem::path {
    const auto tableFile{TableFilePath()};
    fCrossSectionTable = std::make_unique<InelasticCrossSectionTable>(tableFile);
    if (fCrossSectionTable->ModelName() != AConfiguration::name) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The inelastic cross-section table '{}' is for model '{}', expected '{}'.",
            tableFile.string(), fCrossSectionTable->ModelName(), AConfiguration::name));
    }
    for (auto&& projectileID : AConfiguration::tableProjectiles) {
        if (not fCrossSectionTable->ProjectileTabulated(projectileID)) {
            Mustard::Geant4X::Exception<FatalException>(fmt::format(
                "The inelastic cross-section table '{}' has no entry for projectile ID {}.",
                tableFile.string(), projectileID));
        }
    }
    return tableFile;
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::ValidateTableTargets(const std::filesystem::path& tableFile) const -> void {
    for (auto&& material : GeometryMaterials()) {
        const auto elementCount{static_cast<int>(material->GetNumberOfElements())};
        for (int i{}; i < elementCount; ++i) {
            const auto element{material->GetElement(i)};
            const auto isotopeCount{static_cast<int>(element->GetNumberOfIsotopes())};
            for (int j{}; j < isotopeCount; ++j) {
                const auto isotope{element->GetIsotope(j)};
                const Nuclide target{isotope->GetZ(), isotope->GetN()};
                if (not fCrossSectionTable->TargetTabulated(target)) {
                    Mustard::Geant4X::Exception<FatalException>(fmt::format(
                        "The inelastic cross-section table '{}' has no entry for target nuclide "
                        "({}, {}) used by material '{}' element '{}'.",
                        tableFile.string(), target.z, target.a, material->GetName(), element->GetName()));
                }
            }
        }
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::InstallCrossSectionDataSets(
    const CrossSectionEntries& entries, const std::filesystem::path& tableFile) -> void {
    fCrossSectionDataSets.reserve(entries.size());
    for (auto&& entry : entries) {
        const auto processStore{entry.process->GetCrossSectionDataStore()};
        if (processStore == nullptr) {
            Mustard::Geant4X::Exception<FatalException>(fmt::format(
                "The inelastic process for '{}' has no cross-section data store.",
                entry.projectile->GetParticleName()));
        }
        // Snapshot the Geant4 data sets before adding the CRMC data set, so the
        // data set can evaluate the Geant4 component at any transition.
        auto geant4Store{std::make_unique<G4CrossSectionDataStore>()};
        for (auto&& data : std::as_const(processStore->GetDataSetList())) {
            geant4Store->AddDataSet(data);
        }
        auto dataSet{std::make_unique<InelasticCrossSectionDataSet<AConfiguration>>(
            *fCrossSectionTable, *entry.projectile, std::move(geant4Store),
            fTransitionMin, fTransitionMax)};
        processStore->AddDataSet(dataSet.get());
        fCrossSectionDataSets.push_back(std::move(dataSet));
    }
    Mustard::MasterPrintLn<'I'>(
        "{}: loaded the inelastic cross-section table '{}' with {} projectile(s), "
        "{} target isotope(s), and {} energy point(s) over [{:.6g}, {:.6g}] GeV per nucleon.",
        AConfiguration::name, tableFile.string(),
        fCrossSectionTable->ProjectileCount(), fCrossSectionTable->TargetCount(),
        fCrossSectionTable->PointCount(),
        fCrossSectionTable->EnergyMin() / CLHEP::GeV,
        fCrossSectionTable->EnergyMax() / CLHEP::GeV);
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::RegisterHadronicInteractions(
    const CandidateHighModels& candidates, const ModelGroupMap& groups) -> int {
    fCRMCModels.reserve(candidates.size());
    fHighEnergyModels.reserve(candidates.size());
    for (auto&& high : candidates) {
        auto model{std::make_unique<HadronicInteraction<AConfiguration>>(*fService)};
        model->SetMinEnergy(fTransitionMin);
        model->SetMaxEnergy(fMaxEnergy);
        for (auto&& entry : groups.at(high).entries) {
            entry.process->RegisterMe(model.get());
        }
        high->SetMaxEnergy(fTransitionMax);
        fHighEnergyModels.push_back(high);
        fCRMCModels.push_back(std::move(model));
    }
    return ssize(fCRMCModels);
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::RegisterModels() -> void {
    fTransitionMinLimit = 0.;
    fTransitionMaxLimit = std::numeric_limits<double>::infinity();

    const auto [groups, invalidHighModels]{CollectModelGroups()};
    const auto [candidateHighModels, skippedGroupCount]{SelectModelGroups(groups, invalidHighModels)};
    const auto crossSectionEntries{SelectCrossSectionEntries(candidateHighModels, groups)};

    std::filesystem::path tableFile{};
    if (not crossSectionEntries.empty()) {
        tableFile = LoadCrossSectionTable();
    }
    ValidateTransitionLimits();

    const auto registeredGroupCount{RegisterHadronicInteractions(candidateHighModels, groups)};
    if (registeredGroupCount == 0) [[unlikely]] {
        Mustard::Geant4X::MasterException<JustWarning>(fmt::format(
            "No hadronic model group was eligible for {}; the model will not be used.",
            AConfiguration::name));
    }
    Mustard::MasterPrintLn<'I'>(
        "{}: registered {} for {} Geant4 model group(s); skipped {} group(s).",
        AConfiguration::name, AConfiguration::name, registeredGroupCount, skippedGroupCount);

    if (not crossSectionEntries.empty()) {
        ValidateTableTargets(tableFile);
        InstallCrossSectionDataSets(crossSectionEntries, tableFile);
    }
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::TableFilePath() -> std::filesystem::path {
    std::string value;
    try {
        value = envparse::parse<envparse::not_set_option::left_blank>(
            "${MUSAIRS_CRMC_CROSS_SECTION_TABLE}");
    } catch (const std::exception& error) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "Cannot parse MUSAIRS_CRMC_CROSS_SECTION_TABLE: {}. Source the {} environment script.",
            error.what(), AConfiguration::environmentScriptName));
    }
    if (value.empty()) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The CRMC cross-section table environment variable MUSAIRS_CRMC_CROSS_SECTION_TABLE is not set. "
            "Source the {} environment script.",
            AConfiguration::environmentScriptName));
    }
    return std::filesystem::path{value};
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::GeometryMaterials() -> std::vector<const G4Material*> {
    std::vector<const G4Material*> materials;
    const auto transportation{G4TransportationManager::GetTransportationManager()};
    const auto worldCount{static_cast<int>(transportation->GetNoWorlds())};
    auto worldIt{transportation->GetWorldsIterator()};
    for (int i{}; i < worldCount; ++i, ++worldIt) {
        if (*worldIt != nullptr) {
            CollectVolumeMaterials(**worldIt, materials);
        }
    }
    return materials;
}

template<CRMCConfiguration AConfiguration>
auto HadronPhysics<AConfiguration>::CollectVolumeMaterials(
    const G4VPhysicalVolume& volume,
    std::vector<const G4Material*>& materials) -> void {
    const auto logical{volume.GetLogicalVolume()};
    if (logical == nullptr) {
        return;
    }
    const auto material{logical->GetMaterial()};
    if (material != nullptr and
        std::find(materials.begin(), materials.end(), material) == materials.end()) {
        materials.push_back(material);
    }
    const auto daughterCount{static_cast<int>(logical->GetNoDaughters())};
    for (int i{}; i < daughterCount; ++i) {
        const auto daughter{logical->GetDaughter(i)};
        if (daughter != nullptr) {
            CollectVolumeMaterials(*daughter, materials);
        }
    }
}

} // namespace MusAirSCRMC
