// -*- C++ -*-
//
// Construction of the primary cosmic-ray spectra used by MusAirS.
//
// 1. Purpose
//
// This macro builds the primary spectra of the charged species that carry the
// galactic cosmic-ray flux over the energy range of MusAirS and writes them to
// primary_cosmic_ray.root, from where PrimaryCosmicRayGenerator reads them
// through
//
//     /MusAirS/PCR/Energy/Spectrum/Histogram primary_cosmic_ray.root AMS_Proton
//     /MusAirS/PCR/Energy/Spectrum/Graph     primary_cosmic_ray.root GSF_Proton
//
// Two independent sets are stored in the same file:
//
//   (i)  the AMS-02 measurements (AMS_*): protons (p), deuterons (D), 4He and
//        3He, decomposed from the published Z = 1 and Z = 2 fluxes as
//        described in sections 2-7, stored as TH1 histograms in total kinetic
//        energy.  The existing paper results use this set and its histograms
//        are unchanged;
//   (ii) the GSF 2026 model (GSF_*): p, D, 4He and 3He, stored as TGraph
//        objects sampled from the continuous model, from 1 GeV/n to
//        1 PeV/n (section 8).  This is the set used by the example macro
//        run_GSF_full.mac.  Both sets store central values only.
//
// Both sets are read by the generator as energy spectra in the Geant4 unit
// system: the abscissa is the total kinetic energy of the nucleus in MeV, not
// the kinetic energy per nucleon, and the ordinate is the flux density
// dPhi/dE_k in m^-2 s^-1 sr^-1 MeV^-1.  The generator converts E_k into
// momentum as p = sqrt((2 M + E_k) E_k), M being the mass of the particle in
// Geant4.  A histogram bin integral is the flux in the corresponding
// kinetic-energy interval; a graph is interpolated between its points.  The
// normalization is physical, hence spectra can be combined with weights
// proportional to their integral fluxes.
//
// 2. Input data: AMS-02
//
// The AMS-02 input are the bin-averaged fluxes measured on the ISS and
// published as functions of the rigidity R = p/(Z e) at the top of the
// detector, that is at 1 AU, solar modulated, without any correction for the
// heliospheric modulation.  They are transcribed as CSV files in the data
// directory of this macro (see section 9), with full double precision:
//
//   (i)   Z = 1 flux, 1.00-1800 GV, 72 bins: Table 5 of
//         M. Aguilar et al. (AMS Collaboration), Phys. Rept. 894 (2021) 1,
//         doi:10.1016/j.physrep.2020.09.003, seven years of data
//         (May 2011 - May 2018).          data/ams_z1_flux.csv
//   (ii)  Z = 2 flux, 1.92-3000 GV, 68 bins: Table 7 of the same reference.
//                                         data/ams_z2_flux.csv
//   (iii) D/p flux ratio, 1.92-21.1 GV, 26 bins: Table S101 of
//         M. Aguilar et al. (AMS Collaboration), Phys. Rev. Lett. 132 (2024)
//         261001, doi:10.1103/PhysRevLett.132.261001, May 2011 - April 2021.
//                                         data/ams_dp_ratio.csv
//   (iv)  3He/4He flux ratio, 1.92-21.1 GV, 26 bins: Table S102 of the same
//         reference.                      data/ams_he3_he4_ratio.csv
//
// The data files are distributed by the collaboration at
//
//     https://ams02.space/publications/202102   (Tables 5 and 7)
//     https://ams02.space/publications/202401   (Tables S100-S102)
//
// The 26 rigidity bins of (iii) and (iv) are identical to the bins of (i) and
// (ii) between 1.92 and 21.1 GV, which is what makes the bin-by-bin ratios
// used below well defined.  The absolute deuteron and helium-isotope fluxes
// (Tables S100 and S102) are not used: the decomposition works with the
// ratios, for the reasons given in section 3.
//
// 3. Why the published fluxes have to be decomposed
//
// The seven-year fluxes of Tables 5 and 7 are not separated by species.  The
// Z = 1 sample contains a few percent of deuterons that are not removed: "at 1 GV it is less than 2%
// and at 20 GV it is 0.6% ... Deuterons were not removed" (Phys. Rev. Lett.
// 114 (2015) 171103, p. 171103-4).  The 0.6% is the deuteron contamination of
// the proton sample, D/(p + D), not the physical D/p ratio; the D/p measured
// by AMS in 2024 is 0.027 at high rigidity and supersedes it.  The sample is
// also described as containing "a few percent of deuterons" (Phys. Rev. Lett.
// 127 (2021) 271102, p. 271102-3).  The Z = 2
// sample contains both helium isotopes and is treated as pure 4He, the
// isotopic composition entering only as a 0.3% systematic uncertainty (Phys.
// Rev. Lett. 115 (2015) 211101, p. 211101-5); for that sample "the sum of the
// two fluxes is consistent with" the published helium flux (Phys. Rev. Lett.
// 123 (2019) 181102, p. 181102-4).  Superimposing deuterons or 3He on the
// Z = 1 and Z = 2 fluxes would therefore count them twice.
//
// The decomposition uses the flux ratios measured by AMS in the same rigidity
// bins,
//
//     r_D(R) = Phi_D / Phi_p,      r_3(R) = Phi_3He / Phi_4He,
//
// through
//
//     Phi_p   = Phi_Z1 / (1 + r_D),    Phi_D   = r_D Phi_p,
//     Phi_4He = Phi_Z2 / (1 + r_3),    Phi_3He = r_3 Phi_4He,
//
// so that Phi_p + Phi_D = Phi_Z1 and Phi_4He + Phi_3He = Phi_Z2 at every
// rigidity.  Ratios are preferred to the absolute deuteron and 3He fluxes for
// two reasons.  First, the ratios are time independent above 4.5 GV, the range
// over which the fits of Phys. Rev. Lett. 132 (2024) 261001 are performed (the
// D/p ratio is constant above 13 GV, the 3He/4He ratio a single power law above
// 4.5 GV), so they can be applied to the 2011-2018 Z = 1 and Z = 2 fluxes
// without inheriting the few percent difference between the 2011-2018 and
// 2011-2021 normalizations; below 4.5 GV the ratios do vary with time, so the
// split of the two totals at low rigidity is approximate.  Second, the two
// identities above hold exactly,
// whereas subtracting the absolute 2011-2021 deuteron and 3He fluxes from the
// 2011-2018 totals would misnormalize p and 4He by about 10% of the deuteron
// flux at 2 GV.
//
// 4. Extrapolation above 21.1 GV
//
// AMS measures D and 3He only up to 21.1 GV.  Above that rigidity the ratios
// are continued with the fits reported in Phys. Rev. Lett. 132 (2024) 261001,
//
//     r_D(R) = 0.027 +- 0.001                                   (R > 13 GV),
//     r_3(R) = 0.142 +- 0.003 (R / 4.5 GV)^(-0.289 +- 0.003),
//
// evaluated at the geometric mean of the bin edges.  At 21.1 GV these
// expressions reproduce the measured ratios to better than 0.1% (D/p) and
// 0.6% (3He/4He); the first extrapolated bin of the 3He/4He ratio lies 1.7%
// below the last measured value.  AMS does not measure D or 3He above 21.1 GV,
// and no propagation model is used: the same reference shows that GALPROP and
// USINE do not reproduce the measured D/4He flux ratio above ~2 GeV/n, which is
// precisely why the high-rigidity behavior is taken from the measured ratios
// rather than from a model.  Below 1.92 GV, where deuterons are not measured,
// D/p is frozen at the value of the first measured bin.
//
// 5. Conversion from rigidity to kinetic energy
//
// For a nucleus of charge Z e and mass M,
//
//     E_k(R) = sqrt((Z R)^2 + M^2) - M,       dR/dE_k = E / (Z^2 R),
//
// with E = sqrt((Z R)^2 + M^2).  The published Phi(R) is the flux averaged
// over a rigidity bin [R1, R2], that is the bin contains Phi (R2 - R1)
// particles per m^2 sr s.  The histogram is filled with the flux density
// averaged over the corresponding kinetic-energy interval,
//
//     dPhi/dE_k = Phi (R2 - R1) / (E_k(R2) - E_k(R1)),
//
// which preserves the particle number of every bin exactly.  The Jacobian is
// evaluated as this finite difference rather than at the bin center because
// the bins are wide above ~100 GV.  Inside a bin the histogram is constant,
// which is the standard reading of a bin-averaged measurement.
//
// 6. Output: AMS-02 histograms
//
// The four species are listed in order of decreasing flux, followed by the two
// measured totals:
//
//     AMS_Proton     protons    (1.00-1800 GV)
//     AMS_Helium4    4He        (1.92-3000 GV)
//     AMS_Deuteron   deuterons  (1.00-1800 GV, frozen below 1.92 GV and
//                                extrapolated above 21.1 GV)
//     AMS_Helium3    3He        (1.92-3000 GV, ratio-extrapolated above 21.1 GV)
//     AMS_Hydrogen   Z = 1 flux as published (p + D)
//     AMS_Helium     Z = 2 flux as published (4He + 3He)
//
// The two measured totals are kept for traceability and for comparisons with
// the published tables; they must not be used in the same composition as the
// four species spectra, which already add up to them.  The six histograms are
// unchanged with respect to the version of this macro that transcribed the
// AMS tables as C++ arrays.
//
// 7. Uncertainties of the AMS-02 set
//
// The AMS-02 published uncertainties are not propagated into the histograms.
// The generator samples central values only, so bin errors would not affect
// the simulation, and the uncertainties of the four species are correlated
// with those of the measured Z = 1 and Z = 2 fluxes in a way that the
// published tables do not quantify.  All six AMS histograms are therefore
// stored with zero bin errors; the uncertainties of the measurements are given
// in the tables of the references cited in section 2.  The GSF set likewise
// stores central values only (section 8).
//
// 8. The GSF 2026 set
//
// The second set is the Global Spline Fit (GSF) 2026 model rather than a
// measurement: globalsplinefit 2.1.0 (PyPI, BSD-3-Clause) with data set 2026.1,
// G. Dembinski et al., arXiv:2609.32649.  It is a spline fit in log rigidity to
// a global compilation of cosmic-ray measurements, with four composition
// groups (H, He, O*, Fe*).  The default solar modulation is used: the Solar
// Cycle 24 average (December 2008 - December 2019), that is time_interval=None
// in the package.  The local interstellar spectrum (time_interval="LIS") is
// not used.
//
// GSF is a continuous B-spline, so the GSF set is stored as TGraph objects
// rather than histograms.  Each graph is sampled at 200 points per decade of
// kinetic energy per nucleon from 1 GeV/n to 1 PeV/n; the abscissa is the
// total kinetic energy of the nucleus E_k = A (E_k/A) and the ordinate is the
// model flux density dPhi/dE_k.  The five graphs are
//
//     GSF_Proton     p     1 GeV     - 1 PeV     total kinetic energy  (A = 1)
//     GSF_Deuteron   D     2 GeV     - 2 PeV     total kinetic energy  (A = 2)
//     GSF_Helium     He    4.003 GeV - 4.003 PeV total kinetic energy  (A = 4.003)
//     GSF_Helium4    4He   4 GeV     - 4 PeV     total kinetic energy  (A = 4)
//     GSF_Helium3    3He   3 GeV     - 3 PeV     total kinetic energy  (A = 3)
//
// The kinetic-energy-per-nucleon range is 1 GeV/n to 1 PeV/n for every
// species; the five graphs have independent kinetic-energy grids.  The four
// species graphs are used by run_GSF_full.mac; GSF_Helium is the total helium
// flux of the fit, kept for reference.  The total helium keeps the package
// convention: the package (nuclei.dat) stores its He group as the single
// A = 4.003 species, which is the kinematic mass used for GSF_Helium; the 4He
// and 3He files use A = 4 and 3.  The graphs are read with
//
//     /MusAirS/PCR/Energy/Spectrum/Graph primary_cosmic_ray.root GSF_Proton
//
// The model values are pre-tabulated by code/scripts/make_gsf_spectrum_table.py
// in one file per species in code/scripts/data/, because neither Python nor
// the Python package is a build or run dependency of this macro.  Every file
// stores the total kinetic energy and the flux density dPhi/dE_k at 1201
// points and the tables store central values only.  The 3He and 4He files are
// sampled on their own kinetic-energy grids and come from the total helium
// flux of the fit with the AMS 3He/4He ratio of sections 3-4 applied in
// rigidity,
//
//     r34(R) = 3He/4He,   Phi_4He = Phi_He/(1 + r34),   Phi_3He = r34 Phi_4He,
//
// using the measured ratio table over 1.92-21.1 GV, the fit above 21.1 GV and
// the frozen value below 1.92 GV.  GSF H is exactly p + D and GSF He is the
// total helium flux; only the four species graphs and the total helium graph
// are stored, since H does not correspond to a single Geant4 particle in this
// set (the generator samples one species per run).  The D/p ratio is the
// model's own (0.0269 at 21.1 GV, 0.0378 at 1.8 TV and 0.0514 at 100 TV); the
// AMS-02 constant 0.027 is not imposed on the GSF set.
//
// GSF treats the deuteron as a sub-leading species of the hydrogen group: the
// fit constrains the D spectrum through a D/p ratio law, and the lowest
// kinetic-energy points of GSF_Deuteron are a model extrapolation in which the
// D/p ratio falls well below its measured value.  The production configuration
// starts at 11.56 GeV, that is 13.3 GV, so this region is not sampled.
//
// 9. Data files
//
// The numerical input of this macro is committed in code/scripts/data/ and
// copied next to the macro by CMakeLists.txt.  In the working directory of the
// macro (the build directory in the documented usage) the files are in data/:
//
//     ams_z1_flux.csv          AMS-02 Z = 1 flux, 72 rows
//     ams_z2_flux.csv          AMS-02 Z = 2 flux, 68 rows
//     ams_dp_ratio.csv         AMS-02 D/p ratio, 26 rows
//     ams_he3_he4_ratio.csv    AMS-02 3He/4He ratio, 26 rows
//     gsf_p.csv                GSF 2026 protons, 1201 rows
//     gsf_d.csv                GSF 2026 deuterons, 1201 rows
//     gsf_he.csv               GSF 2026 total helium, 1201 rows
//     gsf_he4.csv              GSF 2026 4He, 1201 rows
//     gsf_he3.csv              GSF 2026 3He, 1201 rows
//
// The files have one header row with the column names, then numeric data rows
// and no comment lines.  The column order, units and conventions are
// documented in code/README.md and in the header/docstring of
// code/scripts/make_gsf_spectrum_table.py; this macro records them here as
// well.
//
//   ams_z1_flux.csv, ams_z2_flux.csv:
//       rigidity_min_GV, rigidity_max_GV, flux
//       flux in m^-2 s^-1 sr^-1 GV^-1, bins contiguous and increasing.
//   ams_dp_ratio.csv, ams_he3_he4_ratio.csv:
//       rigidity_min_GV, rigidity_max_GV, ratio
//       ratio of the two fluxes in the same rigidity bin.
//   gsf_p.csv, gsf_d.csv, gsf_he.csv, gsf_he4.csv, gsf_he3.csv:
//       E_k_GeV, dPhi_dE_k
//       total kinetic energy per nucleus in GeV and the flux density in
//       m^-2 s^-1 sr^-1 GeV^-1.  Each file has 1201 rows ordered by increasing
//       kinetic energy and is sampled with 200 points per decade of kinetic
//       energy per nucleon from 1 GeV/n to 1 PeV/n.
//
// The AMS-02 files are the published tables transcribed with full double
// precision.  The GSF file is generated with
//
//     pip install globalsplinefit==2.1.0
//     python3 code/scripts/make_gsf_spectrum_table.py
//
// and documents the model, the sampling, the species definitions and the 3He
// prescription in its header and in the script docstring.  This macro needs
// neither Python nor globalsplinefit at build or run time.

