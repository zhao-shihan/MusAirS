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

namespace MusAirS::inline Physics::CRMC {

template<CRMCPolicy APolicy>
HadronPhysics<APolicy>::HadronPhysics(APolicy policy, typename APolicy::Variant variant, int verbose) :
    G4VHadronPhysics{G4String{policy.name}, verbose},
    fPolicy{std::move(policy)},
    fService{std::make_unique<typename APolicy::Service>(variant)},
    fModelData{},
    fHighModelData{},
    fTransitionMin{fPolicy.defaultTransitionMin},
    fTransitionMax{fPolicy.defaultTransitionMax},
    fMaxEnergy{std::min(fPolicy.maxEnergy, G4HadronicParameters::Instance()->GetMaxEnergy())},
    fTransitionMinLimit{0.},
    fTransitionMaxLimit{std::numeric_limits<double>::infinity()},
    fMessenger{std::make_unique<TransitionMessenger<APolicy>>(*this)},
    fProcessConstructed{false} {}

template<CRMCPolicy APolicy>
auto HadronPhysics<APolicy>::ConstructProcess() -> void {
    if (fProcessConstructed) {
        return;
    }
    fProcessConstructed = true;
    const auto hadronicMax{G4HadronicParameters::Instance()->GetMaxEnergy()};
    if (hadronicMax > fPolicy.maxEnergy) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The Geant4 hadronic maximum energy {:.6g} GeV exceeds the {} limit {:.6g} GeV; "
            "reduce /process/had/maxEnergy.",
            hadronicMax / CLHEP::GeV, fPolicy.name, fPolicy.maxEnergy / CLHEP::GeV));
    }
    fMaxEnergy = std::min(fPolicy.maxEnergy, hadronicMax);
    if (fTransitionMin <= 0 or fTransitionMin >= fTransitionMax or fTransitionMax >= fMaxEnergy) {
        Mustard::Geant4X::Exception<FatalException>(fmt::format(
            "The {} transition range [{:.6g}, {:.6g}) GeV is empty or reaches the {} maximum {:.6g} GeV.",
            fPolicy.name, fTransitionMin / CLHEP::GeV, fTransitionMax / CLHEP::GeV, fPolicy.name, fMaxEnergy / CLHEP::GeV));
    }
    RegisterModels();
}

template<CRMCPolicy APolicy>
auto HadronPhysics<APolicy>::TransitionMin(double value) -> void {
    if (not std::isfinite(value) or value <= 0 or value >= fTransitionMax or value >= fMaxEnergy or value < fTransitionMinLimit) {
        Mustard::Geant4X::MasterException<JustWarning>(fmt::format(
            "The {} transition lower edge {:.6g} GeV must be finite, at least {:.6g} GeV, "
            "below the upper edge {:.6g} GeV, and below the {} maximum {:.6g} GeV.",
            fPolicy.name, value / CLHEP::GeV, fTransitionMinLimit / CLHEP::GeV, fTransitionMax / CLHEP::GeV,
            fPolicy.name, fMaxEnergy / CLHEP::GeV));
        return;
    }
    fTransitionMin = value;
    for (auto&& model : std::as_const(fModelData)) {
        model->SetMinEnergy(fTransitionMin);
    }
}

template<CRMCPolicy APolicy>
auto HadronPhysics<APolicy>::TransitionMax(double value) -> void {
    if (not std::isfinite(value) or value <= fTransitionMin or value >= fMaxEnergy or value >= fTransitionMaxLimit) {
        Mustard::Geant4X::MasterException<JustWarning>(fmt::format(
            "The {} transition upper edge {:.6g} GeV must be finite, above the lower edge {:.6g} GeV, "
            "below the {} maximum {:.6g} GeV, and below the high-energy model maximum {:.6g} GeV.",
            fPolicy.name, value / CLHEP::GeV, fTransitionMin / CLHEP::GeV, fPolicy.name,
            fMaxEnergy / CLHEP::GeV, fTransitionMaxLimit / CLHEP::GeV));
        return;
    }
    fTransitionMax = value;
    for (auto&& high : std::as_const(fHighModelData)) {
        high->SetMaxEnergy(fTransitionMax);
    }
}

