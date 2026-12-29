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

#include "MusAirS/Generator/PrimaryCosmicRayGenerator.h++"
#include "MusAirS/Messenger/PrimaryCosmicRayGeneratorMessenger.h++"

#include "Mustard/Geant4X/Management/Exception.h++"

#include "G4ApplicationState.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcommand.hh"
#include "G4UIdirectory.hh"
#include "G4UIparameter.hh"

#include "fmt/format.h"

#include <ranges>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace MusAirS::inline Messenger {

PrimaryCosmicRayGeneratorMessenger::PrimaryCosmicRayGeneratorMessenger() :
    SingletonMessenger{},
    fDirectory{},
    fParticle{},
    fEnergySpectrumFormula{},
    fEnergySpectrumHistogram{},
    fEnergySpectrumGraph{},
    fNEnergySpectrumPoint{},
    fMinEnergy{},
    fMaxEnergy{},
    fEnergySamplingMode{},
    fCustomEnergyProposalSpectrumFormula{},
    fCustomEnergyProposalSpectrumHistogram{},
    fCustomEnergyProposalSpectrumGraph{},
    fDirectionSamplingMode{},
    fZenithPowerExponent{},
    fCustomDirectionProposalSpectrumFormula{},
    fCustomDirectionProposalSpectrumHistogram{},
    fCustomDirectionProposalSpectrumGraph{},
    fNDirectionSpectrumPoint{} {

    fDirectory = std::make_unique<G4UIdirectory>("/MusAirS/PCR/");
    fDirectory->SetGuidance("MusAirS primary cosmic ray generator controller.");

    fParticle = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Particle", this);
    fParticle->SetGuidance("Set primary particle.");
    fParticle->SetParameterName("particle", false);
    fParticle->AvailableForStates(G4State_Idle);

    fEnergySpectrumFormula = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Energy/Spectrum/Formula", this);
    fEnergySpectrumFormula->SetGuidance("Set formula for kinetic energy spectrum (ROOT TFormula form).");
    fEnergySpectrumFormula->SetParameterName("formula", false);
    fEnergySpectrumFormula->AvailableForStates(G4State_Idle);

    fEnergySpectrumHistogram = std::make_unique<G4UIcommand>("/MusAirS/PCR/Energy/Spectrum/Histogram", this);
    fEnergySpectrumHistogram->SetGuidance("Set kinetic energy histogram from a TH1 in a ROOT file.");
    fEnergySpectrumHistogram->SetParameter(new G4UIparameter{"file", 's', false});
    fEnergySpectrumHistogram->SetParameter(new G4UIparameter{"h", 's', false});
    fEnergySpectrumHistogram->AvailableForStates(G4State_Idle);

    fEnergySpectrumGraph = std::make_unique<G4UIcommand>("/MusAirS/PCR/Energy/Spectrum/Graph", this);
    fEnergySpectrumGraph->SetGuidance("Set kinetic energy graph from a TGraph in a ROOT file.");
    fEnergySpectrumGraph->SetParameter(new G4UIparameter{"file", 's', false});
    fEnergySpectrumGraph->SetParameter(new G4UIparameter{"g", 's', false});
    fEnergySpectrumGraph->AvailableForStates(G4State_Idle);

    fNEnergySpectrumPoint = std::make_unique<G4UIcmdWithAnInteger>("/MusAirS/PCR/Energy/Spectrum/NPoint", this);
    fNEnergySpectrumPoint->SetGuidance("Set number of points in the spectrum CDF.");
    fNEnergySpectrumPoint->SetParameterName("n", false);
    fNEnergySpectrumPoint->SetRange("n >= 10 && n <= 1000000");
    fNEnergySpectrumPoint->AvailableForStates(G4State_Idle);

    fMinEnergy = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/PCR/Energy/Min", this);
    fMinEnergy->SetGuidance("Set minimum kinetic energy.");
    fMinEnergy->SetParameterName("E_min", false);
    fMinEnergy->SetUnitCategory("Energy");
    fMinEnergy->SetRange("E_min >= 0");
    fMinEnergy->AvailableForStates(G4State_Idle);

    fMaxEnergy = std::make_unique<G4UIcmdWithADoubleAndUnit>("/MusAirS/PCR/Energy/Max", this);
    fMaxEnergy->SetGuidance("Set maximum kinetic energy.");
    fMaxEnergy->SetParameterName("E_max", false);
    fMaxEnergy->SetUnitCategory("Energy");
    fMaxEnergy->SetRange("E_max > 0");
    fMaxEnergy->AvailableForStates(G4State_Idle);

    fEnergySamplingMode = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Energy/Sampling/Mode", this);
    fEnergySamplingMode->SetGuidance("Set energy importance sampling.");
    fEnergySamplingMode->SetParameterName("mode", false);
    fEnergySamplingMode->SetCandidates("Direct EnergyFlux LogUniform Uniform Custom");
    fEnergySamplingMode->AvailableForStates(G4State_Idle);

    fCustomEnergyProposalSpectrumFormula = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Energy/Sampling/Custom/Formula", this);
    fCustomEnergyProposalSpectrumFormula->SetGuidance("Set formula for the custom kinetic energy proposal spectrum (ROOT TFormula form).");
    fCustomEnergyProposalSpectrumFormula->SetParameterName("formula", false);
    fCustomEnergyProposalSpectrumFormula->AvailableForStates(G4State_Idle);

    fCustomEnergyProposalSpectrumHistogram = std::make_unique<G4UIcommand>("/MusAirS/PCR/Energy/Sampling/Custom/Histogram", this);
    fCustomEnergyProposalSpectrumHistogram->SetGuidance("Set the custom kinetic energy proposal histogram from a TH1 in a ROOT file.");
    fCustomEnergyProposalSpectrumHistogram->SetParameter(new G4UIparameter{"file", 's', false});
    fCustomEnergyProposalSpectrumHistogram->SetParameter(new G4UIparameter{"h", 's', false});
    fCustomEnergyProposalSpectrumHistogram->AvailableForStates(G4State_Idle);

    fCustomEnergyProposalSpectrumGraph = std::make_unique<G4UIcommand>("/MusAirS/PCR/Energy/Sampling/Custom/Graph", this);
    fCustomEnergyProposalSpectrumGraph->SetGuidance("Set the custom kinetic energy proposal graph from a TGraph in a ROOT file.");
    fCustomEnergyProposalSpectrumGraph->SetParameter(new G4UIparameter{"file", 's', false});
    fCustomEnergyProposalSpectrumGraph->SetParameter(new G4UIparameter{"g", 's', false});
    fCustomEnergyProposalSpectrumGraph->AvailableForStates(G4State_Idle);

    fDirectionSamplingMode = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Direction/Sampling/Mode", this);
    fDirectionSamplingMode->SetGuidance("Set primary direction importance sampling.");
    fDirectionSamplingMode->SetParameterName("mode", false);
    fDirectionSamplingMode->SetCandidates("Direct ZenithPower Custom");
    fDirectionSamplingMode->AvailableForStates(G4State_Idle);

    fZenithPowerExponent = std::make_unique<G4UIcmdWithADouble>("/MusAirS/PCR/Direction/Sampling/Power", this);
    fZenithPowerExponent->SetGuidance("Set the exponent n of the cos^n(theta) proposal distribution.");
    fZenithPowerExponent->SetParameterName("n", false);
    fZenithPowerExponent->SetRange("n >= 0");
    fZenithPowerExponent->AvailableForStates(G4State_Idle);

    fCustomDirectionProposalSpectrumFormula = std::make_unique<G4UIcmdWithAString>("/MusAirS/PCR/Direction/Sampling/Custom/Formula", this);
    fCustomDirectionProposalSpectrumFormula->SetGuidance("Set formula for the custom cos(theta) proposal distribution (ROOT TFormula form, x = cos(theta)).");
    fCustomDirectionProposalSpectrumFormula->SetParameterName("formula", false);
    fCustomDirectionProposalSpectrumFormula->AvailableForStates(G4State_Idle);

    fCustomDirectionProposalSpectrumHistogram = std::make_unique<G4UIcommand>("/MusAirS/PCR/Direction/Sampling/Custom/Histogram", this);
    fCustomDirectionProposalSpectrumHistogram->SetGuidance("Set the custom cos(theta) proposal histogram from a TH1 in a ROOT file.");
    fCustomDirectionProposalSpectrumHistogram->SetParameter(new G4UIparameter{"file", 's', false});
    fCustomDirectionProposalSpectrumHistogram->SetParameter(new G4UIparameter{"h", 's', false});
    fCustomDirectionProposalSpectrumHistogram->AvailableForStates(G4State_Idle);

    fCustomDirectionProposalSpectrumGraph = std::make_unique<G4UIcommand>("/MusAirS/PCR/Direction/Sampling/Custom/Graph", this);
    fCustomDirectionProposalSpectrumGraph->SetGuidance("Set the custom cos(theta) proposal graph from a TGraph in a ROOT file.");
    fCustomDirectionProposalSpectrumGraph->SetParameter(new G4UIparameter{"file", 's', false});
    fCustomDirectionProposalSpectrumGraph->SetParameter(new G4UIparameter{"g", 's', false});
    fCustomDirectionProposalSpectrumGraph->AvailableForStates(G4State_Idle);

    fNDirectionSpectrumPoint = std::make_unique<G4UIcmdWithAnInteger>("/MusAirS/PCR/Direction/Sampling/Custom/NPoint", this);
    fNDirectionSpectrumPoint->SetGuidance("Set number of points in the custom direction proposal spectrum.");
    fNDirectionSpectrumPoint->SetParameterName("n", false);
    fNDirectionSpectrumPoint->SetRange("n >= 10 && n <= 1000000");
    fNDirectionSpectrumPoint->AvailableForStates(G4State_Idle);
}