#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

// Nuclear masses (GeV).
constexpr auto kProtonMass{0.93827208816};
constexpr auto kDeuteronMass{1.87561294257};
constexpr auto kHelium4Mass{3.7273794066};
constexpr auto kHelium3Mass{2.8083916074};

// Data files; relative to the working directory.  CMakeLists.txt copies
// code/scripts/data/ to the build directory.
constexpr auto kZ1FluxFile{"data/ams_z1_flux.csv"};
constexpr auto kZ2FluxFile{"data/ams_z2_flux.csv"};
constexpr auto kDeuteronToProtonRatioFile{"data/ams_dp_ratio.csv"};
constexpr auto kHelium3ToHelium4RatioFile{"data/ams_he3_he4_ratio.csv"};
constexpr auto kGSFProtonFile{"data/gsf_p.csv"};
constexpr auto kGSFDeuteronFile{"data/gsf_d.csv"};
constexpr auto kGSFHeliumFile{"data/gsf_he.csv"};
constexpr auto kGSFHelium4File{"data/gsf_he4.csv"};
constexpr auto kGSFHelium3File{"data/gsf_he3.csv"};

// -----------------------------------------------------------------------------
// Small CSV helpers
// -----------------------------------------------------------------------------

// Parse a decimal number; the whole field must be consumed.
auto ToNumber(const std::string& field, double& value) -> bool {
    char* end{};
    value = std::strtod(field.c_str(), &end);
    return end != field.c_str() and *end == '\0' and std::isfinite(value);
}

