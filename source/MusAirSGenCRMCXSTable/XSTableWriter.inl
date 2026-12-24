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
    std::ofstream file{fOutput, std::ios::trunc};
    if (not file) {
        Mustard::Throw<std::runtime_error>(
            fmt::format("Cannot write the inelastic cross-section table file '{}'.", fOutput.string()));
    }
    file << MusAirSCRMC::TableFormat::Title() << '\n';
    file << "# " << MusAirSCRMC::TableFormat::ModelKey() << " = " << AConfiguration::name << '\n';
    file << "# " << MusAirSCRMC::TableFormat::CRMCVersionKey() << " = " << MUSAIRS_CRMC_VERSION << '\n';
    file << "# " << MusAirSCRMC::TableFormat::PointsKey() << " = " << fSpecification.PointCount() << '\n';
    file << "# " << MusAirSCRMC::TableFormat::EnergyMinKey() << " = " << std::setprecision(17)
         << fSpecification.EnergyMin() / CLHEP::GeV << '\n';
    file << "# " << MusAirSCRMC::TableFormat::EnergyMaxKey() << " = " << std::setprecision(17)
         << fSpecification.EnergyMax() / CLHEP::GeV << '\n';
    file << "# " << MusAirSCRMC::TableFormat::EnergyUnitKey() << " = "
         << MusAirSCRMC::TableFormat::EnergyUnit() << '\n';
    file << "# " << MusAirSCRMC::TableFormat::CrossSectionUnitKey() << " = "
         << MusAirSCRMC::TableFormat::CrossSectionUnit() << '\n';
    file << "# " << MusAirSCRMC::TableFormat::EnergyIsPerNucleonKey() << " = "
         << MusAirSCRMC::TableFormat::EnergyIsPerNucleon() << '\n';
    file << "# " << MusAirSCRMC::TableFormat::ProjectilesKey() << " = ";
    for (int i{}; i < fSpecification.ProjectileCount(); ++i) {
        if (i != 0) {
            file << ',';
        }
        file << fSpecification.Projectiles()[i].id;
    }
    file << '\n';
    file << "# " << MusAirSCRMC::TableFormat::TargetsKey() << " = ";
    for (int i{}; i < fSpecification.TargetCount(); ++i) {
        if (i != 0) {
            file << ',';
        }
        file << fSpecification.Targets()[i].z << ':' << fSpecification.Targets()[i].a;
    }
    file << '\n';
    file << MusAirSCRMC::TableFormat::Header() << '\n';

    int row{};
    for (auto&& projectile : fSpecification.Projectiles()) {
        for (auto&& target : fSpecification.Targets()) {
            for (int point{}; point < fSpecification.PointCount(); ++point) {
                file << projectile.id << ',' << target.z << ',' << target.a << ','
                     << std::setprecision(12) << fSpecification.Energy(point) / CLHEP::GeV << ','
                     << std::setprecision(17) << values[row++] / CLHEP::millibarn << '\n';
            }
        }
    }
}

} // namespace MusAirSGenCRMCXSTable
