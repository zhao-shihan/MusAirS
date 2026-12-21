# MusAirS

Simulation of cosmic ray air shower.

[![Build and test (AMD64 GNU/Linux)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml/badge.svg)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml)

![MusAirS](document/picture/proton_shower.png "A proton shower.")

## Content

- [MusAirS](#musairs)
  - [Content](#content)
  - [Quick start](#quick-start)
    - [Dependencies](#dependencies)
    - [How to build (GNU/Linux)](#how-to-build-gnulinux)
    - [How to run](#how-to-run)
      - [Interactive session](#interactive-session)
      - [Batch session](#batch-session)
    - [Testing](#testing)
  - [Coordinate convention](#coordinate-convention)
    - [Coordinate system](#coordinate-system)
    - [Angular Coordinate (in result)](#angular-coordinate-in-result)
  - [Choose a physics list](#choose-a-physics-list)
    - [Physics configuration](#physics-configuration)
  - [Run macro](#run-macro)
  - [Geometry and field](#geometry-and-field)
    - [Atmosphere modeling](#atmosphere-modeling)
      - [States](#states)
      - [Components](#components)
      - [Slicing](#slicing)
    - [Geomagnetic field](#geomagnetic-field)
    - [Elevating the ground](#elevating-the-ground)
  - [Primary particles](#primary-particles)
    - [Primary cosmic ray generator](#primary-cosmic-ray-generator)
      - [Spectra data files](#spectra-data-files)
      - [Direction sampling](#direction-sampling)
      - [Units](#units)
    - [General Particle Source (GPS)](#general-particle-source-gps)
  - [Save primary vertex data](#save-primary-vertex-data)
  - [Who ordered neutrino?](#who-ordered-neutrino)
  - [Interpret the result](#interpret-the-result)
  - [Bug tracking](#bug-tracking)
  - [Contributing](#contributing)

## Quick start

### Dependencies

MusAirS requires [Mustard](https://github.com/zhao-shihan/Mustard) 0.26.1220 or later and its [dependencies](https://github.com/zhao-shihan/Mustard?tab=readme-ov-file#required-dependencies):

- ROOT ≥ 6.36.00 (components `Core Imt MathCore Hist Tree ROOTDataFrame ROOTNTuple RIO`),
- Geant4 ≥ 11.2.0 (components `ui_all gdml vis_all`),
- MPI ≥ 4.1,
- CMake ≥ 3.25, Ninja (or GNU Make), and GCC ≥ 13, Clang ≥ 19, IntelLLVM ≥ 2025 or MSVC ≥ 19.50.

MusAirS finds Mustard with CPM. An installed Mustard is used when `find_package` finds one; otherwise CPM downloads it into the source cache `.cache/cpm`. The first configure needs network, and later configures reuse the cache.

CRMC support is enabled by default on Linux. CRMC is the generator framework; MusAirS currently provides the EPOS.LHC-R model on top of it. The model-independent G4 integration is in `source/MusAirS/Physics/CRMC/`, and the EPOS-specific code is in `source/MusAirS/Physics/CRMC/EPOSLHCR/`, so other CRMC models, such as QGSJET, can be added as sibling modules later. CPM first tries an installed, patched CRMC v2.2.1 (`find_package`, for example with `CMAKE_PREFIX_PATH`), and otherwise downloads CRMC v2.2.1 and builds its static libraries. The EPOS.LHC-R tables are installed by MusAirS when CRMC is built from source; an installed CRMC supplies its own `share/crmc` and `etc/crmc.param`. CRMC is Linux-only: on other platforms configure fails unless `-DMUSAIRS_USE_CRMC=OFF` is passed. A Fortran compiler is required when CRMC is built from source or an installed static CRMC is used; an installed shared CRMC does not need one. The Boost development libraries (`filesystem`, `iostreams`, `program_options`, and `system`) are required when CRMC is built from source.

### How to build (GNU/Linux)

In the source directory, execute:
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Useful build options:

| Option                                             | Default       | Meaning                                                  |
| -------------------------------------------------- | ------------- | -------------------------------------------------------- |
| `MUSAIRS_BUILD_TESTING`                            | `OFF`         | build the MusAirS test suite                             |
| `MUSAIRS_CRMC_HEPEVT_SIZE`                         | `10000`       | HEPEVT capacity when CRMC is built from source           |
| `MUSAIRS_CRMC_STRICT_ENERGY_CHECK`                 | `OFF`         | extra CRMC model final-state energy diagnostic warnings  |
| `MUSAIRS_ENABLE_IPO`                               | `ON`          | LTO/IPO in Release, for the MusAirS target               |
| `MUSAIRS_UNITY_BUILD` / `MUSAIRS_FULL_UNITY_BUILD` | `OFF` / `OFF` | unity build (also forwarded to an in-tree Mustard)       |
| `MUSAIRS_USE_CRMC`                                 | `ON`          | enable CRMC support (Linux only)                         |
| `MUSAIRS_USE_SHARED_MSVC_RT`                       | `ON`          | MSVC runtime library, shared (`.dll`) or static (`.lib`) |
| `MUSAIRS_WERROR`                                   | `OFF`         | treat MusAirS compilation warnings as errors             |

An in-tree Mustard inherits the `MUSAIRS_UNITY_BUILD`, `MUSAIRS_FULL_UNITY_BUILD` and `MUSAIRS_USE_SHARED_MSVC_RT` values and is built with `MUSTARD_USE_FFTW=OFF`; its other options keep their defaults.

### How to run

In the build directory, look for help:
```sh
./MusAirS --help
```

Useful runtime options (provided by Mustard's CLI):

| Option                                             | Meaning                                                                                                                                                                               |
| -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `-v`, `--verbose`                                  | raise verbosity (-2 quiet ... 2 verbose; repeatable, e.g. `-vv`)                                                                                                                      |
| `-q`, `--quiet`                                    | lower verbosity (repeatable; can be mixed with `-v`)                                                                                                                                  |
| `--lite`                                           | do not print the Mustard banner                                                                                                                                                       |
| `--rng <engine>`                                   | random engine, one of `xoshiro256**`, `xoshiro256++`, `xoshiro256+`, `xoshiro512**`, `xoshiro512++`, `xoshiro512+`, `mt1993764`, `mt1993732` and `splitmix64`; default `xoshiro512**` |
| `--seed <int64>`                                   | seed; `0` means a random device, otherwise deterministic (a predefined deterministic seed is used by default)                                                                         |
| `--physics-list <list>`                            | Geant4 reference or registered physics list                                                                                                                                           |
| `--import-dd`, `--export-dd`, `--emport-dd <file>` | detector description import/export/emport before `/run/initialize`                                                                                                                    |
| `--mustard-version`, `--mustard-version-short`     | print the Mustard version                                                                                                                                                             |

One engine serves both CLHEP's global engine and ROOT's `gRandom`. In MPI runs each `/run/beamOn` receives mutually exclusive seeds. Use `--seed` for reproducible production runs.

#### Interactive session

Run interactively:
```sh
./MusAirS
```
or
```sh
./MusAirS -i <macro_for_initialization>
```
Without a macro, a default initialization macro sets up a 1 TeV proton from 100 km with GPS and opens the viewer when visualization is available; issue `/run/beamOn` to start.

#### Batch session

Run in batch, sequentially:
```sh
./MusAirS <run_macro>
```
Parallel computing:
```sh
mpiexec -n <nproc> ./MusAirS <run_macro>
```
In a parallel run each MPI process writes its own output file inside a directory named after the requested file (plus a node subdirectory on a cluster), with a `_p<rank>` suffix (e.g. `MusAirS/MusAirS_p0.root`); merge or reduce the per-rank files afterwards.

### Testing

Configure with tests enabled and run CTest:
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMUSAIRS_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The suite has unit tests for the CRMC policy/service contracts, ion identifiers, and the common physics-list configuration, plus simulation regression tests for the reference and EPOS.LHC-R lists. The unit tests build with or without CRMC; the regression tests adapt to `MUSAIRS_USE_CRMC`. The simulation regression tests require Bash.

## Coordinate convention

### Coordinate system

| **Coordinate** | **Direction** |
| -------------- | ------------- |
| +X             | East          |
| -X             | West          |
| +Y             | North         |
| -Y             | South         |
| +Z             | Sky           |
| -Z             | Ground        |

### Angular Coordinate (in result)

| **Coordinate** | **Expression**                           | **Direction**                                                           |
| -------------- | ---------------------------------------- | ----------------------------------------------------------------------- |
| phi            | $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ | $0$: North, $\frac{\pi}{2}$: East, $\pi$: South, $\frac{3\pi}{2}$: West |
| Zenith         | $-\hat p_z$                              | $1$: Vertical, $0$: Horizon                                             |

$\hat{\boldsymbol{p}}$ is the momentum direction at the end of the track (at the ground surface for the hitting track). Both angles describe the arrival direction, opposite to $\hat{\boldsymbol{p}}$; `Zenith` is the cosine of the arrival zenith angle.

## Choose a physics list

With CRMC support enabled, the default physics list is `EPOS.LHC-R_FTFP_BERT`. It uses EPOS.LHC-R for high-energy hadronic inelastic interactions of nucleons, pions, kaons, and positive nuclei, and caps the reference high-energy string model at the upper transition edge. Projectiles that EPOS.LHC-R does not support, including photons, leptons, hyperons, charmed and bottom hadrons, and anti-nuclei, keep their reference models. Change the list with `--physics-list`, for example:
```sh
MusAirS --physics-list EPOS.LHC-R-noHadResc_FTFP_BERT
```
The registered EPOS.LHC-R lists are `EPOS.LHC-R_` and `EPOS.LHC-R-noHadResc_` followed by one of `FTFP_BERT`, `QGSP_BERT`, `FTFQGSP_BERT`, `FTFP_INCLXX` and `QGSP_INCLXX`. The `noHadResc` variants disable EPOS.LHC-R hadronic rescattering. Any [Geant4 reference physics list](https://geant4-userdoc.web.cern.ch/UsersGuides/PhysicsListGuide/html/reference_PL/index.html) is also accepted. Without CRMC support the default is `FTFP_BERT`. The electromagnetic part is replaced by `EM Opt1`, so electromagnetic suffixes have no effect.

The EPOS.LHC-R/high-energy string transition range defaults to 300-500 GeV. It can be changed with unit-bearing Geant4 commands before `/run/initialize` (PreInit) or in the Idle state. After the model groups are registered, the setters reject values that overlap lower-energy models in a group or reach the upper limit of the replaced high-energy model. A PreInit setting is applied before that registration and can cause affected groups to be skipped:
```text
/MusAirS/Physics/CRMC/EPOSLHCR/TransitionMin 300 GeV
/MusAirS/Physics/CRMC/EPOSLHCR/TransitionMax 500 GeV
```

### Physics configuration

The common physics configuration is part of the MusAirS physics-list mixin, so every MusAirS physics list starts with it; the same configuration is also applied to reference lists selected through `--physics-list`. It is set by the program itself even if the macro says nothing about it.

- The default production cuts are **340 m** for e-, **360 m** for e+, **2.5 km** for gamma and **1 m** for the proton, i.e. 98.8 MeV, 99.8 MeV, 25 MeV and 100 MeV in 1 atm air. The proton cut is the kinetic-energy threshold of the recoiling nucleus in an elastic scatter, and Geant4's linear range-to-energy convention gives 1 m = 100 MeV. The gamma energy threshold is limited by Geant4's range table; a larger range does not lower it. For gamma and e± the same range cuts correspond to lower energies at altitude because the air is thinner; the proton converter is linear and stays at 100 MeV. Restore these values with `/MusAirS/Cut/RestoreDefaultProductionCut`.
- Stable particles with kinetic energy below **100 MeV** are killed at production and after each step; set the threshold with `/MusAirS/Cut/TrackingCut` (`0 MeV` disables it). Primaries are included. Unstable particles (muons, pions) are not cut, so their decays are preserved; the neutron kinetic-energy limit follows this value (see below).
- The reference-list neutron tracking cut of 10 us is replaced by a **10 ms** time limit; its kinetic-energy limit is the same as `/MusAirS/Cut/TrackingCut` (**100 MeV** by default). The default time cut would stop neutrons long before the first interaction of a primary from 100 km, about 280 us. `TrackingCut 0 MeV` disables both kinetic-energy cuts; the 10 ms time limit remains. Changing the tracking cut updates the neutron process in place; no physics table is rebuilt.
- The hadronic and electromagnetic tables are extended to **1 PeV**.
- The gamma to muon pair, positron to muon pair, muon to muon pair and positron to hadrons processes of `G4EmExtraPhysics` are enabled by the MusAirS physics-list configuration. These extra processes can be switched off with Geant4 commands before `/run/initialize`.
- Spin-dependent decay is enabled for muons, and the more complete hadron decay tables and the hadron decay-with-spin extension are registered.

The `/MusAirS/Cut/KillEMShower`, `/MusAirS/Cut/KillNeutrino` and `/MusAirS/Cut/KillChargedPion` switches discard the corresponding particles right after production. `KillEMShower yes` also sets the gamma, e- and e+ cuts to the maximum range cut (the proton cut stays at 1 m) and kills the electromagnetic shower; `no` restores the default 340 m, 360 m and 2.5 km EM cuts (the proton cut is not touched) and prints a warning. The `lite` and `wo_pipm` example macros use `yes`, which is suitable when only muons from pion and kaon decay are of interest; the maximum range cut saturates at 9.55 GeV, so only secondaries above that energy are produced. All remaining particles are transported, and those that reach the ground are recorded.

## Run macro

Example Geant4 macros are in the `scripts/` directory. `scripts/run_GSF_full.mac` is the recommended complete example and uses the GSF 2026 graphs; `scripts/run_AMS_full.mac` uses the AMS-02 histograms; the `full`, `lite` and `wo_pipm` variants of the GSF, AMS-02 and p x^-2.7 spectra are generated by `scripts/make_example_macros.py`, and the `lite` and `wo_pipm` variants use `KillEMShower yes` to raise the electromagnetic range cuts to the maximum and suppress the electromagnetic shower.

For more, refer to the [Geant4 Book For Application Developers](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/index.html). [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) would especially be helpful.

## Geometry and field

Geometry and field parameters are set in [the geometry description file](scripts/MusAirS.yaml), a YAML file. Units are Geant4's (MeV, mm, ns).

You can adjust these parameters by importing the YAML file through macro commands. For example,
```sh
/Mustard/Detector/Description/Import another.yaml
/Mustard/Detector/Description/Emport another.yaml
```
`Emport` exports, imports and then exports again, which is useful for debugging. The same three operations are available as the command-line options `--import-dd`, `--export-dd` and `--emport-dd`, which run before `/run/initialize`.

### Atmosphere modeling

#### States

The atmosphere follows the [International Standard Atmosphere (ISA)](https://en.wikipedia.org/wiki/International_Standard_Atmosphere). MusAirS uses an implementation valid up to 90 km above sea level, which is the default atmosphere top.

#### Components

The air material is `G4_AIR` (dry air) with the pressure, temperature and density of each atmosphere slice.

#### Slicing

Geant4 materials have constant properties, so the atmosphere is split into slices of air at different pressures. `SliceMode` selects slicing by altitude, with equal slice thickness, or by pressure, with equal pressure difference. The atmosphere top, the slice mode and the number of slices are set in the geometry description YAML file.

### Geomagnetic field

MusAirS supports a uniform magnetic field, whose vector is set in the YAML file in the Geant4 unit system (one tesla is $10^{-3}~\mathrm{MeV}\cdot\mathrm{ns}/\mathrm{mm}^2$).

### Elevating the ground

The ground plane is at sea level by default and can be raised in the geometry description YAML file, e.g. to simulate a detector on a plateau. The ground altitude must stay between 0 and the atmosphere top.

## Primary particles

MusAirS has two primary generators. The built-in primary cosmic ray generator is the default and is described first; the Geant4 [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) (GPS) follows.

### Primary cosmic ray generator

The built-in primary cosmic ray generator is the default. `/MusAirS/Generator/SwitchToPCR` selects it if GPS is used.

It accepts any particle of the Geant4 particle table, and takes the kinetic energy spectrum either from a formula, from a histogram in a ROOT file, or from a graph in a ROOT file:

```sh
/MusAirS/PCR/Particle                    proton
/MusAirS/PCR/Energy/Spectrum/Graph       primary_cosmic_ray.root GSF_Proton
/MusAirS/PCR/Energy/Min                  3 GeV
/MusAirS/PCR/Energy/Max                  1 TeV
```

The GSF 2026 model is a continuous spline fit, so it is read as a graph; the AMS-02 set is read as a histogram. The example above is generic; `scripts/run_GSF_full.mac` is the GSF example and `scripts/run_AMS_full.mac` the AMS-02 example.

The primary vertex lies on the atmosphere top, on the line that runs through the ground centre `(0, 0, GroundAltitude)` in the sampled direction. The physical zenith-angle distribution is proportional to $\cos\theta$ over the range accepted by the world volume, with uniform azimuth. This matches an isotropic cosmic-ray flux crossing horizontal ground; the $\cos\theta$ factor comes from the projected ground area, and the finite world acceptance enters the direction weight. The default proposal is $\propto\cos^2\theta$ (`ZenithPower`, $n=2$); the available proposals and their weights are listed in [Direction sampling](#direction-sampling). The initial direction is aimed at the ground centre; a charged primary is then deflected by the geomagnetic field during tracking.

The example file `primary_cosmic_ray.root` is built in the build directory by `scripts/create_primary_cosmic_ray.cxx`:

```sh
root -l -b -q create_primary_cosmic_ray.cxx
```

It reads the numerical input committed in `scripts/data/` and writes two independent sets to the same file: the AMS-02 measurements as six histograms (`AMS_*`), described first, and the GSF 2026 model as five graphs (`GSF_*`), described after the AMS-02 set. The existing paper results use the AMS-02 histograms; the GSF graphs are used by the recommended example `scripts/run_GSF_full.mac` and cover the energy range up to 100 TeV per nucleon.

The AMS-02 set consists of the six histograms below.

| Histogram      | Species                             | Rigidity range                               |
| -------------- | ----------------------------------- | -------------------------------------------- |
| `AMS_Proton`   | protons                             | 1.00-1800 GV                                 |
| `AMS_Helium4`  | ⁴He                                 | 1.92-3000 GV                                 |
| `AMS_Deuteron` | deuterons                           | 1.00-1800 GV (D/p measured 1.92-21.1 GV)     |
| `AMS_Helium3`  | ³He                                 | 1.92-3000 GV (³He/⁴He measured 1.92-21.1 GV) |
| `AMS_Hydrogen` | Z = 1 flux as published (p + D)     | 1.00-1800 GV                                 |
| `AMS_Helium`   | Z = 2 flux as published (⁴He + ³He) | 1.92-3000 GV                                 |

The four primary species used here are listed in order of decreasing flux, followed by the two measured totals that are kept for reference.

The measured fluxes are the seven-year AMS-02 data [Phys. Rept. **894** (2021) 1]. The four species use the measured D/p and ³He/⁴He flux ratios of [Phys. Rev. Lett. **132** (2024) 261001], so `AMS_Proton` + `AMS_Deuteron` and `AMS_Helium4` + `AMS_Helium3` reproduce the published Z = 1 and Z = 2 fluxes bin by bin. The ratios are measured only over 1.92-21.1 GV. Above 21.1 GV the script uses D/p = 0.027, constant above 13 GV, and ³He/⁴He = $0.142\,(R/4.5~\mathrm{GV})^{-0.289}$, so the deuteron and ³He spectra are extrapolated to the 1800 GV proton cap and the 3000 GV ⁴He cap rather than to the range of the measured ratios; the script header documents the construction. `AMS_Hydrogen` and `AMS_Helium` are kept for comparisons with the published tables and should not be combined with the four species spectra, which already add up to them.

The bins are the rigidity bins of the measurement converted to the primary's total kinetic energy in MeV, which for nuclei is the whole-nucleus energy. The content is the flux density per MeV, so a bin integral is the measured flux in that bin and a histogram integral is a flux in m⁻² s⁻¹ sr⁻¹. The histograms carry no bin errors, since the generator samples central values and the published correlations are unavailable; the uncertainties are in the referenced tables. The four species have different masses and slightly different abscissae, so they are combined with weights proportional to their integral fluxes.

The GSF 2026 set is the Global Spline Fit model, not a measurement: `globalsplinefit` 2.1.0 with data set 2026.1 [arXiv:2609.32649], evaluated with its default solar modulation, the Solar Cycle 24 average (December 2008 to December 2019). The four species graphs are `GSF_Proton`, `GSF_Deuteron`, `GSF_Helium4` and `GSF_Helium3`; `GSF_Helium` is the total helium flux of the fit and is kept for reference. The graphs store the model's central values; the generator samples central values, so no uncertainty graphs are tabulated. Since GSF is a continuous B-spline, the graphs are sampled with 1000 points per decade of kinetic energy per nucleon from 1 GeV/n to 100 TeV/n; the abscissa is the total kinetic energy of the nucleus and the five graphs have independent grids, with ranges 1 GeV-100 TeV for protons, 2 GeV-200 TeV for deuterons, 4.003 GeV-400.3 TeV for the total helium, 4 GeV-400 TeV for ⁴He and 3 GeV-300 TeV for ³He. The total helium keeps the package's convention: `nuclei.dat` stores the GSF He group as the single A = 4.003 species, with the kinematic mass 4.003 times the nucleon mass, while the ⁴He and ³He files use the physical A = 4 and 3. This 4.003 convention affects only the reference `GSF_Helium` graph; the ⁴He and ³He graphs sampled by the run macros are generated directly from the model's He flux with A = 4 and 3. The deuteron spectrum is the model's own, with D/p = 0.0269 at R = 21.1 GV, 0.0378 at R = 1.8 TV and 0.0514 at R = 100 TV (these are rigidities); the AMS-02 constant D/p = 0.027 is not imposed. GSF has no ³He spectrum: its He group is the total helium flux, which is split with the same measured and extrapolated ³He/⁴He ratio as the AMS-02 set, applied in rigidity. The split applies the measured ³He/⁴He ratio as a piecewise-constant function of rigidity, so the ³He graph steps at the AMS-02 rigidity bin edges (by up to a few percent) and by at most 0.6 % at 21.1 GV, where the measured ratio is replaced by its fit. GSF treats the deuteron as a sub-leading species of the hydrogen group: the fit constrains the D spectrum through a D/p ratio law, and the lowest kinetic-energy points of `GSF_Deuteron` are a model extrapolation of that law. The model D/p there is slightly above the measured values (0.0231-0.0238 at R ≈ 3.4-4.0 GV versus 0.0224/0.0232, and 0.02004 versus 0.01939 in the lowest measured bin); the example macro starts at 11.56 GeV and does not sample this region.

The GSF graphs are generated from the GSF 2026 model with

```sh
pip install globalsplinefit==2.1.0
python3 scripts/make_gsf_spectrum_table.py
```

run from the repository root. The script writes the five GSF files `scripts/data/gsf_{p,d,he,he4,he3}.csv` and documents the model, the sampling, the species definitions and the ³He prescription in its docstring. Neither `create_primary_cosmic_ray.cxx` nor the simulation needs Python or the package at build or run time.

#### Spectra data files

The numerical input of `create_primary_cosmic_ray.cxx` is committed under `scripts/data/` and copied to `build/data/` by CMake. Every file has one header row with the column names, then numeric rows only: there are no comment lines.

| File                    | Columns                         | Content                                     |
| ----------------------- | ------------------------------- | ------------------------------------------- |
| `ams_z1_flux.csv`       | `R_min_GV,R_max_GV,flux_per_GV` | AMS-02 Z = 1 flux, 72 bins, 1.00-1800 GV    |
| `ams_z2_flux.csv`       | `R_min_GV,R_max_GV,flux_per_GV` | AMS-02 Z = 2 flux, 68 bins, 1.92-3000 GV    |
| `ams_dp_ratio.csv`      | `R_min_GV,R_max_GV,ratio`       | AMS-02 D/p ratio, 26 bins, 1.92-21.1 GV     |
| `ams_he3_he4_ratio.csv` | `R_min_GV,R_max_GV,ratio`       | AMS-02 ³He/⁴He ratio, 26 bins, 1.92-21.1 GV |
| `gsf_p.csv`             | `E_k_GeV,dPhi_dE_k`             | GSF 2026 protons, 5001 points               |
| `gsf_d.csv`             | `E_k_GeV,dPhi_dE_k`             | GSF 2026 deuterons, 5001 points             |
| `gsf_he.csv`            | `E_k_GeV,dPhi_dE_k`             | GSF 2026 total helium, 5001 points          |
| `gsf_he4.csv`           | `E_k_GeV,dPhi_dE_k`             | GSF 2026 ⁴He, 5001 points                   |
| `gsf_he3.csv`           | `E_k_GeV,dPhi_dE_k`             | GSF 2026 ³He, 5001 points                   |

The AMS-02 fluxes are in m⁻² s⁻¹ sr⁻¹ GV⁻¹ and the ratios are dimensionless. In the GSF files the two columns are the total kinetic energy per nucleus in GeV and the flux density in m⁻² s⁻¹ sr⁻¹ GeV⁻¹; each file has 5001 rows ordered by increasing kinetic energy on its own grid, sampled with 1000 points per decade in kinetic energy per nucleon. The AMS-02 values are the published tables transcribed with the shortest decimal representation that round-trips to the same double.

`scripts/run_AMS_lite.mac` (and its `full` and `wo_pipm` variants) runs the four AMS-02 species as four Geant4 runs in one session, writing `G4Run0` protons, `G4Run1` ⁴He, `G4Run2` deuterons and `G4Run3` ³He. `scripts/run_GSF_full.mac` does the same with the four GSF graphs. The minimum kinetic energies correspond to the same 13.3 GV vertical geomagnetic cutoff at Zhaoqing, $E_{k,\min}=\sqrt{(ZR_c)^2+M^2}-M$, i.e. 12.40 GeV for protons, 23.13 GeV for ⁴He, 11.56 GeV for deuterons and 23.94 GeV for ³He. The particle, spectrum and minimum energy can be changed between `beamOn` commands, so a composition follows by weighting the runs afterwards.

The spectrum is sampled with one of five modes, selected by

```sh
/MusAirS/PCR/Energy/Sampling/Mode  EnergyFlux
```

With $f(E)$ the physical spectrum and $g(E)$ the proposal distribution, the energy weight is $w_E(E)=f(E)/g(E)$. Direction sampling adds a weight $w_\Omega(\Omega)$, so the stored event weight is $w_E(E)\,w_\Omega(\Omega)$; in the default `ZenithPower` direction mode ($n=2$) $w_\Omega(\Omega)=\frac{2}{3}(1-u_{\min}^3)\cos^{-1}\theta$. The weights are stored so that every distribution can be reweighted afterwards.

| Mode         | $g(E)$                               | $w_E(E)$                                 | Use                                                       |
| ------------ | ------------------------------------ | ---------------------------------------- | --------------------------------------------------------- |
| `Direct`     | $f(E)/I_f$                           | $I_f$                                    | reference, best for the lowest decade, cheapest per event |
| `EnergyFlux` | $E f(E)/I_{Ef}$                      | $I_{Ef}/E$                               | default for production, equal expected signal per event   |
| `LogUniform` | $1/[E\ln(E_{\max}/E_{\min})]$        | $f(E)E\ln(E_{\max}/E_{\min})$            | equal statistics per decade of energy                     |
| `Uniform`    | $1/(E_{\max}-E_{\min})$              | $f(E)(E_{\max}-E_{\min})$                | exploring a wide range quickly                            |
| `Custom`     | $g_{\text{user}}(E)/I_{\text{user}}$ | $f(E)I_{\text{user}}/g_{\text{user}}(E)$ | shaping the sample toward the observable of interest      |

`EnergyFlux` samples the differential energy flux $E f(E)$, with $I_{Ef}=\int E f(E)\,\mathrm{d}E$ over the sampled range. Its weight is $w_E=I_{Ef}/E$. A shower's mean ground signal — call it $N(E)$ — grows roughly linearly with energy, so this weight gives every event the same expected signal; the effective sample size per event is maximal, up to shower fluctuations. This is the importance-sampling optimum $g\propto fN$ for a total-signal measurement. Because a high-energy shower also costs more to simulate, the CPU-optimal distribution is steeper, close to $f\sqrt E$; `EnergyFlux` is still far more efficient than `LogUniform`, whose weight spans $E^{1-\gamma}$ over the range.

The five modes use normalized proposal distributions, so their weights are importance ratios. In `Direct`, $w_E(E)$ is the spectrum integral $I_f=\int f(E)\,\mathrm{d}E$ over the sampled range; the other modes include the corresponding integral through $f(E)/g(E)$. Formula and graph normalization use a log-spaced energy grid. For a histogram, `Direct`, `Uniform`, `LogUniform` and `Custom` sum bin content times the overlap with the sampled range, while `EnergyFlux` uses the exact energy-weighted first moment $\sum_i c_i(b_i^2-a_i^2)/2$.

For `Custom`, $I_{\text{user}}=\int g_{\text{user}}(E)\,\mathrm{d}E$ and $w_E(E)=f(E)I_{\text{user}}/g_{\text{user}}(E)$; the custom proposal spectrum must have a finite positive integral and positive values over the sampled range. Custom energy histograms and graphs are densities in $E$, so counts must be divided by the bin width and the spectrum must cover the sampling range. Partial bins at a range edge are treated as densities over the truncated width, with the same interval used for sampling and normalization.

`Direct`, `EnergyFlux` and `Custom` use ROOT's cached CDF, while `Uniform` and `LogUniform` sample analytically. The stored weight $w_E(E)$ is an energy-integrated flux that already includes the absolute normalization, so combining runs needs exposure or composition weights; $w_\Omega(\Omega)$ is dimensionless.

#### Direction sampling

The zenith angle is sampled over $\cos\theta \in [\cos\theta_{\max}, 1]$, where $\theta_{\max}$ follows from the world height and width (an inscribed cylinder, conservative for the box corners), and the azimuth is uniform. The mode is selected by

```sh
/MusAirS/PCR/Direction/Sampling/Mode  ZenithPower
```

The `ZenithPower` exponent, the `Custom` proposal distribution, and its sampling resolution are set by

```sh
/MusAirS/PCR/Direction/Sampling/Power             2
/MusAirS/PCR/Direction/Sampling/Custom/Formula    x^2
/MusAirS/PCR/Direction/Sampling/Custom/Histogram  direction.root h
/MusAirS/PCR/Direction/Sampling/Custom/Graph      direction.root g
/MusAirS/PCR/Direction/Sampling/Custom/NPoint     10000
```

Let $f(\Omega)=\cos\theta/\pi$ be the physical angular distribution over the full downward hemisphere and $g(\Omega)$ the proposal distribution; let $u_{\min}=\cos\theta_{\max}$. The world accepts the fraction $1-u_{\min}^2$ of $f(\Omega)$, and the direction weight includes that acceptance. The modes sample $g(\Omega)$ and assign

| Mode          | $g(\Omega)$                           | $w_\Omega(\Omega)$                                                        |
| ------------- | ------------------------------------- | ------------------------------------------------------------------------- |
| `Direct`      | $\propto \cos\theta$                  | $1-u_{\min}^2$                                                            |
| `ZenithPower` | $\propto \cos^n\theta$                | $\frac{2}{n+1}(1-u_{\min}^{n+1})\cos^{1-n}\theta$                         |
| `Custom`      | $\propto g_{\text{user}}(\cos\theta)$ | $\frac{2\cos\theta\,I_{\text{user},\Omega}}{g_{\text{user}}(\cos\theta)}$ |

Here $g_{\text{user}}(\cos\theta)$ is the user-supplied distribution, and for `Custom` $I_{\text{user},\Omega}=\int_{u_{\min}}^{1} g_{\text{user}}(u)\,\mathrm{d}u$. The `ZenithPower` exponent must be finite and non-negative; the default is $n=2$, so the `Power` command can be omitted for that value. $n=1$ reproduces `Direct`, and $n=0$ gives a uniform distribution in $\cos\theta$ (uniform solid angle). The physical $f(\Omega)$ is normalized over the full downward hemisphere; each mode's weight has expectation $1-u_{\min}^2$ over the accepted cone, and $g_{\text{user}}(\cos\theta)$ must have a finite positive integral and positive values over the sampled range.

For `Custom`, $g_{\text{user}}(\cos\theta)$ is given by a formula in $x=\cos\theta$, or by a histogram or graph over $[\cos\theta_{\max},1]$. ROOT's cached CDF samples it on `NPoint` points (default 10000, allowed 10-1000000), built on first use and invalidated by `SetRange` or `SetNpx`. The generator rebuilds it only when the spectrum, `NPoint` or geometry changes, so the per-event cost is unaffected. Formula and graph normalization use a fixed 1,000,000-point grid; `NPoint` controls only the CDF resolution. Histogram normalization is exact and independent of `NPoint`. Increase `NPoint` if the spectrum has features narrower than the CDF grid. Direction custom histograms and graphs are densities in $x=\cos\theta$.

#### Units

The unit system is the Geant4 one (MeV, mm, ns). Spectrum formulas take the kinetic energy in MeV, so a formula with an explicit energy scale must use MeV; a 10 TeV cutoff is `exp(-x/1e7)`. Scale-free power laws such as `x^-2.7` are unaffected. The same applies to `/MusAirS/PCR/Energy/Sampling/Custom/Formula` and to spectra from a histogram or graph, whose abscissa is the kinetic energy in MeV. The `/MusAirS/PCR/Energy/Min` and `/MusAirS/PCR/Energy/Max` commands take a value with a unit. For a histogram or a graph spectrum, a value outside the axis range is clamped into that range with a warning; for a formula spectrum the intrinsic range is [0, `DBL_MAX`], so a value outside the formula's nominal range is not clamped. A minimum not below the current maximum (or a maximum not above the current minimum) is an error, and the minimum kinetic energy must be positive. Direction custom distributions use $x = \cos\theta$.

### General Particle Source (GPS)

The Geant4 [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) (GPS) is selected with

```sh
/MusAirS/Generator/SwitchToGPSX
```

For example, the following macro lines generate protons from 100 km above sea level with a downward cosine-law angular distribution and an $E^{-2.7}$ kinetic energy spectrum from 3 GeV to 10 TeV:
```sh
/gps/particle         proton
/gps/position         0 0 100 km
/gps/ang/type         cos
/gps/ene/type         Pow
/gps/ene/alpha        -2.7
/gps/ene/min          3 GeV
/gps/ene/max          10 TeV
```
Detailed usage is in the [Geant4 General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) documentation.

## Save primary vertex data

Primary vertices are not recorded by default. Enable them with
```sh
/MusAirS/Analysis/SavePrimaryVertexData yes
```
The saved vertices are useful for debugging.

## Who ordered neutrino?

Neutrinos are killed at production by default, since modelling their interactions would require a complete model of the Earth. To track them, and record their ground hits, use
```sh
/MusAirS/Cut/KillNeutrino no
```
Note that the default `/MusAirS/Cut/TrackingCut 100 MeV` also discards neutrinos below 100 MeV; set it to `0 MeV` to transport them.

## Interpret the result

Each Geant4 run writes its collections to the output file, prefixed with `G4Run<id>-`. The output file is set with `/Mustard/Analysis/FilePath <file>` before `/run/beamOn`; without it the file is named `MusAirS_untitled`.

| Collection                                                                           | Content                                                                                            |
| ------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------- |
| `G4Run<id>-PrimaryVertex` (enabled by `/MusAirS/Analysis/SavePrimaryVertexData yes`) | one entry per primary particle, with fields `EvtID`, `PDGID`, `t0`, `x0`, `Ek0`, `p0` and `Weight` |
| `G4Run<id>-ReactionChain(<PDG ID>)`                                                  | the hitting track of that PDG ID and its complete parent chain up to the primary                   |

`ReactionChain` collections exist only for PDG IDs that hit the ground at least once in a run, and they store the ancestry of the ground hits. A hitting track has `KillProc == "<0|"`; a primary has `ParTrkID == -1` and `CreatProc == "|0>"`; `ParPDGID` is the parent's PDG ID (0 for a primary). Particles and antiparticles (e.g. PDG IDs 13 and -13) appear in separate collections. Entries are sorted by `TrkID` within an event, so parents precede their children; events follow beam-on order, so group by `EvtID`.

The fields of a track entry use the Geant4 unit system (energy and momentum in MeV, time in ns, length in mm).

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
| `Weight`                | track weight (the Geant4 event weight propagated to every track), for reweighting              |

For the hitting track the end-of-track values are taken at the ground surface; for ancestors, at the end of tracking.

`Sigma0` and `Sigma` are defined for every entry and hold the spin direction recorded by Geant4. They are zero for a spinless particle and for a spinful particle that enters tracking without a polarization, such as a photon or a hadron that was not produced in a spin-dependent decay. A non-zero polarization set by the producing process, for example the muon from a spin-dependent meson decay or the photon from positron annihilation, is kept, and a charged particle carries its spin through the geomagnetic field while it is tracked.

A track terminated by a discrete absorption process (pair production, photoelectric effect, inelastic hadronic interaction, annihilation) or by an at-rest process has its final energy and momentum set to zero by Geant4. Such tracks remain in the output as ancestors of a ground hit. Their `Zenith` and `phi` come from the momentum direction, which Geant4 keeps in these cases; if a process resets it to zero, the direction at the start of the last step is used. Both columns are therefore defined for every entry; for a track at rest they give the direction of its last motion.

By default the collections are ROOT `RNTuple`s. `ROOT::RDataFrame` reads a collection by its name, e.g. the kinetic energy of the muons that reached the ground in the first run:

```c++
ROOT::RDataFrame df{"G4Run0-ReactionChain(13)", "MusAirS.root"};
auto muonKineticEnergy = df.Filter("PDGID == 13 && KillProc == \"<0|\"").Take<float>("Ek");
```

To write ROOT `TTree`s, set `MUSTARD_DATA_WRITER_DEFAULT_TARGET=TTree` in the environment before `/run/beamOn`; the collection names are preserved, so the same `RDataFrame` code applies. The `TTree` interface is available as usual:

```c++
TFile file("MusAirS.root");
auto* tree{file.Get<TTree>("G4Run0-ReactionChain(13)")};
tree->Draw("Ek", "PDGID == 13 && KillProc == \"<0|\"");
```

When running in parallel, every MPI process writes its own file (see [Batch session](#batch-session)); merge or read the per-rank files together afterwards, e.g. `hadd` when writing `TTree`s.

## Bug tracking

Open an issue if you found any defects or bugs.

## Contributing

Open a pull request whenever you want.