// Split one CSV line into its comma-separated fields.
auto SplitCsvLine(const std::string& line, std::vector<std::string>& fields) -> void {
    fields.clear();
    std::size_t begin{0};
    while (true) {
        const auto comma{line.find(',', begin)};
        if (comma == std::string::npos) {
            fields.push_back(line.substr(begin));
            return;
        }
        fields.push_back(line.substr(begin, comma - begin));
        begin = comma + 1;
    }
}

// Open a data file and print a clear error with the expected location.
auto OpenDataFile(const char* path) -> std::ifstream {
    std::ifstream file{path};
    if (not file) {
        std::printf(
            "create_primary_cosmic_ray: cannot open the data file %s\n"
            "  The data files are committed in code/scripts/data/ and are copied to the\n"
            "  build directory by CMakeLists.txt.  The GSF table is regenerated with\n"
            "      pip install globalsplinefit==2.1.0\n"
            "      python3 code/scripts/make_gsf_spectrum_table.py\n",
            path);
    }
    return file;
}

// Read a CSV table with one header row and numeric data rows: the first
// non-empty line is the column header and is skipped, every other non-empty
// line is a row of `columns` comma-separated numbers.  The column order and
// units are documented in section 9 and in code/README.md.  Returns an empty
// vector on error.
auto ReadNumericTable(const char* path, std::size_t columns) -> std::vector<std::vector<double>> {
    auto file{OpenDataFile(path)};
    if (not file) {
        return {};
    }
    std::vector<std::vector<double>> rows;
    std::vector<std::string> fields;
    std::string line;
    std::size_t lineNumber{0};
    bool headerSeen{false};
    while (std::getline(file, line)) {
        ++lineNumber;
        if (not line.empty() and line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (not headerSeen) {
            headerSeen = true; // column header
            continue;
        }
        SplitCsvLine(line, fields);
        if (fields.size() != columns) {
            std::printf("create_primary_cosmic_ray: %s line %zu has %zu columns, expected %zu\n",
                        path, lineNumber, fields.size(), columns);
            return {};
        }
        std::vector<double> values(columns);
        for (std::size_t i = 0; i < columns; ++i) {
            if (not ToNumber(fields[i], values[i])) {
                std::printf("create_primary_cosmic_ray: cannot parse %s line %zu column %zu\n",
                            path, lineNumber, i + 1);
                return {};
            }
        }
        rows.push_back(std::move(values));
    }
    if (not headerSeen) {
        std::printf("create_primary_cosmic_ray: the data file %s has no column header\n", path);
        return {};
    }
    return rows;
}

// One row of a published flux table.
struct FluxBin {
    double rigidityMin; // GV
    double rigidityMax; // GV
    double flux;        // m^-2 s^-1 sr^-1 GV^-1
};

// One row of a published flux-ratio table.
struct RatioBin {
    double rigidityMin; // GV
    double rigidityMax; // GV
    double ratio;
};

// The four AMS-02 input tables (section 2).
struct AMSTables {
    std::vector<FluxBin> z1Flux;
    std::vector<FluxBin> z2Flux;
    std::vector<RatioBin> deuteronToProtonRatio;
    std::vector<RatioBin> helium3ToHelium4Ratio;
};

// Convert the numeric rows of a flux table and validate the rigidity bins.
auto MakeFluxBins(const char* path, std::size_t expectedBins) -> std::vector<FluxBin> {
    const auto rows{ReadNumericTable(path, 3)};
    if (rows.size() != expectedBins) {
        if (not rows.empty()) {
            std::printf("create_primary_cosmic_ray: %s has %zu rows, expected %zu\n",
                        path, rows.size(), expectedBins);
        }
        return {};
    }
    std::vector<FluxBin> bins;
    bins.reserve(rows.size());
    for (const auto& row : rows) {
        bins.push_back(FluxBin{row[0], row[1], row[2]});
    }
    for (std::size_t i = 0; i < bins.size(); ++i) {
        const auto& bin{bins[i]};
        if (not(bin.rigidityMin > 0 and bin.rigidityMax > bin.rigidityMin) or not std::isfinite(bin.flux) or bin.flux < 0) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is invalid\n", path, i);
            return {};
        }
        if (i > 0 and std::abs(bin.rigidityMin - bins[i - 1].rigidityMax) > 1e-9 * bin.rigidityMin) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is not contiguous with bin %zu\n",
                        path, i, i - 1);
            return {};
        }
    }
    return bins;
}

