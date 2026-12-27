// -*- C++ -*-
//
// Construction of the primary cosmic-ray spectra used by MusAirS.
//
// This macro builds the primary cosmic-ray spectra and writes them to
// primary-cosmic-ray.root, from where PrimaryCosmicRayGenerator reads them:
//
//     /MusAirS/PCR/Energy/Spectrum/Histogram primary-cosmic-ray.root AMS_Proton
//     /MusAirS/PCR/Energy/Spectrum/Graph     primary-cosmic-ray.root GSF_Proton
//
// Two independent sets are stored:
//
//   (i)  the AMS-02 measurements as TH1 histograms (AMS_*): the seven-year
//        Z = 1 and Z = 2 fluxes of Phys. Rept. 894 (2021) 1, decomposed into
//        p, D, 4He and 3He with the D/p and 3He/4He ratios of
//        Phys. Rev. Lett. 132 (2024) 261001,
//
//            Phi_p = Phi_Z1/(1 + r_D),    Phi_D = r_D Phi_p,
//            Phi_4He = Phi_Z2/(1 + r_3),  Phi_3He = r_3 Phi_4He,
//
//        with the ratios frozen below 1.92 GV and continued above 21.1 GV as
//        in the reference.  The histograms store central values only (zero
//        bin errors), and the two published totals are kept for reference.
//        The existing paper results use this set.
//   (ii) the GSF 2026 model as TGraph objects (GSF_*): p, D, total He and the
//        4He/3He split, sampled at 1000 points per decade of kinetic energy per
//        nucleon from 1 GeV/n to 100 TeV/n (5001 points per graph; the abscissa
//        is the total kinetic energy of the nucleus).  The model is
//        globalsplinefit 2.1.0, data set 2026.1 (arXiv:2609.32649), with the
//        package default Solar Cycle 24 modulation.  The total He is the
//        package's A = 4.003 nuclei.dat species and its split uses the AMS
//        3He/4He ratio.  Only central values are stored.  This is the set used
//        by the recommended complete example run-GSF-full.mac.
//
// The GSF deuteron is a sub-leading species of the hydrogen group: its lowest
// kinetic-energy points are a model extrapolation of the D/p ratio law.  The
// model D/p there is slightly above the measured values (0.0231-0.0238 at
// R = 3.4-4.0 GV versus 0.0224/0.0232, and 0.02004 versus 0.01939 in the
// lowest measured bin), and the example macro's 11.56 GeV minimum does not
// sample this region.
//
// Both sets are read in the Geant4 unit system: the abscissa is the total
// kinetic energy of the nucleus in MeV and the ordinate is the flux density
// dPhi/dE_k in m^-2 s^-1 sr^-1 MeV^-1.  A histogram bin integral is the flux
// in that kinetic-energy interval; a graph is interpolated between its points.
//
// The numerical input is committed in data/primary-cosmic-ray/ (one header
// row, then numeric rows): the AMS-02 files have columns
// R_min_GV,R_max_GV,flux_per_GV (or ...,ratio for the ratio tables), and the
// GSF files have columns E_k_GeV,dPhi_dE_k.  The macro takes the
// data directory and an optional output file; to regenerate an existing file,
// remove it first and run from the build directory:
//
//     root -l -b -q 'create_primary_cosmic_ray.cxx("data/primary-cosmic-ray")'
//
// The build generates and installs primary-cosmic-ray.root automatically.
//
// The GSF tables are regenerated with
//
//     pip install globalsplinefit==2.1.0
//     python3 scripts/make-gsf-spectrum-table.py --helium-ratio-file data/primary-cosmic-ray/ams-he3-he4-ratio.csv --output-dir data/primary-cosmic-ray
//
// this macro needs neither Python nor globalsplinefit at build or run time.
//
#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace {

// Nuclear masses (GeV).
constexpr auto kProtonMass{0.93827208816};
constexpr auto kDeuteronMass{1.87561294257};
constexpr auto kHelium4Mass{3.7273794066};
constexpr auto kHelium3Mass{2.8083916074};

// The input data directory is passed explicitly to create_primary_cosmic_ray().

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
            "create_primary_cosmic_ray: cannot open the data file %s.\n"
            "  The data files are committed in data/primary-cosmic-ray/ and are copied to the\n"
            "  build directory by CMakeLists.txt.  The GSF table is regenerated with\n"
            "      pip install globalsplinefit==2.1.0\n"
            "      python3 scripts/make-gsf-spectrum-table.py --helium-ratio-file data/primary-cosmic-ray/ams-he3-he4-ratio.csv --output-dir data/primary-cosmic-ray\n"
            "  Pass the data directory as the first argument to create_primary_cosmic_ray().\n",
            path);
    }
    return file;
}

