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

namespace MusAirSGenCRMCXSTable {

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
XSTableWriter<AConfiguration>::XSTableWriter(
    std::filesystem::path output, XSTableSpecification<AConfiguration> specification) :
    fOutput{std::move(output)},
    fSpecification{std::move(specification)} {}

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto XSTableWriter<AConfiguration>::Write(const std::vector<double>& values) const -> void {
    const auto expected{fSpecification.ProjectileCount() *
                        fSpecification.TargetCount() *
                        fSpecification.PointCount()};
    if (ssize(values) != expected) {
        Mustard::Throw<std::runtime_error>(fmt::format(
            "Cannot write the inelastic cross-section table '{}': got {} values, expected {}.",
            fOutput.string(), ssize(values), expected));
    }
    Mustard::File<std::FILE> file{fOutput, "w"};
    if (not file.Opened()) {
        Mustard::Throw<std::runtime_error>(
            fmt::format("Cannot write the inelastic cross-section table file '{}'.", fOutput.string()));
    }
    fmt::println(file, "{}", MusAirSCRMC::TableFormat::Title());
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::ModelKey(), AConfiguration::name);
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::CRMCVersionKey(), MUSAIRS_CRMC_VERSION);
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::CRMCPatchVersionKey(), MUSAIRS_CRMC_PATCH_VERSION);
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::PointsKey(), fSpecification.PointCount());
    fmt::println(file, "# {} = {:.17g}", MusAirSCRMC::TableFormat::EnergyMinKey(), fSpecification.EnergyMin() / CLHEP::GeV);
    fmt::println(file, "# {} = {:.17g}", MusAirSCRMC::TableFormat::EnergyMaxKey(), fSpecification.EnergyMax() / CLHEP::GeV);
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::EnergyUnitKey(), MusAirSCRMC::TableFormat::EnergyUnit());
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::CrossSectionUnitKey(), MusAirSCRMC::TableFormat::CrossSectionUnit());
    fmt::println(file, "# {} = {}", MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey(), MusAirSCRMC::TableFormat::EnergyIsPerNucleon());
    fmt::print(file, "# {} = ", MusAirSCRMC::TableFormat::ProjectilesKey());
    for (int i{}; i < fSpecification.ProjectileCount(); ++i) {
        if (i != 0) {
            fmt::print(file, ",");
        }
        fmt::print(file, "{}", fSpecification.Projectiles()[i].id);
    }
    fmt::print(file, "\n");
    fmt::print(file, "# {} = ", MusAirSCRMC::TableFormat::TargetsKey());
    for (int i{}; i < fSpecification.TargetCount(); ++i) {
        if (i != 0) {
            fmt::print(file, ",");
        }
        fmt::print(file, "{}", fSpecification.Targets()[i]);
    }
    fmt::print(file, "\n");
    fmt::println(file, "{}", MusAirSCRMC::TableFormat::Header());

    int row{};
    for (auto&& projectile : fSpecification.Projectiles()) {
        for (auto&& target : fSpecification.Targets()) {
            for (int point{}; point < fSpecification.PointCount(); ++point) {
                fmt::println(file, "{},{},{:.12g},{:.17g}",
                             projectile.id, target, fSpecification.Energy(point) / CLHEP::GeV, values[row++] / CLHEP::millibarn);
            }
        }
    }
}

} // namespace MusAirSGenCRMCXSTable