// Convert the numeric rows of a ratio table and validate the rigidity bins.
auto MakeRatioBins(const char* path, std::size_t expectedBins) -> std::vector<RatioBin> {
    const auto rows{ReadNumericTable(path, 3)};
    if (rows.size() != expectedBins) {
        if (not rows.empty()) {
            std::printf("create_primary_cosmic_ray: %s has %zu rows, expected %zu\n",
                        path, rows.size(), expectedBins);
        }
        return {};
    }
    std::vector<RatioBin> bins;
    bins.reserve(rows.size());
    for (const auto& row : rows) {
        bins.push_back(RatioBin{row[0], row[1], row[2]});
    }
    for (std::size_t i = 0; i < bins.size(); ++i) {
        const auto& bin{bins[i]};
        if (not(bin.rigidityMin > 0 and bin.rigidityMax > bin.rigidityMin) or not std::isfinite(bin.ratio) or bin.ratio <= 0) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is invalid\n", path, i);
            return {};
        }
        if (i > 0 and std::abs(bin.rigidityMin - bins[i - 1].rigidityMax) > 1e-9 * bin.rigidityMin) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is not contiguous with bin %zu\n",
                        path, i, i - 1);
            return {};
        }
    }
    return bins;
}

// Continuation of the flux ratios above the last measured rigidity (21.1 GV),
// from Phys. Rev. Lett. 132 (2024) 261001: the D/p ratio is constant above
// 13 GV [Eq. (4)] and the 3He/4He ratio is a single power law above 4.5 GV
// [Fig. 4].
constexpr auto kDeuteronToProtonRatioAbove21GV{0.027};
constexpr auto kHelium3ToHelium4Normalization{0.142};
constexpr auto kHelium3ToHelium4ReferenceRigidity{4.5}; // GV
constexpr auto kHelium3ToHelium4Index{-0.289};