// Read a CSV table with one header row and numeric data rows: the first
// non-empty line is the column header and is skipped, every other non-empty
// line is a row of `columns` comma-separated numbers.  The column formats and
// units are documented at the top of this file.  Returns an empty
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
            std::printf("create_primary_cosmic_ray: %s line %zu has %zu columns, expected %zu.\n",
                        path, lineNumber, fields.size(), columns);
            return {};
        }
        std::vector<double> values(columns);
        for (std::size_t i = 0; i < columns; ++i) {
            if (not ToNumber(fields[i], values[i])) {
                std::printf("create_primary_cosmic_ray: cannot parse %s line %zu column %zu.\n",
                            path, lineNumber, i + 1);
                return {};
            }
        }
        rows.push_back(std::move(values));
    }
    if (not headerSeen) {
        std::printf("create_primary_cosmic_ray: the data file %s has no column header.\n", path);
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

// The four AMS-02 input tables.
struct AMSTables {
    std::vector<FluxBin> z1Flux;
    std::vector<FluxBin> z2Flux;
    std::vector<RatioBin> deuteronToProtonRatio;
    std::vector<RatioBin> helium3ToHelium4Ratio;
};

// Convert a numeric rigidity-bin table and validate the bins and their
// contiguity; `valid` checks the value column of the bin type.
template<typename Bin, typename Make, typename Valid>
auto MakeBins(const char* path, std::size_t expectedBins, Make make, Valid valid) -> std::vector<Bin> {
    const auto rows{ReadNumericTable(path, 3)};
    if (rows.size() != expectedBins) {
        if (not rows.empty()) {
            std::printf("create_primary_cosmic_ray: %s has %zu rows, expected %zu.\n",
                        path, rows.size(), expectedBins);
        }
        return {};
    }
    std::vector<Bin> bins;
    bins.reserve(rows.size());
    for (const auto& row : rows) {
        bins.push_back(make(row));
    }
    for (std::size_t i = 0; i < bins.size(); ++i) {
        const auto& bin{bins[i]};
        if (not(bin.rigidityMin > 0 and bin.rigidityMax > bin.rigidityMin) or not valid(bin)) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is invalid.\n", path, i);
            return {};
        }
        if (i > 0 and std::abs(bin.rigidityMin - bins[i - 1].rigidityMax) > 1e-9 * bin.rigidityMin) {
            std::printf("create_primary_cosmic_ray: %s bin %zu is not contiguous with bin %zu.\n",
                        path, i, i - 1);
            return {};
        }
    }
    return bins;
}

// Convert the numeric rows of a flux table.
auto MakeFluxBins(const char* path, std::size_t expectedBins) -> std::vector<FluxBin> {
    return MakeBins<FluxBin>(
        path, expectedBins,
        [](const auto& row) { return FluxBin{row[0], row[1], row[2]}; },
        [](const FluxBin& bin) { return std::isfinite(bin.flux) and bin.flux >= 0; });
}