PrimaryCosmicRayGeneratorMessenger::~PrimaryCosmicRayGeneratorMessenger() = default;

auto PrimaryCosmicRayGeneratorMessenger::SetNewValue(G4UIcommand* command, G4String value) -> void {
    const auto deliver{[&](auto&& action) {
        Deliver<PrimaryCosmicRayGenerator>([&](auto&& r) {
            try {
                action(r);
            } catch (const std::runtime_error& e) {
                Mustard::Geant4X::Exception<JustWarning>(
                    "MusAirS.PrimaryCosmicRayGeneratorMessenger.InvalidCommandValue",
                    e.what());
            }
        });
    }};

    if (command == fParticle.get()) {
        deliver([&](auto&& r) {
            r.Particle(value);
        });
    } else if (command == fEnergySpectrumFormula.get()) {
        deliver([&](auto&& r) {
            r.EnergySpectrum(value);
        });
    } else if (command == fEnergySpectrumHistogram.get()) {
        const auto [file, h]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template EnergySpectrum<TH1>(std::string{file}, std::string{h});
        });
    } else if (command == fEnergySpectrumGraph.get()) {
        const auto [file, g]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template EnergySpectrum<TGraph>(std::string{file}, std::string{g});
        });
    } else if (command == fNEnergySpectrumPoint.get()) {
        deliver([&](auto&& r) {
            r.NEnergySpectrumPoint(fNEnergySpectrumPoint->GetNewIntValue(value));
        });
    } else if (command == fMinEnergy.get()) {
        deliver([&](auto&& r) {
            r.MinEnergy(fMinEnergy->GetNewDoubleValue(value));
        });
    } else if (command == fMaxEnergy.get()) {
        deliver([&](auto&& r) {
            r.MaxEnergy(fMaxEnergy->GetNewDoubleValue(value));
        });
    } else if (command == fEnergySamplingMode.get()) {
        static const std::unordered_map<std::string_view, enum PrimaryCosmicRayGenerator::EnergySamplingMode> energySamplingMap{
            {"Direct",     PrimaryCosmicRayGenerator::EnergySamplingMode::Direct    },
            {"EnergyFlux", PrimaryCosmicRayGenerator::EnergySamplingMode::EnergyFlux},
            {"LogUniform", PrimaryCosmicRayGenerator::EnergySamplingMode::LogUniform},
            {"Uniform",    PrimaryCosmicRayGenerator::EnergySamplingMode::Uniform   },
            {"Custom",     PrimaryCosmicRayGenerator::EnergySamplingMode::Custom    }
        };
        const auto mode{energySamplingMap.find(value)};
        if (mode == energySamplingMap.end()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.UnknownEnergySamplingMode",
                fmt::format("Unknown energy sampling mode '{}'.", value));
            return;
        }
        deliver([&](auto&& r) {
            r.EnergySamplingMode(mode->second);
        });
    } else if (command == fCustomEnergyProposalSpectrumFormula.get()) {
        deliver([&](auto&& r) {
            r.CustomEnergyProposalSpectrum(value);
        });
    } else if (command == fCustomEnergyProposalSpectrumHistogram.get()) {
        const auto [file, h]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template CustomEnergyProposalSpectrum<TH1>(std::string{file}, std::string{h});
        });
    } else if (command == fCustomEnergyProposalSpectrumGraph.get()) {
        const auto [file, g]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template CustomEnergyProposalSpectrum<TGraph>(std::string{file}, std::string{g});
        });
    } else if (command == fDirectionSamplingMode.get()) {
        static const std::unordered_map<std::string_view, enum PrimaryCosmicRayGenerator::DirectionSamplingMode> directionSamplingMap{
            {"Direct",      PrimaryCosmicRayGenerator::DirectionSamplingMode::Direct     },
            {"ZenithPower", PrimaryCosmicRayGenerator::DirectionSamplingMode::ZenithPower},
            {"Custom",      PrimaryCosmicRayGenerator::DirectionSamplingMode::Custom     }
        };
        const auto mode{directionSamplingMap.find(value)};
        if (mode == directionSamplingMap.end()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.UnknownDirectionSamplingMode",
                fmt::format("Unknown direction sampling mode '{}'.", value));
            return;
        }
        deliver([&](auto&& r) {
            r.DirectionSamplingMode(mode->second);
        });
    } else if (command == fZenithPowerExponent.get()) {
        deliver([&](auto&& r) {
            r.ZenithPowerExponent(fZenithPowerExponent->GetNewDoubleValue(value));
        });
    } else if (command == fCustomDirectionProposalSpectrumFormula.get()) {
        deliver([&](auto&& r) {
            r.CustomDirectionProposalSpectrum(value);
        });
    } else if (command == fCustomDirectionProposalSpectrumHistogram.get()) {
        const auto [file, h]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template CustomDirectionProposalSpectrum<TH1>(std::string{file}, std::string{h});
        });
    } else if (command == fCustomDirectionProposalSpectrumGraph.get()) {
        const auto [file, g]{ParseFileNameAndObjectName(value)};
        if (file.empty()) [[unlikely]] {
            Mustard::Geant4X::Exception<JustWarning>(
                "MusAirS.PrimaryCosmicRayGeneratorMessenger.ExpectedFileAndObject",
                fmt::format("Command '{}' expects two parameters: <file> <object>.", command->GetCommandPath()));
            return;
        }
        deliver([&](auto&& r) {
            r.template CustomDirectionProposalSpectrum<TGraph>(std::string{file}, std::string{g});
        });
    } else if (command == fNDirectionSpectrumPoint.get()) {
        deliver([&](auto&& r) {
            r.NDirectionSpectrumPoint(fNDirectionSpectrumPoint->GetNewIntValue(value));
        });
    }
}

auto PrimaryCosmicRayGeneratorMessenger::ParseFileNameAndObjectName(std::string_view value) -> std::pair<std::string_view, std::string_view> {
    std::vector<std::string_view> parameter;
    parameter.reserve(2);
    for (auto&& token : value | std::views::split(' ')) {
        if (token.empty()) {
            continue;
        }
        parameter.emplace_back(token.begin(), token.end());
        if (parameter.size() == 2) {
            return {parameter.front(), parameter.back()};
        }
    }
    return {};
}

} // namespace MusAirS::inline Messenger
