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
#include "MusAirSCRMC/Projectile.h++"
#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"
#include "MusAirSGenCRMCXSTable/XSTableWriter.h++"

#include "Mustard/Env/MonteCarloEnv.h++"
#include "Mustard/Execution/Executor.h++"
#include "Mustard/IO/Print.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "mp1/mp1.hpp"

#include "fmt/format.h"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace MusAirSGenCRMCXSTable {

/// @brief Compute and write a CRMC inelastic cross-section table for one model.
///
/// The generator owns the output path and table specification. Run() always
/// computes the complete table: it creates the CRMC service with the configuration's
/// crmcXSVariant, calls the service for every (projectile, target, energy) point
/// using Mustard::Executor, and hands the complete cross sections to
/// XSTableWriter on the global root. Each point is evaluated after reseeding the
/// unified random engine with a deterministic seed derived from its global task
/// index, so the table does not depend on the MPI process count. The current
/// QGSJet-III CRMC implementation retains a nuclear-radius state between
/// cross-section evaluations, so hadron projectiles must be evaluated before
/// nuclei: the specification's projectile-major order guarantees this, and the
/// tasks are never filtered or reordered for QGSJet-III.
/// The generator never reads or reuses an existing output table. This class is
/// the producer side only; it does not use the runtime table class.
/// @tparam AConfiguration CRMC model configuration.
template<MusAirSCRMC::CRMCConfiguration AConfiguration>
class XSTableGenerator {
public:
    /// @brief Construct a generator.
    /// @param output Output table file path.
    /// @param specification Table specification.
    XSTableGenerator(std::filesystem::path output, XSTableSpecification<AConfiguration> specification);

    /// @brief Compute the complete table and write it on the global root.
    /// @throws std::runtime_error if CRMC returns an invalid cross section or the output cannot be written.
    auto Run() -> void;

private:
    /// @brief Compute the cross section for every table point.
    /// @param service CRMC service.
    /// @return Cross sections in Geant4 area units on the global root; empty on other ranks.
    auto ComputeCrossSections(MusAirSCRMC::CRMCService& service) const -> std::vector<double>;

private:
    std::filesystem::path fOutput;                       ///< Output table file path.
    XSTableSpecification<AConfiguration> fSpecification; ///< Table specification.
};

} // namespace MusAirSGenCRMCXSTable

#include "MusAirSGenCRMCXSTable/XSTableGenerator.inl"
