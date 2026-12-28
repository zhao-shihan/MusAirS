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
            return std::make_unique<MusAirSCRMC::CRMCService>(
                AConfiguration::ServiceOptions(AConfiguration::crmcXSVariant));
        } else {
            return std::make_unique<MusAirSCRMC::CRMCService>(
                AConfiguration::ServiceOptions());
        }
    }()};
    const auto values{ComputeCrossSections(*service)};
    mp1::barrier(mp1::comm_world());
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
auto XSTableGenerator<AConfiguration>::ComputeCrossSections(MusAirSCRMC::CRMCService& service) const -> std::vector<double> {
    const auto projectileCount{fSpecification.ProjectileCount()};
    const auto targetCount{fSpecification.TargetCount()};
    const auto pointCount{fSpecification.PointCount()};
    const auto taskCount{projectileCount * targetCount * pointCount};
    std::vector<double> localValues(taskCount, 0.);

    Mustard::Executor<int> executor{
        fmt::format("{} cross-section table", AConfiguration::name), "compute", "cross-section point"};
    executor.Run(taskCount, [&](int task) {
        const auto perProjectileTaskCount{targetCount * pointCount};
        const auto projectileIndex{task / perProjectileTaskCount};
        const auto rest{task % perProjectileTaskCount};
        const auto pointIndex{rest % pointCount};
        const auto targetIndex{rest / pointCount};
        const auto& projectile{fSpecification.Projectiles()[projectileIndex]};
        const auto& target{fSpecification.Targets()[targetIndex]};
        const auto energy{fSpecification.Energy(pointIndex)};
        const auto momentumPerNucleon{MusAirSCRMC::Projectile::MomentumPerNucleon(*projectile.definition, energy)};
        // The current QGSJet-III CRMC cross-section code retains a nuclear-radius
        // state between calls, so hadron projectiles must be evaluated before
        // nuclei. The projectile-major task order guarantees this.
        Mustard::Env::RandomEngine().seed(static_cast<std::uint64_t>(task) + 1); // For parallel reproducibility.
        const auto crossSection{service.InelasticCrossSection(
            momentumPerNucleon, projectile.id, target)};
        if (not std::isfinite(crossSection) or crossSection <= 0) {
            Mustard::Throw<std::runtime_error>(fmt::format(
                "CRMC returned an invalid inelastic cross section {:g} mb for projectile PDG ID {} "
                "on target PDG ID {} at kinetic energy {:g} GeV per nucleon.",
                crossSection / CLHEP::millibarn, projectile.id, target,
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
