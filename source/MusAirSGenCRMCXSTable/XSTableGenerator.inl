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
XSTableGenerator<AConfiguration>::XSTableGenerator(
    std::filesystem::path output, XSTableSpecification<AConfiguration> specification) :
    fOutput{std::move(output)},
    fSpecification{std::move(specification)} {}

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto XSTableGenerator<AConfiguration>::Run() -> void {
    const auto service{[] {
        if constexpr (MusAirSCRMC::CRMCVariantConfiguration<AConfiguration>) {
            return std::make_unique<typename AConfiguration::Service>(AConfiguration::tableVariant);
        } else {
            return std::make_unique<typename AConfiguration::Service>();
        }
    }()};
    const auto values{ComputeCrossSections(*service)};
    if (mp1::comm_world().rank() != 0) {
        return;
    }
    XSTableWriter<AConfiguration>{fOutput, fSpecification}.Write(values);
    Mustard::MasterPrintLn<'I'>(
        "Generated the {} inelastic cross-section table '{}' with {} projectile(s), "
        "{} target isotope(s), and {} energy point(s) over [{:.6g}, {:.6g}] GeV per nucleon.",
        AConfiguration::name, fOutput.string(),
        fSpecification.ProjectileCount(), fSpecification.TargetCount(),
        fSpecification.PointCount(),
        fSpecification.EnergyMin() / CLHEP::GeV,
        fSpecification.EnergyMax() / CLHEP::GeV);
}

template<MusAirSCRMC::CRMCConfiguration AConfiguration>
auto XSTableGenerator<AConfiguration>::ComputeCrossSections(typename AConfiguration::Service& service) const -> std::vector<double> {
    const auto projectileCount{fSpecification.ProjectileCount()};
    const auto targetCount{fSpecification.TargetCount()};
    const auto pointCount{fSpecification.PointCount()};
    const auto taskCount{projectileCount * targetCount * pointCount};
    std::vector<double> localValues(taskCount, 0.);

    Mustard::Executor<int> executor{
        fmt::format("{} cross-section table", AConfiguration::name), "compute", "cross-section point"};
    executor.Run(taskCount, [&](int task) {
        const auto pointIndex{task % pointCount};
        const auto pairIndex{task / pointCount};
        const auto targetIndex{pairIndex % targetCount};
        const auto projectileIndex{pairIndex / targetCount};
        const auto& projectile{fSpecification.Projectiles()[projectileIndex]};
        const auto& target{fSpecification.Targets()[targetIndex]};
        const auto energy{fSpecification.Energy(pointIndex)};
        const auto momentumPerNucleon{MusAirSCRMC::Projectile::MomentumPerNucleon(*projectile.definition, energy)};
        // Use task index + 1 as the seed so distinct points get distinct seeds
        // and the result is independent of the MPI rank count and task order.
        service.Reseed(static_cast<std::uint64_t>(task) + 1);
        const auto crossSection{service.InelasticCrossSection(
            momentumPerNucleon, projectile.id, target.CRMCID())};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::Throw<std::runtime_error>(fmt::format(
                "CRMC returned an invalid inelastic cross section {:g} mb for projectile {} "
                "on target ({}, {}) at kinetic energy {:g} GeV per nucleon.",
                crossSection / CLHEP::millibarn, projectile.id, target.z, target.a,
                energy / CLHEP::GeV));
        }
        localValues[task] = crossSection;
    });

    if (mp1::comm_world().rank() == 0) {
        std::vector<double> globalValues(localValues.size());
        mp1::reduce(mp1::comm_world(), std::plus<>{}, 0, localValues, globalValues);
        return globalValues;
    }
    mp1::reduce(mp1::comm_world(), std::plus<>{}, 0, localValues, std::span<double>{});
    return {};
}

} // namespace MusAirSGenCRMCXSTable