// Kinetic energy (MeV) of a nucleus of charge Z (in units of e) and mass M
// (GeV) at rigidity R (GV).  Since R = p/(Z e), p = Z R and
//     E_k = sqrt(p^2 + M^2) - M.
auto KineticEnergy(double rigidity, int charge, double mass) -> double {
    const auto momentum{charge * rigidity};                             // GeV
    return (std::sqrt(momentum * momentum + mass * mass) - mass) * 1e3; // MeV
}

// Row of a ratio table matching the given rigidity bin, or nullptr.
auto FindRatio(const std::vector<RatioBin>& table, double rigidityMin, double rigidityMax) -> const RatioBin* {
    for (const auto& bin : table) {
        if (std::abs(bin.rigidityMin - rigidityMin) < 1e-6 and std::abs(bin.rigidityMax - rigidityMax) < 1e-6) {
            return &bin;
        }
    }
    return nullptr;
}

// D/p in the given rigidity bin: measured up to 21.1 GV, continued above, and
// frozen below 1.92 GV where deuterons are not measured.
auto DeuteronToProton(const AMSTables& tables, double rigidityMin, double rigidityMax) -> double {
    if (const auto* bin{FindRatio(tables.deuteronToProtonRatio, rigidityMin, rigidityMax)}) {
        return bin->ratio;
    }
    if (std::sqrt(rigidityMin * rigidityMax) < tables.deuteronToProtonRatio.front().rigidityMin) {
        return tables.deuteronToProtonRatio.front().ratio;
    }
    return kDeuteronToProtonRatioAbove21GV;
}

// 3He/4He in the given rigidity bin: measured up to 21.1 GV, continued above.
auto Helium3ToHelium4(const AMSTables& tables, double rigidityMin, double rigidityMax) -> double {
    if (const auto* bin{FindRatio(tables.helium3ToHelium4Ratio, rigidityMin, rigidityMax)}) {
        return bin->ratio;
    }
    const auto rigidity{std::sqrt(rigidityMin * rigidityMax)};
    return kHelium3ToHelium4Normalization * std::pow(rigidity / kHelium3ToHelium4ReferenceRigidity, kHelium3ToHelium4Index);
}

// Spectrum bin in the variables of the tables: rigidity edges in GV and
// bin-averaged flux in m^-2 s^-1 sr^-1 GV^-1.
struct SpeciesBin {
    double rigidityMin;
    double rigidityMax;
    double flux;
};

