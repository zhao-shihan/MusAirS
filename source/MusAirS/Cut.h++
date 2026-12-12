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

#include "MusAirS/Messenger/CutMessenger.h++"

#include "Mustard/Env/ObjectRegistry/Singleton.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include <algorithm>

class G4NeutronKiller;
class G4NeutronTrackingCut;
class G4VUserPhysicsList;

namespace MusAirS {

/// @brief Process-global cut configuration, constructed once in main.
class Cut final : public Mustard::Env::Singleton<Cut> {
    friend Mustard::Env::SingletonFactory;

private:
    Cut();

public:
    auto ApplyDefaultCut() -> void;
    auto ApplyDefaultProductionCut() -> void;
    auto ApplyDefaultEMProductionCut() -> void;
    auto ApplyMaximumEMProductionCut() -> void;

    auto TrackingCut() const -> auto { return fTrackingCut; }
    auto TrackingCut(double val) -> void;

    auto NeutronTrackingTimeCut() const -> auto { return fNeutronTrackingTime; }
    auto NeutronTrackingTimeCut(double val) -> void;

    auto KillEMShower() const -> auto { return fKillEMShower; }
    auto KillEMShower(bool val) -> void;
    auto KillNeutrino() const -> auto { return fKillNeutrino; }
    auto KillNeutrino(bool val) -> void { fKillNeutrino = val; }
    auto KillChargedPion() const -> auto { return fKillChargedPion; }
    auto KillChargedPion(bool val) -> void { fKillChargedPion = val; }

private:
    auto ApplyNeutronTrackingCut() -> void;

    static auto FetchPhysicsListFromRunManager() -> G4VUserPhysicsList&;
    static auto FetchNeutronTrackingCut() -> G4NeutronTrackingCut*;
    static auto FetchNeutronKiller() -> G4NeutronKiller*;

private:
    double fTrackingCut;
    double fNeutronTrackingTime;
    bool fKillEMShower;
    bool fKillNeutrino;
    bool fKillChargedPion;

    CutMessenger::Register<Cut> fCutMessengerRegister;

    static constexpr auto fgDefaultElectronProductionCut{340 * CLHEP::m};
    static constexpr auto fgDefaultPositronProductionCut{360 * CLHEP::m};
    static constexpr auto fgDefaultGammaProductionCut{2.5 * CLHEP::km};
    static constexpr auto fgDefaultERNProductionCut{1 * CLHEP::m};
    static constexpr auto fgDefaultProductionCut{std::min({fgDefaultElectronProductionCut, fgDefaultPositronProductionCut, fgDefaultGammaProductionCut, fgDefaultERNProductionCut})};
    static constexpr auto fgMaximumProductionCut{8.8e23 * CLHEP::km};

    static constexpr auto fgDefaultTrackingCut{100 * CLHEP::MeV};
    static constexpr auto fgDefaultNeutronTrackingTimeCut{10 * CLHEP::ms};
};

} // namespace MusAirS
