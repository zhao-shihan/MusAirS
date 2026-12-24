# MusAirS

Simulation of cosmic ray air showers.

[![Build and test (AMD64 GNU/Linux)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml/badge.svg)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml)

![MusAirS](document/picture/proton_shower.png "A proton shower.")

## Requirements

MusAirS requires [Mustard](https://github.com/zhao-shihan/Mustard) 0.26.1220 or later and its [dependencies](https://github.com/zhao-shihan/Mustard?tab=readme-ov-file#required-dependencies):

- ROOT ≥ 6.36.00 (components `Core Imt MathCore Hist Tree ROOTDataFrame ROOTNTuple RIO`),
- Geant4 ≥ 11.2.0 (components `ui_all gdml vis_all`),
- MPI ≥ 4.1,
- CMake ≥ 3.25, Ninja (or GNU Make), and GCC ≥ 13, Clang ≥ 19, IntelLLVM ≥ 2025 or MSVC ≥ 19.50.

Mustard is found with CPM. An installed Mustard is used when `find_package` finds one; otherwise CPM downloads it into `.cache/cpm`. The first configure needs network access, and later configures reuse the cache.

CRMC support is enabled by default on Linux. The current model is EPOS.LHC-R, implemented under `MusAirSCRMC::EPOSLHCR`; the generic CRMC layer holds the shared interface, cross-section table and physics helpers. The offline cross-section generator is the separate `MusAirSGenCRMCXSTable` target, and new CRMC models can be added as model modules.

CPM uses an installed, patched CRMC v2.2.1 when available and otherwise downloads CRMC v2.2.1 and builds its static libraries. An installed CRMC must include the MusAirS reseed interface (`CRMC_MUSAIRS_RESEED_API_VERSION`); older patched installations are rejected. Source builds and static CRMC installations need a Fortran compiler and the Boost development libraries (`filesystem`, `iostreams`, `program_options`, `system`). CRMC is supported on Linux; pass `-DMUSAIRS_USE_CRMC=OFF` on other platforms. The EPOS.LHC-R data are installed by MusAirS for a source-built CRMC; an installed CRMC supplies its own `share/crmc` and `etc/crmc.param`.

Runtime data lives under `data/`: `data/crmc/` contains the EPOS.LHC-R inelastic cross-section table, and `data/primary-cosmic-ray/` contains the AMS-02 and GSF primary-spectrum tables. CMake copies `data/` and `scripts/` into the build root. An installation places scripts in `share/MusAirS/` and data in `share/MusAirS/data/`.

## Build

From the source directory:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Useful options:

| Option                                             | Default       | Meaning                                                  |
| -------------------------------------------------- | ------------- | -------------------------------------------------------- |
| `MUSAIRS_BUILD_TESTING`                            | `OFF`         | build the MusAirS test suite                             |
| `MUSAIRS_CRMC_HEPEVT_SIZE`                         | `10000`       | HEPEVT capacity when CRMC is built from source           |
| `MUSAIRS_CRMC_STRICT_ENERGY_CHECK`                 | `OFF`         | extra CRMC final-state energy diagnostic warnings        |
| `MUSAIRS_ENABLE_IPO`                               | `ON`          | LTO/IPO in Release for the MusAirS targets               |
| `MUSAIRS_UNITY_BUILD` / `MUSAIRS_FULL_UNITY_BUILD` | `OFF` / `OFF` | unity build (also forwarded to an in-tree Mustard)       |
| `MUSAIRS_USE_CRMC`                                 | `ON`          | enable CRMC support (Linux only)                         |
| `MUSAIRS_USE_SHARED_MSVC_RT`                       | `ON`          | MSVC runtime library, shared (`.dll`) or static (`.lib`) |
| `MUSAIRS_WERROR`                                   | `OFF`         | treat MusAirS compilation warnings as errors             |

An in-tree Mustard inherits `MUSAIRS_UNITY_BUILD`, `MUSAIRS_FULL_UNITY_BUILD` and `MUSAIRS_USE_SHARED_MSVC_RT` and is built with `MUSTARD_USE_FFTW=OFF`.

## Running

With CRMC enabled, source the generated environment script before running the application or the table generator:

```sh
source build/musairs-env-epos-lhc-r.sh                      # build tree
source <prefix>/share/MusAirS/musairs-env-epos-lhc-r.sh     # installed tree
```

The script sets the CRMC input paths:

- `MUSAIRS_CRMC_CROSS_SECTION_TABLE`: EPOS.LHC-R cross-section table,
- `MUSAIRS_CRMC_PARAM_FILE`: `crmc.param`,
- `MUSAIRS_CRMC_DATA_DIR`: CRMC data directory.

A missing or invalid value stops the program and asks the user to source the script. `crmc.param` stores absolute paths, so the build and installation trees stay fixed; reconfigure or reinstall after moving.

In the build directory, show the command-line help:

```sh
./MusAirS --help
```

Common runtime options provided by Mustard's CLI:

| Option                                             | Meaning                                                                                                                                                                               |
| -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `-v`, `--verbose`                                  | raise verbosity (-2 quiet ... 2 verbose; repeatable, e.g. `-vv`)                                                                                                                      |
| `-q`, `--quiet`                                    | lower verbosity (repeatable; can be mixed with `-v`)                                                                                                                                  |
| `--lite`                                           | do not print the Mustard banner                                                                                                                                                       |
| `--rng <engine>`                                   | random engine, one of `xoshiro256**`, `xoshiro256++`, `xoshiro256+`, `xoshiro512**`, `xoshiro512++`, `xoshiro512+`, `mt1993764`, `mt1993732` and `splitmix64`; default `xoshiro512**` |
| `--seed <int64>`                                   | seed; `0` uses a random device, otherwise deterministic (a predefined deterministic seed is used by default)                                                                         |
| `--physics-list <list>`                            | Geant4 reference or registered physics list                                                                                                                                           |
| `--import-dd`, `--export-dd`, `--emport-dd <file>` | detector description import/export/emport before `/run/initialize`                                                                                                                    |
| `--mustard-version`, `--mustard-version-short`     | print the Mustard version                                                                                                                                                             |

One engine serves both CLHEP's global engine and ROOT's `gRandom`. In MPI runs each `/run/beamOn` receives mutually exclusive seeds. Use `--seed` for reproducible production runs.

### Interactive session

Run interactively:

```sh
./MusAirS
```

or

```sh
./MusAirS -i <macro_for_initialization>
```

Without a macro, a default initialization macro sets up a 1 TeV proton from 100 km with GPS and opens the viewer when visualization is available. Issue `/run/beamOn` to start.

### Batch session

Run sequentially:

```sh
./MusAirS <run_macro>
```

Run in parallel:

```sh
mpiexec -n <nproc> ./MusAirS <run_macro>
```

Each MPI process writes its own output file inside a directory named after the requested file (plus a node subdirectory on a cluster), with a `_p<rank>` suffix (e.g. `MusAirS/MusAirS_p0.root`). Merge or reduce the per-rank files afterwards.

## Testing

Configure with tests enabled and run CTest:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMUSAIRS_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The unit tests cover the cross-section table loader, EPOS.LHC-R cross-section service, nuclide and projectile conversion, CRMC configuration concepts and the common physics-list configuration. The regression tests run reference and EPOS.LHC-R simulations, including valid and invalid transition settings. Unit tests build with or without CRMC; regression tests adapt to `MUSAIRS_USE_CRMC`. The regression tests need Bash, and the MPI table test needs an MPI launcher.

## Coordinates

### Coordinate system

| **Coordinate** | **Direction** |
| -------------- | ------------- |
| +X             | East          |
| -X             | West          |
| +Y             | North         |
| -Y             | South         |
| +Z             | Sky           |
| -Z             | Ground        |

### Angular coordinates in results

| **Coordinate** | **Expression**                           | **Direction**                                                           |
| -------------- | ---------------------------------------- | ----------------------------------------------------------------------- |
| phi            | $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ | $0$: North, $\frac{\pi}{2}$: East, $\pi$: South, $\frac{3\pi}{2}$: West |
| Zenith         | $-\hat p_z$                              | $1$: Vertical, $0$: Horizon                                             |

Both angles describe the arrival direction. `Zenith` is the cosine of the arrival zenith angle.

## Physics lists

With CRMC enabled, the default physics list is `EPOS.LHC-R_FTFP_BERT`. It uses EPOS.LHC-R for high-energy hadronic inelastic final states of nucleons, pions, kaons and positive nuclei, and caps the reference high-energy string model at the upper transition edge. Without CRMC, the default is `FTFP_BERT`.

Registered EPOS.LHC-R lists are:

- `EPOS.LHC-R_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`,
- `EPOS.LHC-R-noHS_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`.

The `noHS` lists disable EPOS.LHC-R hadronic rescattering. Any [Geant4 reference physics list](https://geant4-userdoc.web.cern.ch/UsersGuides/PhysicsListGuide/html/reference_PL/index.html) is also accepted. The electromagnetic part is replaced by `EM Opt1`, so electromagnetic suffixes have no effect.

The EPOS.LHC-R/high-energy string transition range defaults to **300–500 GeV/n**. The same range controls the reference/CRMC cross-section blend. It is set before `/run/initialize` or in the Idle state with unit-bearing commands:

```text
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMin 300 GeV
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMax 500 GeV
```

The lower edge must be at least 100 GeV/n; the upper edge must be above the lower edge and below the replaced high-energy model limit and 1 PeV/n. The loaded table must cover the range from `TransitionMin` to 1 PeV/n. Below 100 GeV/n only Geant4 reference models are used. Values ≤ 0 are rejected by the Geant4 UI. Model-boundary values are rejected because Geant4 treats model energy ranges as closed intervals. Invalid PreInit values are reported at `/run/initialize`; invalid Idle values fail immediately.

For protons, neutrons, pions, kaons and positive light ions (deuterons, tritons, He-3 and alpha particles), the CRMC inelastic cross section replaces the reference one above the transition and is blended with it in the transition region, with the same energy weight as the final-state model.

### Physics configuration

The main program applies the common MusAirS physics configuration to every selected physics list, including reference lists.

- Production cuts default to **340 m** for e-, **360 m** for e+, **2.5 km** for gamma and **1 m** for protons. Restore them with `/MusAirS/Cut/RestoreDefaultProductionCut`.
- Stable particles with kinetic energy below **100 MeV** are killed at production and after each step; set the threshold with `/MusAirS/Cut/TrackingCut` (`0 MeV` disables it). Primaries are included. Muons and pions are tracked normally.
- Neutrons have a **10 ms** tracking time limit and the same kinetic-energy limit as `/MusAirS/Cut/TrackingCut`. `TrackingCut 0 MeV` disables the kinetic-energy cuts and keeps the 10 ms limit.
- Hadronic and electromagnetic tables are extended to **1 PeV**.
- The gamma-to-muon-pair, positron-to-muon-pair, muon-to-muon-pair and positron-to-hadrons processes of `G4EmExtraPhysics` are enabled. They can be switched off with Geant4 commands before `/run/initialize`.
- Spin-dependent muon decay, the hadron decay tables and the hadron decay-with-spin extension are registered.

`/MusAirS/Cut/KillEMShower` and `/MusAirS/Cut/KillNeutrino` discard the corresponding particles right after production. `KillEMShower yes` also sets the gamma, e- and e+ cuts to the maximum range cut and kills the electromagnetic shower; `no` restores the default cuts (340 m, 360 m and 2.5 km) and prints a warning. The `lite` example macros use `yes`.

### Limitations

- Elastic scattering keeps Geant4 reference models and cross sections.
- Positive ions up to A = 210 use EPOS.LHC-R final states with Geant4 reference cross sections. Ions with A > 210 stay on the reference path; above the transition upper edge Geant4 has no model and the run stops.
- EPOS.LHC-R Full can crash in CRMC (`hepmcstore_`) for high-energy Pb-208 + Ar-40 at some seeds. Events exceeding the HEPEVT capacity (`MUSAIRS_CRMC_HEPEVT_SIZE`, default 10000) are truncated and become fatal in the model; raising the capacity requires rebuilding CRMC.
- The table covers the 12 projectiles listed above; π0, K0/anti-K0 and anti-nucleons stay outside it.

## Cross-section table and generator

The EPOS.LHC-R inelastic cross-section table is committed at `data/crmc/epos-lhc-r-inelastic-xs.csv` and installed under `share/MusAirS/data/`. It contains **501** logarithmically spaced energy points over **[100 GeV/n, 1 PeV/n]** for 12 projectiles (p, n, π±, K±, K0L, K0S, d, t, He-3, α) and the 10 G4_AIR target nuclides (60,120 data rows). Energies are per nucleon in GeV and cross sections are in mb; the runtime converts them to Geant4 units and interpolates linearly in log energy and log cross section. Values come from Monte Carlo, so regenerated tables differ run to run.

The producer is the `MusAirSGenCRMCXSTable` executable:

```sh
source build/musairs-env-epos-lhc-r.sh
mpiexec -n <nproc> MusAirSGenCRMCXSTable \
    --output data/crmc/epos-lhc-r-inelastic-xs.csv
```

`--output` is required. `--model` defaults to `EPOS.LHC-R`; `--points`, `--energy-min` and `--energy-max` default to 501 points and [100 GeV/n, 1 PeV/n]. Custom ranges are recorded in the table metadata. Only EPOS.LHC-R is implemented.

## Example macros

Example Geant4 macros are in `scripts/`. `scripts/run-GSF-full.mac` uses the GSF 2026 graphs; `scripts/run-AMS-full.mac` uses the AMS-02 histograms. The `full` and `lite` variants for the GSF, AMS-02 and p x^-2.7 spectra are generated by `scripts/make-example-macros.py`; the `lite` variants use `KillEMShower yes`. `run-gamma-pow2.mac` and `vis.mac` are handwritten.

For details on Geant4 macros, see the [Geant4 Book For Application Developers](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/index.html) and [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html).

## Geometry and field

Geometry and field are configured in [scripts/MusAirS.yaml](scripts/MusAirS.yaml), a YAML file using Geant4 units (MeV, mm, ns). Import a modified YAML file with:

```sh
/Mustard/Detector/Description/Import another.yaml
/Mustard/Detector/Description/Emport another.yaml
```

`Emport` exports, imports and exports again. The same operations are available as `--import-dd`, `--export-dd` and `--emport-dd` before `/run/initialize`.

### Atmosphere

The atmosphere follows the [International Standard Atmosphere](https://en.wikipedia.org/wiki/International_Standard_Atmosphere) and uses an implementation valid up to 90 km, the default atmosphere top. Slices use `G4_AIR` composition at the pressure, temperature and density of each slice. `SliceMode` selects equal-altitude or equal-pressure slicing; the atmosphere top, mode and slice count are set in `MusAirS.yaml`.

The ground (`EarthMaterial`) and world (`WorldMaterial`) volumes also use `G4_AIR` composition; they use water and galactic densities respectively, with default NTP conditions. The cross-section table covers the 10 G4_AIR target isotopes.

### Geomagnetic field

A uniform magnetic field is supported. Its vector is set in `MusAirS.yaml` in Geant4 units (one tesla is $10^{-3}~\mathrm{MeV}\cdot\mathrm{ns}/\mathrm{mm}^2$).

### Ground elevation

The ground is at sea level by default and can be raised in `MusAirS.yaml`, for example for a plateau detector. The ground altitude must lie between 0 and the atmosphere top.

## Primary particles

MusAirS has two primary generators: the built-in primary cosmic ray (PCR) generator, which is the default, and the Geant4 [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) (GPS).

### Primary cosmic ray generator

`/MusAirS/Generator/SwitchToPCR` selects the PCR generator after GPS has been used.

The PCR generator accepts any Geant4 particle and reads the kinetic-energy spectrum from a formula, a histogram or a graph:

```sh
/MusAirS/PCR/Particle                    proton
/MusAirS/PCR/Energy/Spectrum/Graph       primary-cosmic-ray.root GSF_Proton
/MusAirS/PCR/Energy/Min                  3 GeV
/MusAirS/PCR/Energy/Max                  1 TeV
```

The primary vertex lies on the atmosphere top, along the line through the ground center `(0, 0, GroundAltitude)` in the sampled direction. The zenith distribution is proportional to $\cos\theta$ over the range accepted by the world volume, with uniform azimuth. The default proposal is $\propto\cos^2\theta$ (`ZenithPower`, $n=2$); proposals and weights are listed under Direction sampling. Charged primaries are deflected by the geomagnetic field during tracking.

The example file `primary-cosmic-ray.root` is built in the build directory by `scripts/create_primary_cosmic_ray.cxx`:

```sh
root -l -b -q create_primary_cosmic_ray.cxx
```

The builder reads `data/primary-cosmic-ray/` and writes AMS-02 histograms (`AMS_*`) and GSF 2026 graphs (`GSF_*`) to the same file. The GSF graphs are used by `scripts/run-GSF-full.mac`; the AMS-02 histograms are used by `scripts/run-AMS-full.mac`.

The AMS-02 set contains four primary species and two published totals:

| Histogram      | Species                             |
| -------------- | ----------------------------------- |
| `AMS_Proton`   | protons                             |
| `AMS_Helium4`  | ⁴He                                 |
| `AMS_Deuteron` | deuterons                           |
| `AMS_Helium3`  | ³He                                 |
| `AMS_Hydrogen` | Z = 1 flux as published (p + D)     |
| `AMS_Helium`   | Z = 2 flux as published (⁴He + ³He) |

The fluxes are the seven-year AMS-02 data [Phys. Rept. **894** (2021) 1]. The D/p and ³He/⁴He ratios come from [Phys. Rev. Lett. **132** (2024) 261001], measured over 1.92–21.1 GV and extrapolated above that range. `AMS_Hydrogen` and `AMS_Helium` are kept for comparisons; the four species spectra sum to them.

The GSF set is the Global Spline Fit model, `globalsplinefit` 2.1.0 with data set 2026.1 [arXiv:2609.32649], using its default solar modulation (Solar Cycle 24 average). It contains five graphs: `GSF_Proton`, `GSF_Deuteron`, `GSF_Helium4`, `GSF_Helium3` and the total-helium `GSF_Helium`. The GSF ³He spectrum is produced by splitting the model's total helium flux with the same ³He/⁴He ratio as the AMS-02 set, applied in rigidity. `GSF_Helium` keeps the package's A = 4.003 convention; the ⁴He and ³He graphs use A = 4 and 3.

The GSF graphs are generated with:

```sh
pip install globalsplinefit==2.1.0
python3 scripts/make-gsf-spectrum-table.py
```

The script writes `data/primary-cosmic-ray/gsf-{p,d,he,he4,he3}.csv`.

### Spectra data files

The numerical input is under `data/primary-cosmic-ray/` and is copied to the build tree by CMake. Each file has a header row followed by numeric rows.

| File                    | Columns                         | Content                                     |
| ----------------------- | ------------------------------- | ------------------------------------------- |
| `ams-z1-flux.csv`       | `R_min_GV,R_max_GV,flux_per_GV` | AMS-02 Z = 1 flux, 72 bins, 1.00-1800 GV    |
| `ams-z2-flux.csv`       | `R_min_GV,R_max_GV,flux_per_GV` | AMS-02 Z = 2 flux, 68 bins, 1.92-3000 GV    |
| `ams-dp-ratio.csv`      | `R_min_GV,R_max_GV,ratio`       | AMS-02 D/p ratio, 26 bins, 1.92-21.1 GV     |
| `ams-he3-he4-ratio.csv` | `R_min_GV,R_max_GV,ratio`       | AMS-02 ³He/⁴He ratio, 26 bins, 1.92-21.1 GV |
| `gsf-p.csv`             | `E_k_GeV,dPhi_dE_k`             | GSF 2026 protons, 5001 points               |
| `gsf-d.csv`             | `E_k_GeV,dPhi_dE_k`             | GSF 2026 deuterons, 5001 points             |
| `gsf-he.csv`            | `E_k_GeV,dPhi_dE_k`             | GSF 2026 total helium, 5001 points          |
| `gsf-he4.csv`           | `E_k_GeV,dPhi_dE_k`             | GSF 2026 ⁴He, 5001 points                   |
| `gsf-he3.csv`           | `E_k_GeV,dPhi_dE_k`             | GSF 2026 ³He, 5001 points                   |

AMS-02 fluxes are in m⁻² s⁻¹ sr⁻¹ GV⁻¹ and ratios are dimensionless. GSF columns are total kinetic energy per nucleus in GeV and flux density in m⁻² s⁻¹ sr⁻¹ GeV⁻¹; each file has 5001 points sampled with 1000 points per decade in kinetic energy per nucleon. The AMS-02 and GSF example macros run the four species as four Geant4 runs in one session, writing `G4Run0` protons, `G4Run1` ⁴He, `G4Run2` deuterons and `G4Run3` ³He. Minimum kinetic energies correspond to the 13.3 GV vertical geomagnetic cutoff at Zhaoqing, $E_{k,\min}=\sqrt{(ZR_c)^2+M^2}-M$: 12.40 GeV for protons, 23.13 GeV for ⁴He, 11.56 GeV for deuterons and 23.94 GeV for ³He. The particle, spectrum and minimum energy can be changed between `beamOn` commands.

### Energy sampling

Sampling is selected with:

```sh
/MusAirS/PCR/Energy/Sampling/Mode  EnergyFlux
```

For spectrum $f(E)$ and proposal $g(E)$, the energy weight is $w_E(E)=f(E)/g(E)$. Direction sampling adds $w_\Omega(\Omega)$, so the stored weight is $w_E(E)w_\Omega(\Omega)$.

| Mode         | $g(E)$                               | $w_E(E)$                                 | Use                                                       |
| ------------ | ------------------------------------ | ---------------------------------------- | --------------------------------------------------------- |
| `Direct`     | $f(E)/I_f$                           | $I_f$                                    | reference, best for the lowest decade, cheapest per event |
| `EnergyFlux` | $E f(E)/I_{Ef}$                      | $I_{Ef}/E$                               | default for production, equal expected signal per event   |
| `LogUniform` | $1/[E\ln(E_{\max}/E_{\min})]$        | $f(E)E\ln(E_{\max}/E_{\min})$            | equal statistics per decade of energy                     |
| `Uniform`    | $1/(E_{\max}-E_{\min})$              | $f(E)(E_{\max}-E_{\min})$                | exploring a wide range quickly                            |
| `Custom`     | $g_{\text{user}}(E)/I_{\text{user}}$ | $f(E)I_{\text{user}}/g_{\text{user}}(E)$ | shaping the sample toward the observable of interest      |

Here $I_f=\int f(E)\,\mathrm{d}E$, $I_{Ef}=\int E f(E)\,\mathrm{d}E$ and $I_{\text{user}}=\int g_{\text{user}}(E)\,\mathrm{d}E$ are taken over the sampled range. `EnergyFlux` samples the differential energy flux $E f(E)$, giving events equal expected signal for a mean ground signal proportional to energy. The stored weight is the combined importance weight; the energy part includes its normalization, so combining runs needs exposure or composition weights. $w_\Omega(\Omega)$ is dimensionless.

Custom energy histograms and graphs are densities in $E$; divide counts by bin width, cover the sampling range, and use positive values with a finite positive integral.

### Direction sampling

The zenith angle is sampled over $\cos\theta \in [\cos\theta_{\max}, 1]$, where $\theta_{\max}$ follows from the world height and width; the azimuth is uniform. Select the mode with:

```sh
/MusAirS/PCR/Direction/Sampling/Mode  ZenithPower
```

The `ZenithPower` exponent, the custom proposal and its sampling resolution are set by:

```sh
/MusAirS/PCR/Direction/Sampling/Power             2
/MusAirS/PCR/Direction/Sampling/Custom/Formula    x^2
/MusAirS/PCR/Direction/Sampling/Custom/Histogram  direction.root h
/MusAirS/PCR/Direction/Sampling/Custom/Graph      direction.root g
/MusAirS/PCR/Direction/Sampling/Custom/NPoint     10000
```

Let $f(\Omega)=\cos\theta/\pi$ be the physical angular distribution over the downward hemisphere, $g(\Omega)$ the proposal, and $u_{\min}=\cos\theta_{\max}$. The world accepts the fraction $1-u_{\min}^2$ of $f(\Omega)$.

| Mode          | $g(\Omega)$                           | $w_\Omega(\Omega)$                                                        |
| ------------- | ------------------------------------- | ------------------------------------------------------------------------- |
| `Direct`      | $\propto \cos\theta$                  | $1-u_{\min}^2$                                                            |
| `ZenithPower` | $\propto \cos^n\theta$                | $\frac{2}{n+1}(1-u_{\min}^{n+1})\cos^{1-n}\theta$                         |
| `Custom`      | $\propto g_{\text{user}}(\cos\theta)$ | $\frac{2\cos\theta\,I_{\text{user},\Omega}}{g_{\text{user}}(\cos\theta)}$ |

$I_{\text{user},\Omega}=\int_{u_{\min}}^{1} g_{\text{user}}(u)\,\mathrm{d}u$. The `ZenithPower` exponent must be finite and non-negative; the default is $n=2$, so `Power` can be omitted for that value. $n=1$ gives `Direct`, and $n=0$ gives a uniform distribution in $\cos\theta$. The custom proposal must have positive values and a finite positive integral over the sampled range.

For `Custom`, $g_{\text{user}}(\cos\theta)$ is a formula in $x=\cos\theta$, or a histogram or graph over $[\cos\theta_{\max},1]$; histograms and graphs are densities in $x$. `NPoint` sets the CDF resolution (default 10000, allowed 10-1000000), and the CDF is rebuilt when the spectrum, `NPoint` or geometry changes.

### Units

The unit system is Geant4's (MeV, mm, ns). Spectrum formulas take kinetic energy in MeV, so explicit energy scales must use MeV; a 10 TeV cutoff is `exp(-x/1e7)`. Scale-free power laws such as `x^-2.7` are unaffected. The same convention applies to `/MusAirS/PCR/Energy/Sampling/Custom/Formula` and to histogram or graph abscissae. `/MusAirS/PCR/Energy/Min` and `/MusAirS/PCR/Energy/Max` take a value with a unit. Values outside a histogram or graph axis range are clamped with a warning; formula spectra use $[0, \text{DBL\_MAX}]$. The minimum must be positive and below the current maximum; the maximum must be above the current minimum. Direction custom distributions use $x=\cos\theta$.

### General Particle Source

Select GPS with:

```sh
/MusAirS/Generator/SwitchToGPSX
```

For example, generate protons from 100 km above sea level with a downward cosine-law angular distribution and an $E^{-2.7}$ kinetic energy spectrum from 3 GeV to 10 TeV:

```sh
/gps/particle         proton
/gps/position         0 0 100 km
/gps/ang/type         cos
/gps/ene/type         Pow
/gps/ene/alpha        -2.7
/gps/ene/min          3 GeV
/gps/ene/max          10 TeV
```

Detailed GPS usage is in the [Geant4 General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) documentation.

## Primary vertex data

Primary vertices are saved when enabled:

```sh
/MusAirS/Analysis/SavePrimaryVertexData yes
```

## Neutrinos

Neutrinos are killed at production by default. To track them and record ground hits:

```sh
/MusAirS/Cut/KillNeutrino no
```

The default `/MusAirS/Cut/TrackingCut 100 MeV` also discards neutrinos below 100 MeV; set `TrackingCut 0 MeV` to transport them.

## Output

Each Geant4 run writes its collections to the output file with the prefix `G4Run<id>-`. Set the file with `/Mustard/Analysis/FilePath <file>` before `/run/beamOn`; without it the file is `MusAirS_untitled`.

| Collection                                                                           | Content                                                                                            |
| ------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------- |
| `G4Run<id>-PrimaryVertex` (enabled by `/MusAirS/Analysis/SavePrimaryVertexData yes`) | one entry per primary particle, with fields `EvtID`, `PDGID`, `t0`, `x0`, `Ek0`, `p0` and `Weight` |
| `G4Run<id>-ReactionChain(<PDG ID>)`                                                  | the hitting track of that PDG ID and its complete parent chain up to the primary                   |

`ReactionChain` collections exist for PDG IDs that hit the ground at least once in a run. A hitting track has `KillProc == "<0|"`; a primary has `ParTrkID == -1` and `CreatProc == "|0>"`; `ParPDGID` is the parent's PDG ID (0 for a primary). Particles and antiparticles (e.g. PDG IDs 13 and -13) have separate collections. Entries are sorted by `TrkID` within an event; events follow beam-on order.

Track fields use Geant4 units (energy and momentum in MeV, time in ns, length in mm).

| Field                   | Meaning                                                                                        |
| ----------------------- | ---------------------------------------------------------------------------------------------- |
| `EvtID`                 | event number                                                                                   |
| `ParTrkID`, `TrkID`     | parent track ID (-1 for a primary) and track ID                                                |
| `PDGID`, `ParPDGID`     | particle PDG ID, and the PDG ID of its parent (0 for a primary)                                |
| `CreatProc`, `KillProc` | creator process name (`"\|0>"` for a primary), killer process name (`"<0\|"` for a ground hit) |
| `t0`, `x0`, `Ek0`, `p0` | time, position, kinetic energy and momentum at track creation                                  |
| `t`, `x`, `Ek`, `p`     | time, position, kinetic energy and momentum at track end                                       |
| `Sigma0`, `Sigma`       | spin direction at track creation and at track end                                              |
| `Helicity0`, `Helicity` | helicity (momentum direction times spin direction) at track creation and at track end          |
| `Zenith`, `phi`         | direction at the end of the track in the convention above                                      |
| `TrkLen`                | total track length                                                                             |
| `Weight`                | track weight (the Geant4 event weight propagated to every track)                               |

For a hitting track, end-of-track values are taken at the ground surface; for ancestors, at the end of tracking. `Sigma0` and `Sigma` hold the spin direction recorded by Geant4; they are zero for spinless particles and for spinful particles entering tracking without polarization. A charged particle carries its spin through the geomagnetic field. Tracks stopped by a discrete absorption process (pair production, photoelectric effect, inelastic hadronic interaction, annihilation) or by an at-rest process keep zero final energy and momentum; their `Zenith` and `phi` come from the momentum direction, or from the direction at the start of the last step if the direction was reset.

The collections are ROOT `RNTuple`s by default. To read the kinetic energy of muons reaching the ground in the first run:

```c++
ROOT::RDataFrame df{"G4Run0-ReactionChain(13)", "MusAirS.root"};
auto muonKineticEnergy{df.Filter("PDGID == 13 && KillProc == \"<0|\"").Take<float>("Ek")};
```

To write ROOT `TTree`s, set `MUSTARD_DATA_WRITER_DEFAULT_TARGET=TTree` before `/run/beamOn`; collection names are unchanged:

```c++
TFile file{"MusAirS.root"};
auto tree{file.Get<TTree>("G4Run0-ReactionChain(13)")};
tree->Draw("Ek", "PDGID == 13 && KillProc == \"<0|\"");
```

In parallel runs each MPI process writes its own file; merge or read the per-rank files together, e.g. with `hadd` for `TTree` output.

## Bug reports and contributions

Open an issue for bugs or a pull request for changes.