// Convert a rigidity spectrum into the histogram read by the generator: the
// abscissa becomes the total kinetic energy of the primary in MeV and the
// content the flux density per MeV, dPhi/dE_k = Phi (R2 - R1)/(E_k2 - E_k1).
auto MakeHistogram(const char* name, const char* title, const std::vector<SpeciesBin>& bins, int charge, double mass) -> TH1* {
    std::vector<double> edges(bins.size() + 1);
    for (std::size_t i = 0; i < bins.size(); ++i) {
        edges[i] = KineticEnergy(bins[i].rigidityMin, charge, mass);
    }
    edges[bins.size()] = KineticEnergy(bins.back().rigidityMax, charge, mass);

    auto* histogram{new TH1D(name, title, static_cast<int>(bins.size()), edges.data())};
    histogram->GetXaxis()->SetTitle("E_{k} [MeV]");
    histogram->GetYaxis()->SetTitle("d#Phi/dE_{k} [m^{-2} s^{-1} sr^{-1} MeV^{-1}]");
    for (std::size_t i = 0; i < bins.size(); ++i) {
        const auto rigidityWidth{bins[i].rigidityMax - bins[i].rigidityMin}; // GV
        const auto energyWidth{edges[i + 1] - edges[i]};                     // MeV
        histogram->SetBinContent(i + 1, bins[i].flux * rigidityWidth / energyWidth);
        // SetBinContent assigns the Poisson error sqrt(content) by default;
        // the published uncertainties are not propagated (see section 7).
        histogram->SetBinError(i + 1, 0);
    }
    return histogram;
}

// -----------------------------------------------------------------------------
// GSF 2026 dense point table (section 8)
// -----------------------------------------------------------------------------

constexpr std::size_t kGSFPoints{1201}; // 200 points per decade x 6 decades + 1
constexpr std::size_t kGSFPointsPerDecade{200};

// One GSF species sampled in total kinetic energy, in the units of the
// generator: abscissa in MeV, ordinate per MeV.
struct GSFSpectrum {
    std::vector<double> energy; // MeV, total kinetic energy per nucleus
    std::vector<double> flux;   // m^-2 s^-1 sr^-1 MeV^-1
};

// Convert the numeric rows of one GSF file and validate the species.
auto MakeGSFSpectrum(const char* path, const char* species,
                     std::vector<std::vector<double>> rows,
                     double expectedEnergyMinMeV, double expectedEnergyMaxMeV) -> GSFSpectrum {
    GSFSpectrum spectrum;
    if (rows.size() != kGSFPoints) {
        if (not rows.empty()) {
            std::printf("create_primary_cosmic_ray: %s has %zu rows, expected %zu\n",
                        path, rows.size(), kGSFPoints);
        }
        return spectrum;
    }
    spectrum.energy.reserve(rows.size());
    spectrum.flux.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& row{rows[i]}; // E_k_GeV, dPhi_dE_k
        const auto energyMeV{row[0] * 1e3};
        const auto fluxPerMeV{row[1] / 1e3};
        if (not(energyMeV > 0) or not std::isfinite(fluxPerMeV) or fluxPerMeV <= 0) {
            std::printf("create_primary_cosmic_ray: GSF species %s point %zu is invalid\n", species, i);
            return {};
        }
        if (i > 0 and energyMeV <= spectrum.energy.back()) {
            std::printf("create_primary_cosmic_ray: GSF species %s points are not increasing\n", species);
            return {};
        }
        spectrum.energy.push_back(energyMeV);
        spectrum.flux.push_back(fluxPerMeV);
    }
    if (std::abs(spectrum.energy.front() - expectedEnergyMinMeV) > 1e-9 * expectedEnergyMinMeV or
        std::abs(spectrum.energy.back() - expectedEnergyMaxMeV) > 1e-9 * expectedEnergyMaxMeV) {
        std::printf("create_primary_cosmic_ray: GSF species %s spans %.6g-%.6g MeV, expected %.6g-%.6g MeV\n",
                    species, spectrum.energy.front(), spectrum.energy.back(),
                    expectedEnergyMinMeV, expectedEnergyMaxMeV);
        return {};
    }
    const auto ratio{spectrum.energy[1] / spectrum.energy[0]};
    if (std::abs(ratio - std::pow(10.0, 1.0 / static_cast<double>(kGSFPointsPerDecade))) > 1e-9 * ratio) {
        std::printf("create_primary_cosmic_ray: GSF species %s is not sampled with 200 points per decade\n", species);
        return {};
    }
    std::printf("GSF file %-8s %4zu points  %10.4g - %10.4g MeV  %zu points/decade\n",
                species, spectrum.energy.size(), spectrum.energy.front(),
                spectrum.energy.back(), kGSFPointsPerDecade);
    return spectrum;
}

// Make the TGraph read by PrimaryCosmicRayGenerator: x in MeV, y per MeV.
auto MakeGSFGraph(const char* name, const char* title, const std::vector<double>& energy,
                  const std::vector<double>& value) -> TGraph* {
    auto* graph{new TGraph(static_cast<int>(energy.size()), energy.data(), value.data())};
    graph->SetName(name);
    graph->SetTitle(title);
    graph->GetXaxis()->SetTitle("E_{k} [MeV]");
    graph->GetYaxis()->SetTitle("d#Phi/dE_{k} [m^{-2} s^{-1} sr^{-1} MeV^{-1}]");
    return graph;
}

// Linear interpolation of a GSF graph value at the given kinetic energy, in
// log-log space (all values are positive), for the report below.
auto InterpolateGSF(const GSFSpectrum& spectrum, const std::vector<double>& value, double energyMeV) -> double {
    const auto index{std::lower_bound(spectrum.energy.begin(), spectrum.energy.end(), energyMeV) - spectrum.energy.begin()};
    if (index == 0) {
        return value.front();
    }
    if (index >= spectrum.energy.size()) {
        return value.back();
    }
    const auto x0{std::log(spectrum.energy[index - 1])};
    const auto x1{std::log(spectrum.energy[index])};
    const auto y0{std::log(value[index - 1])};
    const auto y1{std::log(value[index])};
    const auto t{(std::log(energyMeV) - x0) / (x1 - x0)};
    return std::exp(y0 + t * (y1 - y0));
}

} // namespace