// Convert the numeric rows of a flux-ratio table.
auto MakeRatioBins(const char* path, std::size_t expectedBins) -> std::vector<RatioBin> {
    return MakeBins<RatioBin>(
        path, expectedBins,
        [](const auto& row) { return RatioBin{row[0], row[1], row[2]}; },
        [](const RatioBin& bin) { return std::isfinite(bin.ratio) and bin.ratio > 0; });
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

// Row of a rigidity-bin table matching the given bin, or nullptr.
template<typename Bin>
auto FindBin(const std::vector<Bin>& table, double rigidityMin, double rigidityMax) -> const Bin* {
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
    if (const auto bin{FindBin(tables.deuteronToProtonRatio, rigidityMin, rigidityMax)}) {
        return bin->ratio;
    }
    if (std::sqrt(rigidityMin * rigidityMax) < tables.deuteronToProtonRatio.front().rigidityMin) {
        return tables.deuteronToProtonRatio.front().ratio;
    }
    return kDeuteronToProtonRatioAbove21GV;
}

// 3He/4He in the given rigidity bin: measured up to 21.1 GV, continued above.
auto Helium3ToHelium4(const AMSTables& tables, double rigidityMin, double rigidityMax) -> double {
    if (const auto bin{FindBin(tables.helium3ToHelium4Ratio, rigidityMin, rigidityMax)}) {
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

    auto histogram{new TH1D(name, title, static_cast<int>(bins.size()), edges.data())};
    histogram->GetXaxis()->SetTitle("E_{k} [MeV]");
    histogram->GetYaxis()->SetTitle("d#Phi/dE_{k} [m^{-2} s^{-1} sr^{-1} MeV^{-1}]");
    for (std::size_t i = 0; i < bins.size(); ++i) {
        const auto rigidityWidth{bins[i].rigidityMax - bins[i].rigidityMin}; // GV
        const auto energyWidth{edges[i + 1] - edges[i]};                     // MeV
        histogram->SetBinContent(i + 1, bins[i].flux * rigidityWidth / energyWidth);
        // SetBinContent assigns the Poisson error sqrt(content) by default;
        // the published uncertainties are not propagated.
        histogram->SetBinError(i + 1, 0);
    }
    return histogram;
}

// -----------------------------------------------------------------------------
// GSF 2026 dense point table
// -----------------------------------------------------------------------------

constexpr std::size_t kGSFPoints{5001}; // 1000 points per decade x 5 decades + 1
constexpr std::size_t kGSFPointsPerDecade{1000};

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
            std::printf("create_primary_cosmic_ray: %s has %zu rows, expected %zu.\n",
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
            std::printf("create_primary_cosmic_ray: GSF species %s point %zu is invalid.\n", species, i);
            return {};
        }
        if (i > 0 and energyMeV <= spectrum.energy.back()) {
            std::printf("create_primary_cosmic_ray: GSF species %s points are not increasing.\n", species);
            return {};
        }
        spectrum.energy.push_back(energyMeV);
        spectrum.flux.push_back(fluxPerMeV);
    }
    if (std::abs(spectrum.energy.front() - expectedEnergyMinMeV) > 1e-9 * expectedEnergyMinMeV or
        std::abs(spectrum.energy.back() - expectedEnergyMaxMeV) > 1e-9 * expectedEnergyMaxMeV) {
        std::printf("create_primary_cosmic_ray: GSF species %s spans %.10g-%.10g MeV, expected %.10g-%.10g MeV.\n",
                    species, spectrum.energy.front(), spectrum.energy.back(),
                    expectedEnergyMinMeV, expectedEnergyMaxMeV);
        return {};
    }
    const auto expectedRatio{std::pow(10.0, 1.0 / static_cast<double>(kGSFPointsPerDecade))};
    for (std::size_t i = 1; i < spectrum.energy.size(); ++i) {
        if (std::abs(spectrum.energy[i] / spectrum.energy[i - 1] - expectedRatio) > 1e-9 * expectedRatio) {
            std::printf("create_primary_cosmic_ray: GSF species %s is not sampled with 1000 points per decade.\n", species);
            return {};
        }
    }
    std::printf("GSF file %-8s %4zu points  %10.4g - %10.4g MeV  %zu points/decade\n",
                species, spectrum.energy.size(), spectrum.energy.front(),
                spectrum.energy.back(), kGSFPointsPerDecade);
    return spectrum;
}

