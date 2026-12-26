# MusAirS

Simulation of cosmic ray air showers.

[![Build and test (AMD64 GNU/Linux)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml/badge.svg)](https://github.com/zhao-shihan/MusAirS/actions/workflows/build-and-test.yml)

![MusAirS](docs/picture/proton_shower.png "A proton shower.")

## Requirements

MusAirS requires [Mustard](https://github.com/zhao-shihan/Mustard) 0.26.1226 or later and its [dependencies](https://github.com/zhao-shihan/Mustard?tab=readme-ov-file#required-dependencies):

- ROOT ≥ 6.36.00 (components `Core Imt MathCore Hist Tree ROOTDataFrame ROOTNTuple RIO`),
- Geant4 ≥ 11.2.0 (components `ui_all gdml vis_all`),
- MPI ≥ 4.1,
- CMake ≥ 3.25, Ninja (or GNU Make), and GCC ≥ 13, Clang ≥ 19, IntelLLVM ≥ 2025 or MSVC ≥ 19.50,
- xz-utils (`unlzma`) for CRMC builds and QGSJET-III data installation.

CPM obtains Mustard, using an installed copy when available. CRMC support is enabled by default on Linux and provides the QGSJET-III and EPOS.LHC-R models. CPM uses an installed patched CRMC v2.2.1 when available, or downloads and builds the same version; source builds of CRMC need a Fortran compiler. An installed patched CRMC must be built with `-DCRMC_EXT_RNDM=ON`. Pass `-DMUSAIRS_USE_CRMC=OFF` to disable CRMC or build on other platforms.

Runtime data, including `crmc.param` and the cross-section tables, are stored under `data/crmc` in the build tree and under `share/MusAirS/data/crmc` after installation.

## Build

From the source directory:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Common options:

| Option                             | Default | Meaning                                            |
| ---------------------------------- | ------- | -------------------------------------------------- |
| `MUSAIRS_USE_CRMC`                 | `ON`    | enable CRMC support (Linux)                        |
| `MUSAIRS_BUILD_TESTING`            | `OFF`   | build the test suite                               |
| `MUSAIRS_CRMC_STRICT_ENERGY_CHECK` | `OFF`   | warn when CRMC final-state energy is not conserved |
| `MUSAIRS_WERROR`                   | `OFF`   | treat compiler warnings as errors                  |

Other options are defined in `CMakeLists.txt`.

## Running

With CRMC enabled, source the environment script for your model before running MusAirS or the table generator:

```sh
source build/musairs-env-qgsjet-iii.sh                  # QGSJET-III, build tree
source build/musairs-env-epos-lhc-r.sh                  # EPOS.LHC-R, build tree
source <prefix>/share/MusAirS/musairs-env-qgsjet-iii.sh # QGSJET-III, installed tree
source <prefix>/share/MusAirS/musairs-env-epos-lhc-r.sh # EPOS.LHC-R, installed tree
```

The scripts point MusAirS to the selected model's `crmc.param` and cross-section table. Select the physics list and environment script for the same model; the default physics list is QGSJET-III.

`crmc.param` contains absolute paths, so rerun CMake and reinstall after moving a build or installation tree.

In the build directory, show the command-line help:

```sh
./MusAirS --help
```

Common options include `--physics-list <list>`, `--rng <engine>`, `--seed <int64>`, `-v` and `-q`. Geant4, ROOT, the PCR generator and CRMC share one random engine; `--rng` selects it, and `--seed` sets its seed (0 uses a random seed; a predefined deterministic seed is used by default). In MPI runs, each rank receives a distinct stream.

### Interactive session

Run interactively:

```sh
./MusAirS
```

or with an initialization macro:

```sh
./MusAirS -i <macro_for_initialization>
```

By default, MusAirS starts with a 1 TeV proton from 100 km with GPS and opens the viewer when visualization is available. Issue `/run/beamOn` to start.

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

Configure with tests enabled and run CTest:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMUSAIRS_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The tests cover physics-list configuration, CRMC cross-section services, and simulation regression cases.

## Coordinates

### Coordinate system

| Coordinate | Direction |
| ---------- | --------- |
| +X         | East      |
| -X         | West      |
| +Y         | North     |
| -Y         | South     |
| +Z         | Sky       |
| -Z         | Ground    |

### Angular coordinates in results

| Coordinate | Expression                               | Direction                                                               |
| ---------- | ---------------------------------------- | ----------------------------------------------------------------------- |
| phi        | $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ | $0$ = North, $\frac{\pi}{2}$ = East, $\pi$ = South, $\frac{3\pi}{2}$ = West |
| Zenith     | $-\hat p_z$                              | $1$ = vertical, $0$ = horizon                                             |

`Zenith` is the cosine of the arrival zenith angle.

## Physics lists

When CRMC is enabled, the default physics list is `QGSJET-III_FTFP_BERT`; otherwise it is `FTFP_BERT`. MusAirS uses QGSJET-III or EPOS.LHC-R for high-energy inelastic final states of protons, neutrons, π±, K±, K0L, K0S and positive nuclei. QGSJET-III supports nuclei up to A = 208 and EPOS.LHC-R up to A = 210. Other hadrons (including π0, K0/anti-K0 and anti-nucleons), anti-nuclei and ions above the selected model's A limit use Geant4. These A values are hard limits of the model arrays; the practically usable range for heavy-ion primaries is usually narrower, so keep them below the limit with margin.

Registered CRMC model lists:

- `QGSJET-III_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`,
- `EPOS.LHC-R_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`,
- `EPOS.LHC-R-noHS_{FTFP_BERT,QGSP_BERT,FTFQGSP_BERT,FTFP_INCLXX,QGSP_INCLXX}`.

The `noHS` lists use the EPOS.LHC-R variant without hadronic rescattering. Any Geant4 physics list is also accepted; its electromagnetic constructor is replaced by `EM Opt1`.

Each CRMC model has a transition range, 100–300 GeV/n by default. Set it before `/run/initialize`:

```text
/MusAirS/Physics/CRMC/QGSJET-III/TransitionMin 100 GeV
/MusAirS/Physics/CRMC/QGSJET-III/TransitionMax 300 GeV
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMin 100 GeV
/MusAirS/Physics/CRMC/EPOS.LHC-R/TransitionMax 300 GeV
```

Below 50 GeV/n, Geant4 models are used. In the transition range, the Geant4 and CRMC cross sections are blended; above it, the CRMC final-state model is used. The lower edge must be at least 50 GeV/n, and the upper edge must be above the lower edge and below the replaced Geant4 model limit and 1 PeV/n. For supported projectiles, the CRMC inelastic cross section replaces the Geant4 one above the transition range.

The current CRMC configuration and cross-section tables stop at 1 PeV/n. The safe upper limit for primary cosmic-ray kinetic energy is slightly below 1 PeV per nucleon (slightly below 1 PeV total for protons).

### Physics configuration and cuts

Every physics list uses the same MusAirS physics configuration.

- Production cuts default to 340 m for e−, 360 m for e+, 2.5 km for gamma and 1 m for protons. Restore them with `/MusAirS/Cut/RestoreDefaultProductionCut`.
- Stable particles below 100 MeV kinetic energy are killed at production and after each step; primaries are included and muons and pions are tracked normally. Set the threshold with `/MusAirS/Cut/TrackingCut`; `0 MeV` disables the cut.
- Neutrons have a 10 ms tracking time limit and the same kinetic-energy limit as `/MusAirS/Cut/TrackingCut`. Setting `TrackingCut 0 MeV` disables the kinetic-energy cut and keeps the 10 ms limit.
- Hadronic and electromagnetic tables are extended to 1 PeV. `G4EmExtraPhysics` enables gamma-to-muon-pair, positron-to-muon-pair, muon-to-muon-pair and positron-to-hadrons processes, which can be switched off with Geant4 commands before `/run/initialize`.
- Spin-dependent muon decay, the hadron decay tables and the hadron decay-with-spin extension are registered.
- `/MusAirS/Cut/KillEMShower` and `/MusAirS/Cut/KillNeutrino` discard the corresponding particles right after production. `KillEMShower yes` sets the gamma, e− and e+ range cuts to the maximum range cut and kills electromagnetic showers; `no` restores the default cuts (340 m, 360 m and 2.5 km) and prints a warning. The `lite` example macros use `yes`.

## Cross-section tables and generator

The QGSJET-III and EPOS.LHC-R inelastic cross-section tables are stored in `data/crmc/` and installed under `share/MusAirS/data/crmc/`. To regenerate them:

```sh
source build/musairs-env-qgsjet-iii.sh
mpiexec -n <nproc> ./build/MusAirSGenCRMCXSTable \
    --model QGSJET-III --output data/crmc/qgsjet-iii-inelastic-xs.csv
source build/musairs-env-epos-lhc-r.sh
mpiexec -n <nproc> ./build/MusAirSGenCRMCXSTable \
    --model EPOS.LHC-R --output data/crmc/epos-lhc-r-inelastic-xs.csv
```

`--model` and `--output` are required. `--points`, `--energy-min` and `--energy-max` default to 431 points and [50 GeV/n, 1 PeV/n]. QGSJET-III table generation is much slower than EPOS.LHC-R.

## Example macros

Example Geant4 macros are in `scripts/`. `run-AMS-full.mac` and `run-GSF-full.mac` use the AMS-02 and GSF spectra, and their `lite` variants add `KillEMShower yes`. `make-example-macros.py` generates the full and lite sets; the remaining macros are handwritten.

## Geometry and field

Geometry and field are configured in [scripts/MusAirS.yaml](scripts/MusAirS.yaml), which uses Geant4 units (MeV, mm, ns). A modified file can be imported with `/Mustard/Detector/Description/Import another.yaml` or passed with `--import-dd`, `--export-dd` or `--emport-dd` before `/run/initialize`.

The atmosphere follows the International Standard Atmosphere up to 90 km by default and is built from `G4_AIR` slices. `SliceMode` selects equal-altitude or equal-pressure slicing. `EarthMaterial` (ground) and `WorldMaterial` (world) also use `G4_AIR`, at solid density and the universe mean density, respectively. A uniform magnetic field is set by a vector in `MusAirS.yaml`, and the ground altitude can be set between 0 and the atmosphere top.

## Primary particles

MusAirS provides two primary generators. The default is the built-in primary cosmic ray (PCR) generator; the other is the Geant4 [General Particle Source](https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/GettingStarted/generalParticleSource.html) (GPS).

### Primary cosmic ray generator

`/MusAirS/Generator/SwitchToPCR` selects the PCR generator after GPS has been used. The PCR generator accepts any Geant4 particle and reads its spectrum from a formula, histogram or graph.

```sh
/MusAirS/PCR/Particle                    proton
/MusAirS/PCR/Energy/Spectrum/Graph       primary-cosmic-ray.root GSF_Proton
/MusAirS/PCR/Energy/Min                  3 GeV
/MusAirS/PCR/Energy/Max                  1 TeV
```

The particle, spectrum and energy range can be changed between runs. The current model and cross-section tables stop at 1 PeV/n; the safe primary kinetic-energy limit is slightly below 1 PeV per nucleon (slightly below 1 PeV total for protons). This limit applies to energies set with `/MusAirS/PCR/Energy/Max` or GPS. `primary-cosmic-ray.root` is generated during the build and installed under `share/MusAirS/`. It contains AMS-02 histograms and GSF 2026 graphs.

- AMS-02 provides `AMS_Proton`, `AMS_Helium4`, `AMS_Deuteron`, `AMS_Helium3`, plus the totals `AMS_Hydrogen` and `AMS_Helium` (Phys. Rept. **894** (2021) 1; ratios from Phys. Rev. Lett. **132** (2024) 261001).
- GSF provides `GSF_Proton`, `GSF_Deuteron`, `GSF_Helium4`, `GSF_Helium3` and `GSF_Helium` (GSF 2026, arXiv:2609.32649; `globalsplinefit` 2.1.0, data set 2026.1).

The primary vertex lies on the atmosphere top, along the line through the ground center `(0, 0, GroundAltitude)` in the sampled direction. For an isotropic cosmic-ray flux at the atmosphere top, the zenith distribution of primaries aimed at the ground center is proportional to $\cos\theta$ over the range accepted by the world volume, with uniform azimuth. `Direct` is the default proposal and samples this distribution directly; proposals and weights are given under Direction sampling. Charged primaries are deflected by the geomagnetic field during tracking.

#### Energy sampling

`EnergyFlux` is the default sampling mode. Sampling is selected with:

```sh
/MusAirS/PCR/Energy/Sampling/Mode  EnergyFlux
```

For spectrum $f(E)$ and proposal $g(E)$, the energy weight is $w_E(E)=f(E)/g(E)$. Direction sampling adds $w_\Omega(\Omega)$, so the stored weight is $w_E(E)w_\Omega(\Omega)$.

| Mode         | $g(E)$                               | $w_E(E)$                                 | Notes                                                                  |
| ------------ | ------------------------------------ | ---------------------------------------- | ---------------------------------------------------------------------- |
| `Direct`     | $f(E)/I_f$                           | $I_f$                                    | reference proposal                                                     |
| `EnergyFlux` | $E f(E)/I_{Ef}$                      | $I_{Ef}/E$                               | equal expected signal if the mean ground signal scales with energy     |
| `LogUniform` | $1/[E\ln(E_{\max}/E_{\min})]$        | $f(E)E\ln(E_{\max}/E_{\min})$            | equal number of generated events per decade of energy                  |
| `Uniform`    | $1/(E_{\max}-E_{\min})$              | $f(E)(E_{\max}-E_{\min})$                | uniform proposal in kinetic energy                                     |
| `Custom`     | $g_{\text{user}}(E)/I_{\text{user}}$ | $f(E)I_{\text{user}}/g_{\text{user}}(E)$ | user-defined proposal                                                  |

Here $I_f=\int f(E)\,\mathrm{d}E$, $I_{Ef}=\int E f(E)\,\mathrm{d}E$ and $I_{\text{user}}=\int g_{\text{user}}(E)\,\mathrm{d}E$ are taken over the sampled range. `EnergyFlux` samples the differential energy flux $E f(E)$; if the mean ground signal is proportional to energy, every event has the same expected signal. The stored weight is the combined importance weight; its energy part includes the normalization, so combining runs needs exposure or composition weights. $w_\Omega(\Omega)$ is dimensionless.

Custom energy histograms and graphs are densities in $E$; divide counts by bin width, cover the sampling range, and use positive values with a finite positive integral.

#### Direction sampling

The zenith angle is sampled over $\cos\theta\in[\cos\theta_{\max},1]$, where $\theta_{\max}$ follows from the world height and width; the azimuth is uniform. `Direct` is the default mode and samples the physical $\cos\theta$ distribution directly, with constant acceptance weight $1-u_{\min}^2$. Select the mode with:

```sh
/MusAirS/PCR/Direction/Sampling/Mode  Direct
```

The `ZenithPower` exponent, custom proposal and sampling resolution are set by:

```sh
/MusAirS/PCR/Direction/Sampling/Power             2
/MusAirS/PCR/Direction/Sampling/Custom/Formula    x^2
/MusAirS/PCR/Direction/Sampling/Custom/Histogram  direction.root h
/MusAirS/PCR/Direction/Sampling/Custom/Graph      direction.root g
/MusAirS/PCR/Direction/Sampling/Custom/NPoint     10000
```

Let $f(\Omega)=\cos\theta/\pi$ be the physical angular distribution over the downward hemisphere, $g(\Omega)$ the proposal and $u_{\min}=\cos\theta_{\max}$. The world accepts the fraction $1-u_{\min}^2$ of $f(\Omega)$.

| Mode          | $g(\Omega)$                           | $w_\Omega(\Omega)$                                                        |
| ------------- | ------------------------------------- | ------------------------------------------------------------------------- |
| `Direct`      | $\propto\cos\theta$                   | $1-u_{\min}^2$                                                            |
| `ZenithPower` | $\propto\cos^n\theta$                 | $\frac{2}{n+1}(1-u_{\min}^{n+1})\cos^{1-n}\theta$                         |
| `Custom`      | $\propto g_{\text{user}}(\cos\theta)$ | $\frac{2\cos\theta\,I_{\text{user},\Omega}}{g_{\text{user}}(\cos\theta)}$ |

Here $I_{\text{user},\Omega}=\int_{u_{\min}}^{1} g_{\text{user}}(u)\,\mathrm{d}u$. The `ZenithPower` exponent must be finite and non-negative; its default is $n=2$, so `Power` can be omitted when `ZenithPower` is selected. $n=1$ gives `Direct`, and $n=0$ gives a uniform distribution in $\cos\theta$. The custom proposal must have positive values and a finite positive integral over the sampled range.

For `Custom`, $g_{\text{user}}(\cos\theta)$ is a formula in $x=\cos\theta$, or a histogram or graph over $[\cos\theta_{\max},1]$; histograms and graphs are densities in $x$. `NPoint` sets the CDF resolution (default 10000, allowed 10–1000000), and the CDF is rebuilt when the spectrum, `NPoint` or geometry changes.

#### Units

MusAirS uses Geant4's unit system (MeV, mm, ns). Spectrum formulas take kinetic energy in MeV, so explicit energy scales must use MeV; a 10 TeV cutoff is `exp(-x/1e7)`. Scale-free power laws such as `x^-2.7` are unaffected. The same convention applies to `/MusAirS/PCR/Energy/Sampling/Custom/Formula` and to histogram or graph abscissae. `/MusAirS/PCR/Energy/Min` and `/MusAirS/PCR/Energy/Max` take a value with a unit. Values outside a histogram or graph axis range are clamped with a warning; formula spectra use $[0, \text{DBL\_MAX}]$. The minimum must be positive and below the current maximum, and the maximum above the current minimum. Direction custom distributions use $x=\cos\theta$.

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

The default tracking cut of 100 MeV also removes neutrinos below 100 MeV; set `/MusAirS/Cut/TrackingCut 0 MeV` to transport them.

## Output

MusAirS writes a ROOT file. Set the output path and mode before `/run/beamOn`:

```sh
/Mustard/Analysis/FilePath MusAirS.root
/Mustard/Analysis/FileMode NEW
```

The defaults are `MusAirS_untitled` and `NEW`; `FileMode` accepts `NEW`, `RECREATE` and `UPDATE`. A run that reuses the previous path in the same session opens the file in `UPDATE` mode; a new path uses the configured mode.

### File layout and backends

Each run writes objects with the prefix `G4Run<id>-`, where `<id>` is the Geant4 run number. Each `/run/beamOn` starts a new run; multiple runs can share one file, and each run has its own collections. `EvtID` is the Geant4 event number within the run.

The file stores collections as top-level ROOT `RNTuple` objects by default. Set `MUSTARD_DATA_WRITER_DEFAULT_TARGET=TTree` before `/run/beamOn` to write top-level `TTree` objects with the same names and fields. Integer fields are 32-bit signed integers, scalar floating-point fields are 32-bit floats, array fields hold three 32-bit floats (x, y, z), and process fields are strings. TTree branch titles and RNTuple field descriptions include the type and units, for example `(f32) [MeV] Final kinetic energy`.

When a new output file is opened, rank 0 also writes a `TMacro` named `MusAirS_gdml`; executing it writes the geometry to `MusAirS.gdml`.

In MPI runs each rank writes its own file. A requested `MusAirS.root` becomes `MusAirS/MusAirS_p0.root`, `MusAirS/MusAirS_p1.root`, and so on; cluster runs add a node subdirectory. Per-rank files hold independent event samples; combine or read them together. Rank 0's file contains `MusAirS_gdml`.

Use `rootls -l MusAirS.root` or a ROOT browser to list the objects in a file.

### Collections

Each run writes the collections in the table. Fields are listed in stored order.

| Object | Contents |
| --- | --- |
| `G4Run<id>-PrimaryVertex` | One row per primary particle; written when `/MusAirS/Analysis/SavePrimaryVertexData yes` is set before the run. |
| `G4Run<id>-ReactionChain(<PDG ID>)` | Every ground-hitting track with that PDG ID and its complete ancestor chain up to the primary. |

`PrimaryVertex` is absent when the option is disabled. `ReactionChain` collections are created only for PDG IDs that reach the ground at least once in the run, so a run with no ground hits produces no `ReactionChain` collections. The file stores these ground-hit chains and, when enabled, primary-vertex rows.

`<PDG ID>` in a `ReactionChain` name is the PDG code of the ground-hitting particle. For example, `(13)` and `(-13)` are μ− and μ+, `(22)` is γ, `(11)` and `(-11)` are e− and e+, `(211)` and `(-211)` are π+ and π−, `(2212)` is the proton and `(2112)` the neutron. Neutrinos use `(12)`, `(14)`, `(16)` and their antiparticles. Nuclei use Geant4 ion PDG codes, for example `(1000020040)` for ⁴He. Parentheses and minus signs are part of the collection name; quote the name in ROOT or shell commands.

Rows are written event by event in beam-on order. Within one event of a `ReactionChain` collection they are sorted by `TrkID`, so parents precede their children. `(EvtID, TrkID)` identifies a track within a collection and event. A track can appear in several `ReactionChain` collections of the same run (a shared ancestor or a primary can belong to multiple chains), so deduplicate by `(EvtID, TrkID)` within a run; include the run prefix and rank file across runs or files. Within one collection and event, each track appears once.

Each row carries its actual `PDGID`; an ancestor can have a different particle type from the collection name, and an ancestor can itself be a ground hit. Select ground hits of the named species with `PDGID == <PDG ID> && KillProc == "<0|"` (for example `PDGID == 13 && KillProc == "<0|"` for μ−).

A ground hit is a track whose step enters the ground volume. It is stopped at the ground surface, and its final-state fields are recorded there. Tracks created inside the ground volume are excluded from ground hits.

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

`Weight` is the primary-vertex weight. The PCR generator sets it to the product of the energy and direction importance weights, $w_E w_\Omega$; GPS uses the Geant4 default of 1 unless its source sets a weight. Tracks from that primary inherit the vertex weight.

A primary that starts a stored chain also appears as the root row of a `ReactionChain` with `ParTrkID == -1`, `CreatProc == "|0>"` and `ParPDGID == 0`. In a single-primary event the `PrimaryVertex` row matches the chain root by `EvtID`; with multiple primaries, compare `PDGID`, `t0`, `x0` and `p0`.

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

`CreatProc`, `KillProc` and `ParPDGID` mark structure and origin. `ParTrkID == -1`, `CreatProc == "|0>"` and `ParPDGID == 0` identify a primary track; a primary that reaches the ground carries both `CreatProc == "|0>"` and `KillProc == "<0|"`. For secondary tracks, `CreatProc` is the Geant4 process that created the track. For non-ground ends, `KillProc` is the Geant4 process of the last step; ground hits use the special code `"<0|"`. `ParTrkID` points to the direct parent track, which is present in the same collection and event. Tracks removed before tracking starts, such as tracks rejected by the stacking cut, have no row.

`Zenith` is $-\hat p_z$ and `phi` is $\mathrm{atan2}(\hat p_x, \hat p_y)+\pi$ at the track end, following the coordinate convention above. `Zenith` is the cosine of the zenith angle. If Geant4 leaves the final momentum direction zero, the pre-step direction of the last step is used. `TrkLen` is the accumulated path length along the track. `Sigma0` and `Sigma` are spin direction vectors, and `Helicity0` and `Helicity` are their dot products with the momentum direction. Spin and helicity are zero for spinless or unpolarized tracks. `Ek` and `Ek0` are kinetic energies, and `p` and `p0` are momentum vectors; a track stopped at rest can have zero final `Ek` and `p`.

`Weight` is the Geant4 track weight. PCR tracks inherit the primary-vertex importance weight $w_E w_\Omega$; GPS tracks have weight 1 unless the source sets a weight. Events with multiple primaries can contain tracks with different weights. Histogram and sum entries with `Weight` as the weight; row counts alone reflect the importance-sampling proposal. The energy weight includes its normalization, so combining runs with different sampled spectra needs exposure or composition weights; see Energy sampling.

### Reading the output

For RNTuple output, read a collection with RDataFrame or `ROOT::RNTupleReader`. This example selects μ− tracks that reached the ground in the first run:

```c++
ROOT::RDataFrame df{"G4Run0-ReactionChain(13)", "MusAirS.root"};
auto groundMuons{df.Filter("PDGID == 13 && KillProc == \"<0|\"")};
auto muonKineticEnergy{groundMuons.Take<float>("Ek")};
```

`Ek` is in MeV, and each row carries a `Weight`; pass `Weight` as the histogram weight when building spectra. In RDataFrame, array fields such as `p0` and `x0` appear as `ROOT::VecOps::RVec<float>` columns.

For TTree output, the same collection is a `TTree` with the same name and branches:

```c++
TFile file{"MusAirS.root"};
const auto tree{file.Get<TTree>("G4Run0-ReactionChain(13)")};
tree->Print();
```

To reconstruct one reaction chain, group rows by `EvtID`, select a ground hit with `PDGID == <PDG ID> && KillProc == "<0|"`, and follow `ParTrkID` to -1. Parents appear before children because rows are sorted by `TrkID`. To combine events across runs or MPI rank files, include the `G4Run<id>` prefix and the rank file in the event identity.

## Bug reports and contributions

Open an issue for bugs or a pull request for changes.
