# MusAirS

[![GitHub License](https://img.shields.io/github/license/zhao-shihan/MusAirS)](COPYING)
![GitHub Created At](https://img.shields.io/github/created-at/zhao-shihan/MusAirS)
![GitHub top language](https://img.shields.io/github/languages/top/zhao-shihan/MusAirS?color=f34b7d)
![GitHub repo size](https://img.shields.io/github/repo-size/zhao-shihan/MusAirS)
[![Build and test (AMD64 GNU/Linux)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml/badge.svg)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml)

MusAirS is a Geant4-based cosmic-ray air shower simulation tool.

![MusAirS](docs/picture/proton_shower_100TeV.png "An 100 TeV proton shower.")

## Requirements

MusAirS requires [Mustard](https://github.com/zhao-shihan/Mustard) 0.26.1229 and its [dependencies](https://github.com/zhao-shihan/Mustard?tab=readme-ov-file#required-dependencies):

- ROOT ≥ 6.36.00, with the `Core Imt MathCore Hist Tree ROOTDataFrame ROOTNTuple RIO` components;
- Geant4 ≥ 11.2.0, with the `ui_all gdml vis_all` components;
- MPI ≥ 4.1;
- CMake ≥ 3.27, Ninja (or GNU Make), and GCC ≥ 13, Clang ≥ 19, IntelLLVM ≥ 2025 or MSVC ≥ 19.50.

CPM downloads and builds Mustard automatically; if a suitable installed copy is found, it is used directly.

An optional dependency is CRMC; see next.

### CRMC hadronic models

On Linux, MusAirS can use CRMC for hadronic models. CRMC is enabled by default and provides two models: EPOS.LHC-R and QGSJET-III. CPM downloads and builds CRMC automatically; a compatible installed CRMC is used directly. Building CRMC from source needs `xz-utils` (`unlzma`) and a Fortran compiler; an installed shared CRMC needs neither. Pass `-DMUSAIRS_USE_CRMC=OFF` to build without CRMC.

If an interrupted CRMC source cache leaves a broken directory under `.cache/cpm/crmc/`, remove it and configure again.

Runtime data, including `crmc.param` and the cross-section tables, lives in `build/data/crmc/` in the build tree and in `share/MusAirS/data/crmc/` after installation.

## Build

From the source directory:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Common options:

| Option | Default | Meaning |
| --- | --- | --- |
| `MUSAIRS_USE_CRMC` | `ON` | Use CRMC as the optional hadronic-physics backend (Linux only). |
| `MUSAIRS_BUILD_TESTING` | `OFF` | Build the test suite. |
| `MUSAIRS_CRMC_STRICT_ENERGY_CHECK` | `OFF` | Enable extra CRMC final-state energy diagnostics (debug option). |
| `MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R` | `ON` | Suppress Geant4's `had012` warning when the selected physics list contains EPOS.LHC-R. |
| `MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002` | `ON` | Suppress Geant4's noisy `HAD_QGSPARTICIPANTS_002` negative-mass warning. |
| `MUSAIRS_WERROR` | `OFF` | Treat compiler warnings as errors. |

Other options are defined in `CMakeLists.txt`.

## Running

With CRMC enabled, source the environment script for your model before running MusAirS or the table generator:

```sh
source build/musairs-env-epos-lhc-r.sh                  # EPOS.LHC-R, build tree
source build/musairs-env-qgsjet-iii.sh                  # QGSJET-III, build tree
source <prefix>/share/MusAirS/musairs-env-epos-lhc-r.sh # EPOS.LHC-R, installed tree
source <prefix>/share/MusAirS/musairs-env-qgsjet-iii.sh # QGSJET-III, installed tree
```

The script tells MusAirS where to find that model's `crmc.param` and cross-section table. Use the physics list and the environment script for the same model. The default physics list is `EPOS.LHC-R_FTFP_BERT` when CRMC is enabled and `FTFP_BERT` otherwise.

CRMC prints its startup and event messages to standard output. MusAirS suppresses this output by default while keeping MusAirS output. Set `MUSAIRS_CRMC_VERBOSE=1` in the environment to show CRMC output. Any other value, or leaving the variable unset, keeps it silent. If CRMC fails to start, set `MUSAIRS_CRMC_VERBOSE=1` to see its messages.

MusAirS suppresses Geant4's noisy `HAD_QGSPARTICIPANTS_002` warning by default. The QGS model emits it when finite-precision arithmetic makes the squared mass of a near-zero-mass projectile slightly negative; it is commonly seen for gamma-nuclear events. Geant4 clamps the value to zero and continues, but the warning is frequent and uninformative. Configure with `-DMUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002=OFF` to show it.

MusAirS also suppresses Geant4's `had012` warning by default when the selected physics list contains EPOS.LHC-R, including its noHS variants. EPOS.LHC-R can return hadronic final states whose total energy exceeds the initial energy; Geant4's hadronic process detects this, reports `had012`, and re-samples the interaction. The warning limit changes only how many such messages are printed; it does not disable Geant4's energy-balance check or re-sampling. Configure with `-DMUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R=OFF` to show it. This suppression is not applied to QGSJET-III or other physics lists.

`crmc.param` contains absolute paths. If you move a build or installation tree, rerun CMake and reinstall.

From the build directory, get command-line help with:

```sh
./MusAirS --help
```

Common options include `--physics-list <list>`, `--rng <engine>`, `--seed <int64>`, `-v` and `-q`. Geant4, ROOT, the PCR generator and CRMC share one random engine. `--rng` selects the engine, and `--seed` sets its seed. A seed of 0 selects a random seed. If `--seed` is omitted, MusAirS uses a predefined deterministic seed. In MPI runs, each rank receives a distinct stream.

### Interactive session

Run MusAirS without a macro:

```sh
./MusAirS
```

Or run it with an initialization macro:

```sh
./MusAirS -i <macro_for_initialization>
```

Without a macro, MusAirS runs a built-in startup macro. The macro loads the default geometry, switches to GPS and places a 1 TeV proton at 100 km. When MusAirS is built with Geant4 visualization, the macro opens the viewer. Type `/run/beamOn` to start the run.

The built-in primary generator object is the PCR generator; the startup macro switches to GPS. See [Primary particles](#primary-particles) for both generators.

### Batch session

Run sequentially:

```sh
./MusAirS <run_macro>
```

Run in parallel:

```sh
mpiexec -n <nproc> ./MusAirS <run_macro>
```

Each MPI process writes its own output file, for example `MusAirS/MusAirS_p0.root`. Merge or reduce the per-rank files after the run.

## Testing

Configure with tests enabled, build, and run CTest:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMUSAIRS_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The tests cover physics-list configuration, CRMC cross-section services, dynamic ion and inelastic data sets, cross-section table I/O and validation, and simulation regression cases.

## Coordinates

### Coordinate system

| Coordinate | Direction |
| --- | --- |
| +X | East |
| -X | West |
| +Y | North |
| -Y | South |
| +Z | Sky |
| -Z | Ground |

### Angular coordinates in results

| Coordinate | Expression | Direction |
| --- | --- | --- |
| `phi` | $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ | $0$ = North, $\pi/2$ = East, $\pi$ = South, $3\pi/2$ = West |
| `Zenith` | $-\hat p_z$ | $1$ = vertical, $0$ = horizon |

`Zenith` is the cosine of the arrival zenith angle. `phi` is the arrival-from azimuth, opposite to the momentum azimuth (a momentum pointing North has `phi = pi`).

## Physics lists

When CRMC is enabled, the default physics list is `EPOS.LHC-R_FTFP_BERT`. Otherwise the default is `FTFP_BERT`.

MusAirS uses EPOS.LHC-R or QGSJET-III for the high-energy inelastic final states of protons, neutrons, anti-protons, anti-neutrons, π±, K±, K0L, K0S and positive nuclei. EPOS.LHC-R supports nuclei up to A = 210; QGSJET-III supports nuclei up to A = 208. Other hadrons, anti-nuclei and ions above the selected model's A limit are not handled by CRMC.

These A values are hard limits of the model arrays. Heavier ions are not handled by CRMC and use the Geant4 final state and cross section. QGSJET-III also omits the target nuclear remnant (its energy is deposited locally at the interaction point) and omits heavy-ion final-state interactions.

Registered CRMC model lists:

- `EPOS.LHC-R_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`;
- `EPOS.LHC-R-noHS_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`;
- `QGSJET-III_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`.

The `noHS` lists use the EPOS.LHC-R variant without hadronic rescattering. Any Geant4 physics list is also accepted; MusAirS replaces its electromagnetic constructor with `EM Opt1`.

### Transition range

Each CRMC model uses a transition range, which is 100–300 GeV/n by default. Set it before `/run/initialize`:

```text
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMin 100 GeV
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMax 300 GeV
/MusAirS/Physics/CRMC/QGSJET-III/TransitionMin 100 GeV
/MusAirS/Physics/CRMC/QGSJET-III/TransitionMax 300 GeV
```

Below 50 GeV/n, MusAirS uses Geant4 models. Between the two transition edges, the Geant4 and CRMC cross sections are blended. The final state is also mixed: MusAirS selects the CRMC model with probability

$$
\frac{E-\text{transitionMin}}{\text{transitionMax}-\text{transitionMin}}
$$

and the Geant4 high-energy model otherwise. Above the transition range, it uses the CRMC final-state model.

The lower edge must be at least 50 GeV/n and above the lower-energy Geant4 model limit. The upper edge must be above the lower edge, below the replaced Geant4 model limit and below 1 PeV/n.

For the supported hadrons (protons, neutrons, anti-protons, anti-neutrons, π±, K±, K0L and K0S) and D, T, ³He and ⁴He, MusAirS uses the pre-generated full CRMC inelastic cross-section table above the transition range. Other positive nuclei up to the model's A limit use the fast CRMC parameterized cross section (`crmc_inelastic_xs`). CRMC's fast parameterization is nominally tabulated up to A = 128 for EPOS.LHC-R and A = 64 for QGSJET-III; MusAirS uses it up to the model's hard A limit for the remaining positive nuclei.

MusAirS uses CRMC's cross-section mode `isigma = 0` for the fast inelastic value and sets it explicitly in `crmc.param`. Do not change it to `isigma 2`: that makes CRMC calculate full nuclear cross sections and replaces the fast value used by the ion data set.

The current CRMC configuration and cross-section tables stop at 1 PeV/n. Keep primary cosmic-ray energies slightly below 1 PeV per nucleon (slightly below 1 PeV total for protons). The same limit applies to PCR and GPS primaries.

### Physics configuration and cuts

Every physics list uses the same MusAirS physics configuration.

- Production cuts default to 340 m for e-, 360 m for e+, 2.5 km for gamma and 1 m for protons. In the lowest atmosphere slice, near sea level, these correspond to kinetic-energy cuts of about 99 MeV, 100 MeV, 25 MeV and 100 MeV, respectively, so the cuts keep the effective threshold near sea level at or just below the 100 MeV tracking cut. The gamma threshold is lower because 2.5 km is already at the top of Geant4's gamma range table: any larger gamma range cut returns 9.55 GeV, far above 100 MeV. At altitude, the same range cuts give lower e± and gamma energies because the air is thinner. Restore them with `/MusAirS/Cut/RestoreDefaultProductionCut`.
- Stable particles below 100 MeV kinetic energy are killed at production and during tracking. Primaries are included; muons and pions are tracked normally. Set the threshold with `/MusAirS/Cut/TrackingCut`; `0 MeV` disables the cut.
- Neutrons have a 10 ms tracking time limit and the same kinetic-energy limit as `/MusAirS/Cut/TrackingCut`. Setting `TrackingCut 0 MeV` disables the kinetic-energy cut but keeps the 10 ms limit.
- Hadronic and electromagnetic tables are extended to 1 PeV. `G4EmExtraPhysics` enables gamma-to-muon-pair, positron-to-muon-pair, muon-to-muon-pair and positron-to-hadrons processes. You can switch them off with Geant4 commands before `/run/initialize`.
- Spin-dependent muon decay, the hadron decay tables and the hadron decay-with-spin extension are registered.
- `/MusAirS/Cut/KillEMShower` and `/MusAirS/Cut/KillNeutrino` discard the corresponding particles right after production. `KillEMShower yes` sets the gamma, e- and e+ range cuts to the maximum range cut and kills electromagnetic showers. `no` restores the default cuts (340 m, 360 m and 2.5 km) and prints a warning. The `lite` example macros set `KillEMShower yes`.

## Cross-section tables and generator

MusAirS stores the EPOS.LHC-R and QGSJET-III inelastic cross-section tables in `data/crmc/`; the build copies them to `build/data/crmc/`, and installation puts them under `share/MusAirS/data/crmc/`. To generate or update them:

```sh
source build/musairs-env-epos-lhc-r.sh
mpiexec -n <nproc> ./build/MusAirSGenCRMCXSTable \
    --model EPOS.LHC-R --output data/crmc/epos-lhc-r-inelastic-xs.csv
source build/musairs-env-qgsjet-iii.sh
mpiexec -n <nproc> ./build/MusAirSGenCRMCXSTable \
    --model QGSJET-III --output data/crmc/qgsjet-iii-inelastic-xs.csv
```

`--model` and `--output` are required. `--points`, `--energy-min` and `--energy-max` default to the selected model's settings (431 points over 50 GeV/n to 1 PeV/n for both models). EPOS.LHC-R table generation is much faster than QGSJET-III generation.

The generator always recomputes every table entry and replaces the file at `--output`; it does not read or reuse an existing table. Each point is seeded from its global task index, so a full run does not depend on the number of MPI processes.

The environment scripts read the runtime copies in `build/data/crmc/` (or the installed tree), so rebuild or reinstall after regenerating. The tables store canonical PDG IDs for projectiles and targets. They also record `crmc_version` and the MusAirS CRMC `crmc_patch_version`. Tables written by earlier MusAirS versions used a different column layout and `z:a` target notation; they are incompatible and must be regenerated with the current generator.

## Example macros

Example Geant4 macros are in `scripts/`. `run-AMS-full.mac` and `run-GSF-full.mac` use the AMS-02 and GSF spectra; their `lite` variants add `KillEMShower yes`. `make-example-macros.py` generates the AMS, GSF and p full/lite sets; the other macros are handwritten.

## Geometry and field

Geometry and field are configured in [scripts/MusAirS.yaml](scripts/MusAirS.yaml); lengths are in mm, and the file is not read automatically (built-in defaults match it). To use a modified file, import it with `/Mustard/Detector/Description/Import another.yaml`, or pass `--import-dd`, `--export-dd` or `--emport-dd` before `/run/initialize`.

By default, the atmosphere follows the International Standard Atmosphere up to 90 km and is built from `G4_AIR` slices. `SliceMode` selects equal-altitude or equal-pressure slicing. The ground (`EarthMaterial`) and world (`WorldMaterial`) also use `G4_AIR`; the ground uses solid density and fills the World below the ground altitude, and the world uses the universe mean density. A uniform magnetic field is set by a vector in `MusAirS.yaml`; these are raw Geant4 internal field values, not tesla (the default corresponds to (-1.762 µT, 37.6382 µT, -26.1202 µT)). The ground altitude must be below the atmosphere top.

## Primary particles

MusAirS provides two primary generators: the built-in primary cosmic ray (PCR) generator and the Geant4 [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) (GPS). The PCR generator is the default generator object and is used by the example batch macros. The built-in startup macro switches to GPS. You can switch explicitly at any time before a run with `/MusAirS/Generator/SwitchToPCR` or `/MusAirS/Generator/SwitchToGPSX`.

### Primary cosmic ray generator

`/MusAirS/Generator/SwitchToPCR` selects the PCR generator after GPS has been used. The PCR generator accepts any Geant4 particle and reads its spectrum from a formula, histogram or graph.

```sh
/MusAirS/PCR/Particle                    proton
/MusAirS/PCR/Energy/Spectrum/Graph       primary-cosmic-ray.root GSF_Proton
/MusAirS/PCR/Energy/Min                  3 GeV
/MusAirS/PCR/Energy/Max                  1 TeV
```

You can change the particle, spectrum and energy range between runs. The default is a proton with the spectrum $E^{-2.7}$ from 3 GeV to 10 TeV, with `EnergyFlux` energy sampling and `Direct` direction sampling.

The CRMC configuration and tables stop at 1 PeV/n, so the primary kinetic energy must stay slightly below 1 PeV per nucleon (slightly below 1 PeV total for protons). This limit applies to `/MusAirS/PCR/Energy/Max` and to GPS energies.

The build generates `primary-cosmic-ray.root` and installs it under `share/MusAirS/`. It contains AMS-02 histograms and GSF 2026 graphs.

- AMS-02 provides `AMS_Proton`, `AMS_Helium4`, `AMS_Deuteron`, `AMS_Helium3`, plus the totals `AMS_Hydrogen` and `AMS_Helium` (Phys. Rept. **894** (2021) 1; ratios from Phys. Rev. Lett. **132** (2024) 261001).
- GSF provides `GSF_Proton`, `GSF_Deuteron`, `GSF_Helium4`, `GSF_Helium3` and `GSF_Helium` (GSF 2026, arXiv:2609.32649; `globalsplinefit` 2.1.0, data set 2026.1).

Primary vertices are placed on top of the atmosphere, along the arrival direction from the ground center `(0, 0, GroundAltitude)` (opposite to the momentum direction). For an isotropic cosmic-ray flux, primaries aimed at the ground center follow a zenith distribution proportional to $\cos\theta$ over the sampled acceptance; the azimuth is uniform. `Direct` is the default direction proposal and samples this distribution directly. See [Direction sampling](#direction-sampling) for the proposals and weights. Charged primaries are deflected by the geomagnetic field during tracking.

#### Energy sampling

The default mode is `EnergyFlux`. Select the mode with:

```sh
/MusAirS/PCR/Energy/Sampling/Mode  EnergyFlux
```

Let $f(E)$ be the energy spectrum and $g(E)$ the proposal density. MusAirS draws an energy from $g(E)$ and stores the importance weight $w_E(E)=f(E)/g(E)$. Direction sampling adds $w_\Omega(\Omega)$, so the total stored weight is $w_E(E)w_\Omega(\Omega)$.

| Mode | $g(E)$ | $w_E(E)$ | Notes |
| --- | --- | --- | --- |
| `Direct` | $f(E)/I_f$ | $I_f$ | Samples the spectrum directly. |
| `EnergyFlux` | $E f(E)/I_{Ef}$ | $I_{Ef}/E$ | Samples the differential energy flux. Every event has the same expected ground signal if that signal scales with energy. |
| `LogUniform` | $1/[E\ln(E_{\max}/E_{\min})]$ | $f(E)E\ln(E_{\max}/E_{\min})$ | Gives equal numbers of events per decade of energy. |
| `Uniform` | $1/(E_{\max}-E_{\min})$ | $f(E)(E_{\max}-E_{\min})$ | Uniform in kinetic energy. |
| `Custom` | $g_{\text{user}}(E)/I_{\text{user}}$ | $f(E)I_{\text{user}}/g_{\text{user}}(E)$ | Uses a user-defined proposal. |

Here $I_f=\int f(E)\,\mathrm{d}E$, $I_{Ef}=\int E f(E)\,\mathrm{d}E$ and $I_{\text{user}}=\int g_{\text{user}}(E)\,\mathrm{d}E$, integrated over the sampled range.

The stored weight is the combined importance weight. Its energy part includes the normalization, so combining runs with different sampled spectra requires exposure or composition weights rather than raw event counts. $w_\Omega(\Omega)$ is dimensionless.

Custom energy histograms and graphs are densities in $E$. Divide counts by the bin width, cover the sampling range, and use positive values with a finite positive integral.

#### Direction sampling

MusAirS samples the zenith angle over $\cos\theta\in[\cos\theta_{\max},1]$, where $\theta_{\max}$ follows from the atmosphere height (`MaxAltitude - GroundAltitude`) and `World::Width/2`. The azimuth is uniform. `Direct` is the default mode; it samples the physical $\cos\theta$ distribution directly, with constant acceptance weight $1-u_{\min}^2$.

```sh
/MusAirS/PCR/Direction/Sampling/Mode  Direct
```

Set the `ZenithPower` exponent, custom proposal and sampling resolution with:

```sh
/MusAirS/PCR/Direction/Sampling/Power             2
/MusAirS/PCR/Direction/Sampling/Custom/Formula    x^2
/MusAirS/PCR/Direction/Sampling/Custom/Histogram  direction.root h
/MusAirS/PCR/Direction/Sampling/Custom/Graph      direction.root g
/MusAirS/PCR/Direction/Sampling/Custom/NPoint     10000
```

Let $f(\Omega)=\cos\theta/\pi$ be the physical angular distribution over the downward hemisphere, $g(\Omega)$ the proposal and $u_{\min}=\cos\theta_{\max}$. The sampled acceptance contains the fraction $1-u_{\min}^2$ of $f(\Omega)$.

| Mode | $g(\Omega)$ | $w_\Omega(\Omega)$ |
| --- | --- | --- |
| `Direct` | $\propto\cos\theta$ | $1-u_{\min}^2$ |
| `ZenithPower` | $\propto\cos^n\theta$ | $\frac{2}{n+1}(1-u_{\min}^{n+1})\cos^{1-n}\theta$ |
| `Custom` | $\propto g_{\text{user}}(\cos\theta)$ | $\frac{2\cos\theta\,I_{\text{user},\Omega}}{g_{\text{user}}(\cos\theta)}$ |

Here $I_{\text{user},\Omega}=\int_{u_{\min}}^{1} g_{\text{user}}(u)\,\mathrm{d}u$.

For `ZenithPower`, the exponent $n$ must be finite and non-negative. Its default is $n=2$, so you can omit `Power` when you select `ZenithPower`. $n=1$ gives `Direct`, and $n=0$ gives a uniform distribution in $\cos\theta$.

For `Custom`, $g_{\text{user}}(\cos\theta)$ is a formula in $x=\cos\theta$, or a histogram or graph over $[\cos\theta_{\max},1]$. Histograms and graphs are densities in $x$. The proposal must have positive values and a finite positive integral over the sampled range. `NPoint` sets the CDF resolution (default 10000; allowed 10–1000000). The CDF is rebuilt when the spectrum, `NPoint` or geometry changes.

#### Units

MusAirS uses Geant4's unit system (MeV, mm, ns). Spectrum formulas take kinetic energy in MeV, so explicit energy scales must use MeV: a 10 TeV cutoff is `exp(-x/1e7)`. Scale-free power laws such as `x^-2.7` are unaffected. The same convention applies to `/MusAirS/PCR/Energy/Sampling/Custom/Formula` and to histogram or graph abscissae.

`/MusAirS/PCR/Energy/Min` and `/MusAirS/PCR/Energy/Max` take a value with a unit. Values outside a histogram or graph axis range are clamped with a warning. Formula spectra use $[0, \text{DBL\_MAX}]$. The minimum must be positive and below the current maximum; the maximum must be above the current minimum. Direction custom distributions use $x=\cos\theta$.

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

## Neutrinos

Neutrinos are killed at production by default. To track them:

```sh
/MusAirS/Cut/KillNeutrino no
```

The default tracking cut of 100 MeV also removes neutrinos below 100 MeV. Set `/MusAirS/Cut/TrackingCut 0 MeV` to transport them.

## Output

MusAirS writes a ROOT file. Set the output path and mode before `/run/beamOn`:

```sh
/Mustard/Analysis/FilePath MusAirS.root
/Mustard/Analysis/FileMode NEW
```

The MusAirS analysis defaults are `MusAirS_untitled` and `NEW`, but the built-in startup macro sets `MusAirS_vis.root` and `RECREATE`. `FileMode` accepts `NEW`, `RECREATE` and `UPDATE`. If a run reuses the previous path in the same session, the file is opened in `UPDATE` mode; a new path uses the configured mode.

### File layout and backends

Each run writes objects with the prefix `Run<id>-`, where `<id>` is the Geant4 run number. Every `/run/beamOn` starts a new run. Multiple runs can share one file, and each run has its own collections. `EvtID` is the Geant4 event number within the run.

By default, the file stores collections as top-level ROOT `RNTuple` objects. To write top-level `TTree` objects with the same names and fields instead, set `MUSTARD_DATA_WRITER_DEFAULT_TARGET=TTree` in the environment before launching MusAirS.

Field types are fixed:

- integer fields are 32-bit signed integers;
- scalar floating-point fields are 32-bit floats;
- array fields hold three 32-bit floats (x, y, z);
- process fields are strings.

TTree branch titles and RNTuple field descriptions include the type and units, for example `(f32) [MeV] Final kinetic energy`.

When a new output file is opened, rank 0 also writes a `TMacro` named `MusAirS_gdml`. Executing it writes the geometry to `MusAirS.gdml`.

In MPI runs, each rank writes its own file. A requested `MusAirS.root` becomes `MusAirS/MusAirS_p0.root`, `MusAirS/MusAirS_p1.root`, and so on; cluster runs add a node subdirectory. Per-rank files hold independent event samples; combine or read them together. Rank 0's file contains `MusAirS_gdml`.

Use `rootls -l MusAirS.root` or a ROOT browser to list the objects in a file.

### Collections

Each run writes the collections in this table. Fields are stored in the listed order.

| Object | Contents |
| --- | --- |
| `Run<id>-PrimaryVertex` | One row per primary particle. Written when `/MusAirS/Analysis/SavePrimaryVertexData yes` is set before the run. |
| `Run<id>-ReactionChain(<PDG ID>)` | Every ground-hitting track with that PDG ID, together with its complete ancestor chain up to the primary. |

`PrimaryVertex` is absent when the option is disabled. `ReactionChain` collections are created only for PDG IDs that reach the ground at least once in the run, so a run with no ground hits produces no `ReactionChain` collections.

`<PDG ID>` in a `ReactionChain` name is the PDG code of the ground-hitting particle. For example, `(13)` and `(-13)` are μ- and μ+, `(22)` is γ, `(11)` and `(-11)` are e- and e+, `(211)` and `(-211)` are π+ and π-, `(2212)` is the proton and `(2112)` the neutron. Neutrinos use `(12)`, `(14)`, `(16)` and their antiparticles. Nuclei use Geant4 ion PDG codes, for example `(1000020040)` for ⁴He. Parentheses and minus signs are part of the collection name; quote the name in ROOT or shell commands.

Rows are written event by event in beam-on order. Within one event of a `ReactionChain` collection, they are sorted by `TrkID`, so parents precede their children. `(EvtID, TrkID)` identifies a track within a collection and event. A track can appear in several `ReactionChain` collections of the same run, for example a shared ancestor or a primary can belong to multiple chains. Deduplicate by `(EvtID, TrkID)` within a run, and include the run prefix and rank file across runs or files. Within one collection and event, each track appears once.

The `PDGID` field holds the track's actual PDG code. An ancestor can have a different particle type from the collection name, and an ancestor can itself be a ground hit. To select ground hits of the named species, require `PDGID == <PDG ID> && KillProc == "<0|"`; for μ-, this is `PDGID == 13 && KillProc == "<0|"`.

A ground hit is a track whose last step enters the ground volume. It is stopped at the ground surface, and its final-state fields are recorded there. Tracks created inside the ground volume are not ground hits.

### PrimaryVertex fields

Enable primary-vertex output before the run:

```sh
/MusAirS/Analysis/SavePrimaryVertexData yes
```

| Field | Type | Unit | Meaning |
| --- | --- | --- | --- |
| `EvtID` | int32 | – | Event number within the run |
| `PDGID` | int32 | – | Primary particle PDG ID |
| `t0` | float32 | ns | Primary vertex time |
| `x0` | float32[3] | mm | Primary vertex position |
| `Ek0` | float32 | MeV | Primary kinetic energy |
| `p0` | float32[3] | MeV/c | Primary momentum |
| `Weight` | float32 | – | Primary vertex weight |

Rows are written event by event and in primary-particle order. Events with several primary particles repeat `EvtID`; each row describes one primary particle. The primary momentum direction is `p0 / |p0|`.

`Weight` is the primary-vertex weight. The PCR generator sets it to the product of the energy and direction importance weights, $w_E w_\Omega$. For GPS, the primary-vertex weight remains 1; a weight set by the GPS source enters `Track.Weight` instead.

A primary that starts a stored chain also appears as the root row of a `ReactionChain` with `ParTrkID == -1`, `CreatProc == "|0>"` and `ParPDGID == 0`. In a single-primary event, the `PrimaryVertex` row matches the chain root by `EvtID`. With multiple primaries, compare `PDGID`, `t0`, `x0` and `p0`.

### ReactionChain fields

Track fields use Geant4 units: time in ns, position in mm, energy in MeV, momentum in MeV/c and length in mm.

| Field | Type | Unit | Meaning |
| --- | --- | --- | --- |
| `EvtID` | int32 | – | Event number within the run |
| `ParTrkID` | int32 | – | Direct parent track ID, or -1 for a primary |
| `ParPDGID` | int32 | – | Parent PDG ID, or 0 for a primary |
| `CreatProc` | string | – | Creator process; `"|0>"` for a primary |
| `TrkID` | int32 | – | Track ID, unique within the event |
| `PDGID` | int32 | – | Particle PDG ID |
| `t0` | float32 | ns | Time at track creation |
| `x0` | float32[3] | mm | Position at track creation |
| `Ek0` | float32 | MeV | Kinetic energy at track creation |
| `p0` | float32[3] | MeV/c | Momentum at track creation |
| `Sigma0` | float32[3] | – | Spin direction at track creation |
| `Helicity0` | float32 | – | Helicity at track creation |
| `t` | float32 | ns | Time at track end |
| `x` | float32[3] | mm | Position at track end |
| `Ek` | float32 | MeV | Kinetic energy at track end |
| `p` | float32[3] | MeV/c | Momentum at track end |
| `Sigma` | float32[3] | – | Spin direction at track end |
| `Helicity` | float32 | – | Helicity at track end |
| `Zenith` | float32 | – | Final cosine of the zenith angle |
| `phi` | float32 | rad | Final azimuth angle |
| `TrkLen` | float32 | mm | Total track length |
| `KillProc` | string | – | Track killer process; `"<0|"` for a ground hit |
| `Weight` | float32 | – | Track weight |

A row with `KillProc == "<0|"` is a track that reached the ground. Its final fields (`t`, `x`, `Ek`, `p`, `Sigma`, `Helicity`, `Zenith`, `phi`, `TrkLen`) are evaluated at the ground surface. A row with another `KillProc` is an ancestor that ended earlier; its final fields are evaluated at its actual track end.

`CreatProc`, `KillProc` and `ParPDGID` describe the track's origin and end:

- A primary track has `ParTrkID == -1`, `CreatProc == "|0>"` and `ParPDGID == 0`. If it reaches the ground, it also has `KillProc == "<0|"`.
- For a secondary track, `CreatProc` is the Geant4 process that created it. For a non-ground end, `KillProc` is the Geant4 process of the last step. Ground hits use the special code `"<0|"`.
- `ParTrkID` points to the direct parent track, which is present in the same collection and event.
- Tracks removed before tracking starts, such as tracks rejected by the stacking cut, have no row.

Angles and path length:

- `Zenith` is $-\hat p_z$ and `phi` is $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ at the track end, following the coordinate convention above. `Zenith` is the cosine of the zenith angle.
- If Geant4 leaves the final momentum direction zero, the pre-step direction of the last step is used.
- `TrkLen` is the accumulated path length along the track.

Spin and kinematics:

- `Sigma0` and `Sigma` are spin direction vectors; `Helicity0` and `Helicity` are their dot products with the momentum direction. Spin and helicity are zero for spinless or unpolarized tracks.
- `Ek` and `Ek0` are kinetic energies, and `p` and `p0` are momentum vectors. A track stopped at rest can have zero final `Ek` and `p`.

`Weight` is the Geant4 track weight. PCR tracks inherit the primary-vertex importance weight $w_E w_\Omega$. GPS tracks have weight 1 unless the source sets a weight. Events with multiple primaries can contain tracks with different weights. Use `Weight` as the histogram weight for histograms and sums; raw row counts reflect the importance-sampling proposal. The energy weight includes its normalization, so combining runs with different sampled spectra requires exposure or composition weights; see [Energy sampling](#energy-sampling).

### Reading the output

For RNTuple output, read a collection with RDataFrame or `ROOT::RNTupleReader`. This example selects μ- tracks that reached the ground in the first run:

```c++
ROOT::RDataFrame df{"Run0-ReactionChain(13)", "MusAirS.root"};
auto groundMuons{df.Filter("PDGID == 13 && KillProc == \"<0|\"")};
auto muonKineticEnergy{groundMuons.Take<float>("Ek")};
```

`Ek` is in MeV, and each row carries a `Weight`; pass `Weight` as the histogram weight when building spectra. In RDataFrame, array fields such as `p0` and `x0` appear as `ROOT::VecOps::RVec<float>` columns.

For TTree output, the same collection is a `TTree` with the same name and branches:

```c++
TFile file{"MusAirS.root"};
const auto tree{file.Get<TTree>("Run0-ReactionChain(13)")};
tree->Print();
```

To reconstruct one reaction chain, group rows by `EvtID`, select a ground hit with `PDGID == <PDG ID> && KillProc == "<0|"`, and follow `ParTrkID` to -1. Parents appear before children because rows are sorted by `TrkID`. To combine events across runs or MPI rank files, include the `Run<id>` prefix and the rank file in the event identity.

## Bug reports and contributions

Open an issue for bugs or a pull request for changes. Contributions should follow [`STYLE.md`](STYLE.md).