// Make the TGraph read by PrimaryCosmicRayGenerator: x in MeV, y per MeV.
auto MakeGSFGraph(const char* name, const char* title, const std::vector<double>& energy,
                  const std::vector<double>& value) -> TGraph* {
    auto graph{new TGraph(static_cast<int>(energy.size()), energy.data(), value.data())};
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

auto create_primary_cosmic_ray(const char* dataDir, const char* outputFile = "primary-cosmic-ray.root") -> int {
    if (dataDir == nullptr or *dataDir == '\0') {
        std::printf("create_primary_cosmic_ray: data directory must be given as the first argument.\n");
        return 1;
    }
    if (outputFile == nullptr or *outputFile == '\0') {
        std::printf("create_primary_cosmic_ray: output file name must not be empty.\n");
        return 1;
    }
    const std::filesystem::path dataPath{dataDir};
    const auto dataFile{[&dataPath](const char* name) {
        return (dataPath / name).string();
    }};
    const auto z1FluxFile{dataFile("ams-z1-flux.csv")};
    const auto z2FluxFile{dataFile("ams-z2-flux.csv")};
    const auto deuteronToProtonRatioFile{dataFile("ams-dp-ratio.csv")};
    const auto helium3ToHelium4RatioFile{dataFile("ams-he3-he4-ratio.csv")};
    const auto gsfProtonFile{dataFile("gsf-p.csv")};
    const auto gsfDeuteronFile{dataFile("gsf-d.csv")};
    const auto gsfHeliumFile{dataFile("gsf-he.csv")};
    const auto gsfHelium4File{dataFile("gsf-he4.csv")};
    const auto gsfHelium3File{dataFile("gsf-he3.csv")};
    // The numerical input is read and validated before the output file is
    // opened, and the ratio-bin consistency is checked below before the file
    // is created, so an input error never leaves a partial ROOT file.
    const AMSTables AMS{
        MakeFluxBins(z1FluxFile.c_str(), 72),
        MakeFluxBins(z2FluxFile.c_str(), 68),
        MakeRatioBins(deuteronToProtonRatioFile.c_str(), 26),
        MakeRatioBins(helium3ToHelium4RatioFile.c_str(), 26)};
    if (AMS.z1Flux.empty() or AMS.z2Flux.empty() or AMS.deuteronToProtonRatio.empty() or AMS.helium3ToHelium4Ratio.empty()) {
        return 1;
    }
    const auto gsfProton{MakeGSFSpectrum(gsfProtonFile.c_str(), "p",
                                         ReadNumericTable(gsfProtonFile.c_str(), 2), 1e3, 1e8)};
    const auto gsfDeuteron{MakeGSFSpectrum(gsfDeuteronFile.c_str(), "D",
                                           ReadNumericTable(gsfDeuteronFile.c_str(), 2), 2e3, 2e8)};
    const auto gsfHelium{MakeGSFSpectrum(gsfHeliumFile.c_str(), "He",
                                         ReadNumericTable(gsfHeliumFile.c_str(), 2),
                                         4.003e3, 4.003e8)};
    const auto gsfHelium4{MakeGSFSpectrum(gsfHelium4File.c_str(), "4He",
                                          ReadNumericTable(gsfHelium4File.c_str(), 2), 4e3, 4e8)};
    const auto gsfHelium3{MakeGSFSpectrum(gsfHelium3File.c_str(), "3He",
                                          ReadNumericTable(gsfHelium3File.c_str(), 2), 3e3, 3e8)};
    if (gsfProton.energy.empty() or gsfDeuteron.energy.empty() or gsfHelium.energy.empty() or gsfHelium4.energy.empty() or gsfHelium3.energy.empty()) {
        return 1;
    }

    // Every bin of the ratio tables must be a bin of the corresponding flux
    // table; otherwise the decomposition would silently fall back to the
    // high-rigidity continuation.
    for (const auto& bin : AMS.deuteronToProtonRatio) {
        if (FindBin(AMS.z1Flux, bin.rigidityMin, bin.rigidityMax) == nullptr) {
            std::printf("create_primary_cosmic_ray: D/p bin %.2f-%.2f GV is not a bin of the Z = 1 table.\n", bin.rigidityMin, bin.rigidityMax);
            return 1;
        }
    }
    for (const auto& bin : AMS.helium3ToHelium4Ratio) {
        if (FindBin(AMS.z2Flux, bin.rigidityMin, bin.rigidityMax) == nullptr) {
            std::printf("create_primary_cosmic_ray: 3He/4He bin %.2f-%.2f GV is not a bin of the Z = 2 table.\n", bin.rigidityMin, bin.rigidityMax);
            return 1;
        }
    }

    TFile file{outputFile, "NEW"};
    if (file.IsZombie()) {
        std::printf("create_primary_cosmic_ray: cannot create %s (does the file already exist?).\n", outputFile);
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
    // used by run-GSF-full.mac; GSF_Helium is the total helium graph kept for
    // reference.
    const std::array<TGraph*, 5> GSFGraphs{
        MakeGSFGraph("GSF_Proton", "Proton flux, GSF 2026 (1 GeV-100 TeV total kinetic energy)",
                     gsfProton.energy, gsfProton.flux),
        MakeGSFGraph("GSF_Deuteron", "Deuteron flux, GSF 2026 (2 GeV-200 TeV total kinetic energy)",
                     gsfDeuteron.energy, gsfDeuteron.flux),
        MakeGSFGraph("GSF_Helium", "Helium flux (4He + 3He), GSF 2026 (4.003 GeV-400.3 TeV total kinetic energy)",
                     gsfHelium.energy, gsfHelium.flux),
        MakeGSFGraph("GSF_Helium4", "4He flux, GSF 2026 (4 GeV-400 TeV total kinetic energy)",
                     gsfHelium4.energy, gsfHelium4.flux),
        MakeGSFGraph("GSF_Helium3", "3He flux, GSF 2026 (3 GeV-300 TeV total kinetic energy)",
                     gsfHelium3.energy, gsfHelium3.flux),
    };

    for (auto histogram : histograms) {
        histogram->Write();
        std::printf("%-14s %3d bins  %10.4g - %10.4g MeV  integral %11.4g m^-2 s^-1 sr^-1\n",
                    histogram->GetName(),
                    histogram->GetNbinsX(),
                    histogram->GetXaxis()->GetXmin(),
                    histogram->GetXaxis()->GetXmax(),
                    histogram->Integral("width"));
    }

    std::printf("\nGSF 2026 set (globalsplinefit 2.1.0, data set 2026.1, Solar Cycle 24 average)\n");
    for (auto graph : GSFGraphs) {
        graph->Write();
    }
    const auto printGraph{[](const TGraph& graph) {
        std::printf("%-14s %4d points  %10.4g - %10.4g MeV\n",
                    graph.GetName(), graph.GetN(),
                    graph.GetX()[0], graph.GetX()[graph.GetN() - 1]);
    }};
    for (const auto graph : GSFGraphs) {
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