template<CRMCPolicy APolicy>
auto HadronPhysics<APolicy>::RegisterModels() -> void {
    struct Entry {
        G4HadronicProcess* process;
        const G4ParticleDefinition* projectile;
    };
    struct Group {
        G4HadronicInteraction* high;
        std::vector<Entry> entryData;
        bool eligible;
        std::string reason;
    };

    gtl::flat_hash_map<G4HadronicInteraction*, Group> groupMap{};
    gtl::flat_hash_set<G4HadronicInteraction*> invalidHigh{};

    const auto particleTable{G4ParticleTable::GetParticleTable()};
    const auto particleIterator{particleTable->GetIterator()};
    particleIterator->reset();
    while ((*particleIterator)()) {
        const auto particle{particleIterator->value()};
        const auto& particleType{particle->GetParticleType()};
        if (particleType == "lepton" or particleType == "gamma") {
            continue;
        }
        const auto processManager{particle->GetProcessManager()};
        if (processManager == nullptr) {
            continue;
        }
        const auto processVector{processManager->GetProcessList()};
        if (processVector == nullptr) {
            continue;
        }
        const auto processCount{std::ssize(*processVector)};
        for (int i{}; i < processCount; ++i) {
            const auto process{dynamic_cast<G4HadronicProcess*>((*processVector)[i])};
            if (process == nullptr or process->GetProcessSubType() != fHadronInelastic) {
                continue;
            }
            const auto& interactionData{process->GetHadronicInteractionList()};
            std::vector<G4HadronicInteraction*> highModelData{};
            for (auto&& model : std::as_const(interactionData)) {
                if (model->GetMaxEnergy() > fTransitionMax) {
                    highModelData.push_back(model);
                }
            }
            const auto highCount{std::ssize(highModelData)};
            if (highCount > 1) {
                for (auto&& model : std::as_const(highModelData)) {
                    invalidHigh.insert(model);
                }
                continue;
            }
            if (highCount == 0) {
                continue;
            }
            const auto high{highModelData.front()};
            auto& group{groupMap.try_emplace(high, Group{high, {}, true, {}}).first->second};
            group.entryData.push_back({process, particle});

            const auto& highName{high->GetModelName()};
            if (dynamic_cast<const G4TheoFSGenerator*>(high) == nullptr) {
                group.eligible = false;
                group.reason = fmt::format(
                    "the high-energy model '{}' is not a high-energy string generator", highName);
            }
            if (high->GetMinEnergy() > fTransitionMin) {
                group.eligible = false;
                group.reason = fmt::format(
                    "the high-energy model '{}' starts above the transition lower edge", highName);
            }
            for (auto&& model : std::as_const(interactionData)) {
                if (model == high) {
                    continue;
                }
                if (model->GetMaxEnergy() > fTransitionMin and model->GetMinEnergy() < fTransitionMax) {
                    group.eligible = false;
                    group.reason = fmt::format(
                        "the model '{}' overlaps the transition range", model->GetModelName());
                }
            }
            const auto pdgID{particle->GetPDGEncoding()};
            if (pdgID != 0 and not fService->ProjectileSupported(pdgID)) {
                group.eligible = false;
                group.reason = fmt::format(
                    "the projectile '{}' is not supported by {}", particle->GetParticleName(), fPolicy.name);
            }
        }
    }

    int registeredGroupCount{};
    int skippedGroupCount{};
    // Reserve before registration so no vector allocation can fail after raw
    // pointers have been published to Geant4 processes.
    fModelData.reserve(groupMap.size());
    fHighModelData.reserve(groupMap.size());
    for (auto&& [high, group] : std::as_const(groupMap)) {
        if (invalidHigh.contains(high)) {
            ++skippedGroupCount;
            Mustard::MasterPrintLn<'I'>(
                "{}: skipping the '{}' group because a process has multiple high-energy models.",
                fPolicy.name, high->GetModelName());
            continue;
        }
        if (not group.eligible) {
            ++skippedGroupCount;
            Mustard::MasterPrintLn<'I'>(
                "{}: skipping the '{}' group: {}.",
                fPolicy.name, high->GetModelName(), group.reason);
            continue;
        }

        const auto highMax{high->GetMaxEnergy()};
        const auto& interactionData{group.entryData.front().process->GetHadronicInteractionList()};
        auto transitionMinLimit{high->GetMinEnergy()};
        for (auto&& model : std::as_const(interactionData)) {
            if (model != high) {
                transitionMinLimit = std::max(transitionMinLimit, model->GetMaxEnergy());
            }
        }
        fTransitionMinLimit = std::max(fTransitionMinLimit, transitionMinLimit);
        fTransitionMaxLimit = std::min(fTransitionMaxLimit, highMax);

        auto model{std::make_unique<HadronicInteraction<APolicy>>(fPolicy, *fService)};
        model->SetMinEnergy(fTransitionMin);
        model->SetMaxEnergy(fMaxEnergy);
        for (auto&& entry : std::as_const(group.entryData)) {
            entry.process->RegisterMe(model.get());
        }
        high->SetMaxEnergy(fTransitionMax);
        fHighModelData.push_back(high);
        fModelData.push_back(std::move(model));
        ++registeredGroupCount;
    }

    if (registeredGroupCount == 0) {
        Mustard::Geant4X::MasterException<JustWarning>(
            fmt::format("No hadronic model group was eligible for {}; {} will not be used.",
                        fPolicy.name, fPolicy.name));
    }
    Mustard::MasterPrintLn<'I'>(
        "{}: registered {} for {} Geant4 model group(s); skipped {} group(s).",
        fPolicy.name, fPolicy.name, registeredGroupCount, skippedGroupCount);
}

} // namespace MusAirS::inline Physics::CRMC
