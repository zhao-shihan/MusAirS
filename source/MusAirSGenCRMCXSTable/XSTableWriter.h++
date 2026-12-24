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
#include "MusAirSCRMC/TableFormat.h++"

#include "MusAirSGenCRMCXSTable/XSTableSpecification.h++"
#include "Mustard/IO/PrettyLog.h++"

#include "CLHEP/Units/SystemOfUnits.h"

#include "fmt/format.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace MusAirSGenCRMCXSTable {

/// @brief Write a CRMC inelastic cross-section table text file.
///
/// The writer formats the metadata and data rows from a completed specification
/// and cross-section vector. It performs no computation and must be called on
/// the global root.
/// @tparam AConfiguration CRMC model configuration.
template<MusAirSCRMC::CRMCConfiguration AConfiguration>
class XSTableWriter {
public:
    /// @brief Construct a writer.
    /// @param output Output table file path.
    /// @param specification Table specification.
    XSTableWriter(std::filesystem::path output, XSTableSpecification<AConfiguration> specification);

    /// @brief Write the complete table file.
    /// @param values Complete table cross sections in Geant4 area units, ordered by
    /// projectile, then target, then increasing energy point.
    /// @throws std::runtime_error if the file cannot be opened or the cross-section
    ///         count does not match the specification.
    auto Write(const std::vector<double>& values) const -> void;

private:
    std::filesystem::path fOutput;                       ///< Output table file path.
    XSTableSpecification<AConfiguration> fSpecification; ///< Table specification.
};

} // namespace MusAirSGenCRMCXSTable

#include "MusAirSGenCRMCXSTable/XSTableWriter.inl"