auto create_primary_cosmic_ray() -> int {
    // The numerical input is read and validated before the output file is
    // opened, and the ratio-bin consistency is checked below before the file
    // is created, so an input error never leaves a partial ROOT file.
    const AMSTables AMS{
        MakeFluxBins(kZ1FluxFile, 72),
        MakeFluxBins(kZ2FluxFile, 68),
        MakeRatioBins(kDeuteronToProtonRatioFile, 26),
        MakeRatioBins(kHelium3ToHelium4RatioFile, 26)};
    if (AMS.z1Flux.empty() or AMS.z2Flux.empty()
        or AMS.deuteronToProtonRatio.empty() or AMS.helium3ToHelium4Ratio.empty()) {
        return 1;
    }
    const auto gsfProton{MakeGSFSpectrum(kGSFProtonFile, "p",
                                        ReadNumericTable(kGSFProtonFile, 2), 1e3, 1e9)};
    const auto gsfDeuteron{MakeGSFSpectrum(kGSFDeuteronFile, "D",
                                          ReadNumericTable(kGSFDeuteronFile, 2), 2e3, 2e9)};
    const auto gsfHelium{MakeGSFSpectrum(kGSFHeliumFile, "He",
                                        ReadNumericTable(kGSFHeliumFile, 2),
                                        4.003e3, 4.003e9)};
    const auto gsfHelium4{MakeGSFSpectrum(kGSFHelium4File, "4He",
                                         ReadNumericTable(kGSFHelium4File, 2), 4e3, 4e9)};
    const auto gsfHelium3{MakeGSFSpectrum(kGSFHelium3File, "3He",
                                         ReadNumericTable(kGSFHelium3File, 2), 3e3, 3e9)};
    if (gsfProton.energy.empty() or gsfDeuteron.energy.empty()
        or gsfHelium.energy.empty() or gsfHelium4.energy.empty()
        or gsfHelium3.energy.empty()) {
        return 1;
    }

    // Every bin of the ratio tables must be a bin of the corresponding flux
    // table; otherwise the decomposition would silently fall back to the
    // high-rigidity continuation.
    const auto hasBin{[](const auto& table, double rigidityMin, double rigidityMax) {
        for (const auto& bin : table) {
            if (std::abs(bin.rigidityMin - rigidityMin) < 1e-6 and std::abs(bin.rigidityMax - rigidityMax) < 1e-6) {
                return true;
            }
        }
        return false;
    }};
    for (const auto& bin : AMS.deuteronToProtonRatio) {
        if (not hasBin(AMS.z1Flux, bin.rigidityMin, bin.rigidityMax)) {
            std::printf("create_primary_cosmic_ray: D/p bin %.2f-%.2f GV is not a bin of the Z = 1 table\n", bin.rigidityMin, bin.rigidityMax);
            return 1;
        }
    }
    for (const auto& bin : AMS.helium3ToHelium4Ratio) {
        if (not hasBin(AMS.z2Flux, bin.rigidityMin, bin.rigidityMax)) {
            std::printf("create_primary_cosmic_ray: 3He/4He bin %.2f-%.2f GV is not a bin of the Z = 2 table\n", bin.rigidityMin, bin.rigidityMax);
            return 1;
        }
    }

    TFile file{"primary_cosmic_ray.root", "NEW"};
    if (file.IsZombie()) {
        std::printf("create_primary_cosmic_ray: cannot create primary_cosmic_ray.root (does the file already exist?)\n");
        return 1;
    }

    // Decomposition: Phi_p = Phi_Z1/(1 + r_D) and Phi_4He = Phi_Z2/(1 + r_3)
    // with the complements Phi_D = r_D Phi_p and Phi_3He = r_3 Phi_4He.  The
    // AMS_Hydrogen and AMS_Helium histograms keep the published values.
    std::vector<SpeciesBin> hydrogen;
    std::vector<SpeciesBin> helium;
    std::vector<SpeciesBin> proton;
    std::vector<SpeciesBin> deuteron;
    std::vector<SpeciesBin> helium4;
    std::vector<SpeciesBin> helium3;
    hydrogen.reserve(AMS.z1Flux.size());
    proton.reserve(AMS.z1Flux.size());
    deuteron.reserve(AMS.z1Flux.size());
    helium.reserve(AMS.z2Flux.size());
    helium4.reserve(AMS.z2Flux.size());
    helium3.reserve(AMS.z2Flux.size());

    for (const auto& bin : AMS.z1Flux) {
        const auto ratio{DeuteronToProton(AMS, bin.rigidityMin, bin.rigidityMax)};
        const auto protonFlux{bin.flux / (1 + ratio)};
        hydrogen.push_back({bin.rigidityMin, bin.rigidityMax, bin.flux});
        proton.push_back({bin.rigidityMin, bin.rigidityMax, protonFlux});
        deuteron.push_back({bin.rigidityMin, bin.rigidityMax, protonFlux * ratio});
    }
    for (const auto& bin : AMS.z2Flux) {
        const auto ratio{Helium3ToHelium4(AMS, bin.rigidityMin, bin.rigidityMax)};
        const auto helium4Flux{bin.flux / (1 + ratio)};
        helium.push_back({bin.rigidityMin, bin.rigidityMax, bin.flux});
        helium4.push_back({bin.rigidityMin, bin.rigidityMax, helium4Flux});
        helium3.push_back({bin.rigidityMin, bin.rigidityMax, helium4Flux * ratio});
    }

    // The four species are ordered by decreasing flux; the two measured totals
    // come last because they are stored for reference only.  All titles follow
    // the same scheme: "<flux>, AMS-02 (<rigidity range>)".
    const std::array<TH1*, 6> histograms{
        MakeHistogram("AMS_Proton", "Proton flux, AMS-02 (1.00-1800 GV)", proton, 1, kProtonMass),
        MakeHistogram("AMS_Helium4", "4He flux, AMS-02 (1.92-3000 GV)", helium4, 2, kHelium4Mass),
        MakeHistogram("AMS_Deuteron", "Deuteron flux, AMS-02 (1.00-1800 GV)", deuteron, 1, kDeuteronMass),
        MakeHistogram("AMS_Helium3", "3He flux, AMS-02 (1.92-3000 GV)", helium3, 2, kHelium3Mass),
        MakeHistogram("AMS_Hydrogen", "Hydrogen flux (p + D), AMS-02 (1.00-1800 GV)", hydrogen, 1, kProtonMass),
        MakeHistogram("AMS_Helium", "Helium flux (4He + 3He), AMS-02 (1.92-3000 GV)", helium, 2, kHelium4Mass),
    };

    // GSF 2026 set: five central-value graphs.  The four species graphs are
    // used by run_GSF_full.mac; GSF_Helium is the total helium graph kept for
    // reference.
    const std::array<TGraph*, 5> GSFGraphs{
        MakeGSFGraph("GSF_Proton", "Proton flux, GSF 2026 (1 GeV-1 PeV total kinetic energy)",
                     gsfProton.energy, gsfProton.flux),
        MakeGSFGraph("GSF_Deuteron", "Deuteron flux, GSF 2026 (2 GeV-2 PeV total kinetic energy)",
                     gsfDeuteron.energy, gsfDeuteron.flux),
        MakeGSFGraph("GSF_Helium", "Helium flux (4He + 3He), GSF 2026 (4.003 GeV-4.003 PeV total kinetic energy)",
                     gsfHelium.energy, gsfHelium.flux),
        MakeGSFGraph("GSF_Helium4", "4He flux, GSF 2026 (4 GeV-4 PeV total kinetic energy)",
                     gsfHelium4.energy, gsfHelium4.flux),
        MakeGSFGraph("GSF_Helium3", "3He flux, GSF 2026 (3 GeV-3 PeV total kinetic energy)",
                     gsfHelium3.energy, gsfHelium3.flux),
    };

    for (auto* histogram : histograms) {
        histogram->Write();
        std::printf("%-14s %3d bins  %10.4g - %10.4g MeV  integral %11.4g m^-2 s^-1 sr^-1\n",
                    histogram->GetName(),
                    histogram->GetNbinsX(),
                    histogram->GetXaxis()->GetXmin(),
                    histogram->GetXaxis()->GetXmax(),
                    histogram->Integral("width"));
    }

    std::printf("\nGSF 2026 set (globalsplinefit 2.1.0, data set 2026.1, Solar Cycle 24 average)\n");
    for (auto* graph : GSFGraphs) {
        graph->Write();
    }
    const auto printGraph{[](const TGraph& graph) {
        std::printf("%-14s %4d points  %10.4g - %10.4g MeV\n",
                    graph.GetName(), graph.GetN(),
                    graph.GetX()[0], graph.GetX()[graph.GetN() - 1]);
    }};
    for (const auto* graph : GSFGraphs) {
        printGraph(*graph);
    }

    // Continuity of the two ratios at the junction (21.1 GV), where the
    // measured ratios are replaced by their fits.
    const auto& lastDeuteronBin{AMS.deuteronToProtonRatio.back()};
    const auto& lastHeliumBin{AMS.helium3ToHelium4Ratio.back()};
    const auto junction{lastDeuteronBin.rigidityMax};
    std::printf("\njunction at %.1f GV: D/p measured %.4f, fit %.4f;  3He/4He measured %.4f, fit %.4f\n",
                junction,
                lastDeuteronBin.ratio,
                kDeuteronToProtonRatioAbove21GV,
                lastHeliumBin.ratio,
                kHelium3ToHelium4Normalization * std::pow(junction / kHelium3ToHelium4ReferenceRigidity, kHelium3ToHelium4Index));

    // Report the interpolated flux densities at 10 TeV total kinetic energy.
    constexpr auto tenTeVMeV{1e7}; // 10 TeV
    const std::array<GSFSpectrum, 5> GSFSpectra{
        gsfProton, gsfDeuteron, gsfHelium, gsfHelium4, gsfHelium3};
    std::printf("\nGSF flux density at 10 TeV total kinetic energy (graph interpolation):\n");
    for (std::size_t i = 0; i < GSFGraphs.size(); ++i) {
        const auto& spectrum{GSFSpectra[i]};
        const auto value{InterpolateGSF(spectrum, spectrum.flux, tenTeVMeV)};
        std::printf("  %-14s %12.5g /MeV\n", GSFGraphs[i]->GetName(), value);
    }

    file.Close();
    return 0;
}
