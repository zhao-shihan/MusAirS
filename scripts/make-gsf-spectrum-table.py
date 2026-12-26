#!/usr/bin/env python3
r"""Generate the GSF 2026 dense point tables read by create_primary_cosmic_ray.cxx.

The tables hold the Global Spline Fit (GSF) 2026 spectra of the charged
cosmic-ray species used by the MusAirS GSF example: protons (p), deuterons (D),
total helium (He), helium-4 (4He) and helium-3 (3He).  GSF is a continuous
B-spline, so the tables are uniform samplings of the model rather than
histograms: the C++ builder turns each file into a ROOT ``TGraph``, and the
generator's ``/MusAirS/PCR/Energy/Spectrum/Graph`` command reads those graphs.
The values stored are the central values of the model; the generator samples
central values, so no uncertainties are tabulated.  The files are committed in
``data/primary-cosmic-ray/`` at the repository root; the C++ builder needs
neither Python nor this script at build or run time.

Model
-----
- package: ``globalsplinefit`` 2.1.0 (PyPI, BSD-3-Clause),
  https://github.com/gsf-project/globalsplinefit
- data set: 2026.1 (the package default, ``DEFAULT_VERSION``)
- paper: GSF 2026, arXiv:2609.32649
- solar modulation: Solar Cycle 24 average (December 2008 - December 2019),
  the package default ``time_interval=None``.  The "LIS" (local interstellar)
  option is not used.
- The model is a spline in log10(rigidity); this script evaluates it with the
  ``GSFRigidity`` front end, because the 3He/4He split used for the helium
  isotopes is defined in rigidity, and converts to a kinetic-energy density
  with the nuclear masses used by the C++ builder.

Files and sampling
------------------
Five files, one per species, with independent kinetic-energy grids.  Every
grid is sampled at 1000 points per decade of kinetic energy per nucleon, from
1 GeV/n to 100 TeV/n: the per-nucleon grid is

    E_j / A = 10^(j/1000) GeV/n,     j = 0, ..., 5000,

5001 points including both ends, and the graph abscissa is the *total*
kinetic energy of the nucleus, E_j = A E_j/A:

    file          species   A       total E_k range          E_k/n range
    gsf-p.csv     p         1       1 GeV - 100 TeV           1 GeV/n - 100 TeV/n
    gsf-d.csv     D         2       2 GeV - 200 TeV           1 GeV/n - 100 TeV/n
    gsf-he.csv    He        4.003   4.003 GeV - 400.3 TeV     1 GeV/n - 100 TeV/n
    gsf-he4.csv   4He       4       4 GeV - 400 TeV           1 GeV/n - 100 TeV/n
    gsf-he3.csv   3He       3       3 GeV - 300 TeV           1 GeV/n - 100 TeV/n

The total helium is the GSF He group stored as one A = 4.003 species
(nuclei.dat in the package), so its file uses A = 4.003.  The 4He and 3He
files use the physical 4He and 3He
masses.  For every point the script evaluates the model flux per GV at the
rigidity

    R = sqrt((E_k + M)^2 - M^2) / Z,

and converts it to the flux density per GeV of kinetic energy,

    dPhi/dE_k = Phi(R) dR/dE_k,     dR/dE_k = E_total / (Z^2 R),

with M(1H) = 0.93827208816 GeV, M(2H) = 1.87561294257 GeV,
M(4He) = 3.7273794066 GeV, M(3He) = 2.8083916074 GeV and
M(He) = 4.003 * 0.93891872965 GeV; Z = 1 for p and D, Z = 2 for the helium
species.  dPhi/dE_k is the y value of the graph, in m^-2 s^-1 sr^-1 GeV^-1.

File structure
--------------
Every file has one header row, then exactly 5001 numeric rows ordered by
increasing kinetic energy.  The two columns are

    E_k_GeV      total kinetic energy per nucleus, GeV
    dPhi_dE_k    flux density, m^-2 s^-1 sr^-1 GeV^-1

There are no comment lines; the provenance, units and conventions are
documented here and in ``README.md``.

Species definitions
-------------------
- GSF p is the proton spectrum; GSF D is the deuteron spectrum, used as they
  are, so the D/p ratio is the model's own (0.0269 at R = 21.1 GV, 0.0378 at
  R = 1.8 TV and 0.0514 at R = 100 TV; these are rigidities).  The AMS-02
  constant D/p = 0.027 is not imposed on the GSF set.
- GSF has no 3He spectrum.  Its He group is the total Z = 2 flux (4He + 3He
  in the fit data) stored as one A = 4.003 species.  The 4He and 3He files are
  obtained by splitting the total He flux, at its rigidity, with the AMS-02
  3He/4He ratio already used for the AMS set,

      r34(R) = 3He/4He,   Phi_4He = Phi_He/(1 + r34),   Phi_3He = r34 Phi_4He,

  where r34 is the measured bin ratio over 1.92-21.1 GV (read from
  ``data/primary-cosmic-ray/ams-he3-he4-ratio.csv``), the fit

      r34(R) = 0.142 (R / 4.5 GV)^(-0.289)     (R > 21.1 GV),

  and the ratio is frozen at the first measured value below 1.92 GV.  This is
  the same prescription as ``Helium3ToHelium4`` in create_primary_cosmic_ray.cxx.  At
  each helium point the total He flux is evaluated at the rigidity of that
  isotope's own kinetic energy, so the split is applied in rigidity point by
  point.

Checks
------
The script checks the provenance and the input table, and fails with a clear
message when either is wrong:

- the installed package version is 2.1.0;
- the model resolves to data set 2026.1;
- the resolved solar modulation is the package default, the Solar Cycle 24
  average (``time_interval=None``);
- the measured 3He/4He ratio table opens and has three columns.

The GSF files themselves are validated at run time by create_primary_cosmic_ray.cxx
(row counts, finite and positive values, increasing kinetic energy, expected
endpoints and sampling), so this script does not repeat those checks.

Usage
-----
    pip install globalsplinefit==2.1.0
    python3 scripts/make-gsf-spectrum-table.py \
        --helium-ratio-file data/primary-cosmic-ray/ams-he3-he4-ratio.csv \
        --output-dir data/primary-cosmic-ray

For a temporary, non-system installation, for example:

    python3 -m pip install --no-deps --target /tmp/gsf globalsplinefit==2.1.0
    PYTHONPATH=/tmp/gsf python3 scripts/make-gsf-spectrum-table.py \
        --helium-ratio-file data/primary-cosmic-ray/ams-he3-he4-ratio.csv \
        --output-dir data/primary-cosmic-ray

The files are deterministic: the same package and data set give the same files
byte for byte (their SHA-256 is printed).
"""

from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path

import numpy as np

# Pinned package and model data set; the checks fail when either differs,
# because the tabulated numbers depend on both.  They are validated together
# with the package's default (Solar Cycle 24) solar modulation.
EXPECTED_PACKAGE_VERSION = "2.1.0"
EXPECTED_DATA_VERSION = "2026.1"

# Nuclear masses (GeV), identical to the constants in create_primary_cosmic_ray.cxx.
PROTON_MASS = 0.93827208816
DEUTERON_MASS = 1.87561294257
HELIUM4_MASS = 3.7273794066
HELIUM3_MASS = 2.8083916074

# Nucleon mass used inside globalsplinefit.  The package represents a species
# of mass number A with rest mass A * NUCLEON_MASS, so the total helium group
# (A = 4.003) uses M = 4.003 * NUCLEON_MASS; the physical isotopes use their
# measured masses.
NUCLEON_MASS = 0.93891872965
HELIUM_MASS = 4.003 * NUCLEON_MASS

# Sampling: 1000 points per decade of kinetic energy per nucleon.
PER_NUCLEON_MIN_GEV = 1.0
PER_NUCLEON_MAX_GEV = 1.0e5
POINTS_PER_DECADE = 1000
DECADES = round(np.log10(PER_NUCLEON_MAX_GEV / PER_NUCLEON_MIN_GEV))
NPOINTS = POINTS_PER_DECADE * DECADES + 1  # 5001

# Species: label -> (mass number A, charge Z, mass in GeV, GSF flux target).
# "He" is the total helium group of the GSF fit, stored by the package as one
# A = 4.003 species; "4He" and "3He" are its split with the AMS ratio.
SPECIES = {
    "p": (1, 1, PROTON_MASS, "p"),
    "D": (2, 1, DEUTERON_MASS, "D"),
    "He": (4.003, 2, HELIUM_MASS, "He"),
    "4He": (4, 2, HELIUM4_MASS, "He"),
    "3He": (3, 2, HELIUM3_MASS, "He"),
}

# Output file names, one per species.
FILES = {
    "p": "gsf-p.csv",
    "D": "gsf-d.csv",
    "He": "gsf-he.csv",
    "4He": "gsf-he4.csv",
    "3He": "gsf-he3.csv",
}

# Continuation of the 3He/4He ratio above the last measured rigidity (21.1 GV),
# from Phys. Rev. Lett. 132 (2024) 261001 [Fig. 4].  The measured ratio table
# path is supplied on the command line.
HELIUM3_TO_HELIUM4_NORMALIZATION = 0.142
HELIUM3_TO_HELIUM4_REFERENCE_RIGIDITY = 4.5  # GV
HELIUM3_TO_HELIUM4_INDEX = -0.289

FILE_HEADER = "E_k_GeV,dPhi_dE_k"


def fail(message: str) -> None:
    """Print an error and exit with a non-zero status."""
    print(f"make-gsf-spectrum-table: error: {message}", file=sys.stderr)
    raise SystemExit(1)


def load_model():
    """Import the pinned globalsplinefit release and return the model."""
    try:
        import globalsplinefit as gsf
        from globalsplinefit import GSFRigidity, version_info
    except ImportError as exc:  # pragma: no cover - depends on the environment
        fail(
            "cannot import globalsplinefit; install the pinned version with "
            "`pip install globalsplinefit==2.1.0` "
            f"({exc})"
        )
        raise

    if gsf.__version__ != EXPECTED_PACKAGE_VERSION:
        fail(
            f"globalsplinefit {gsf.__version__} is installed, but this script "
            f"requires {EXPECTED_PACKAGE_VERSION}; install it with "
            "`pip install globalsplinefit==2.1.0`"
        )
    model = GSFRigidity(version=EXPECTED_DATA_VERSION)
    if model.version != EXPECTED_DATA_VERSION:
        fail(
            f"the model resolved to data set {model.version!r}, expected "
            f"{EXPECTED_DATA_VERSION!r}"
        )
    # The tables are generated for the package's default solar modulation, the
    # Solar Cycle 24 average (December 2008 to December 2019).
    if model.default_time_interval is not None:
        fail(
            "the package default solar modulation is not the Solar Cycle 24 "
            f"average (time_interval={model.default_time_interval!r})"
        )
    info = version_info(EXPECTED_DATA_VERSION)
    print(f"globalsplinefit {gsf.__version__}, data set {info['name']} "
          f"({info['role']})")
    print(f"  covering: {info['covering']}")
    print(f"  solar modulation: {info['solar_modulation']}")
    print(f"  time_interval: None (Solar Cycle 24 average, "
          f"mean phi = {model.params.get_solar_cycle_24_phi_average():.4f} GV)")
    return model


def load_helium_ratio_table(path: Path) -> np.ndarray:
    """Read the measured 3He/4He ratio table used by the AMS set."""
    rows = []
    try:
        with open(path) as file:
            for line in file:
                line = line.strip()
                if not line or line.startswith("R_min_GV"):
                    continue  # skip the one-column-name header row
                rows.append([float(value) for value in line.split(",")])
    except OSError as exc:
        fail(f"cannot read {path}: {exc}")
    table = np.array(rows)
    if table.shape[1] != 3 or len(table) == 0:
        fail(f"invalid 3He/4He ratio table {path}")
    return table


def helium3_to_helium4(rigidity: float, ratio_table: np.ndarray) -> float:
    """3He/4He at a rigidity: measured, fit above 21.1 GV, frozen below 1.92 GV."""
    if rigidity < ratio_table[0, 0]:
        return float(ratio_table[0, 2])
    for minimum, maximum, ratio in ratio_table:
        if minimum <= rigidity <= maximum:
            return float(ratio)
    return HELIUM3_TO_HELIUM4_NORMALIZATION * (
        rigidity / HELIUM3_TO_HELIUM4_REFERENCE_RIGIDITY) ** HELIUM3_TO_HELIUM4_INDEX


def make_grid() -> np.ndarray:
    """Return the per-nucleon kinetic-energy grid (GeV/n)."""
    j = np.arange(NPOINTS, dtype=float)
    grid = PER_NUCLEON_MIN_GEV * 10.0 ** (j / POINTS_PER_DECADE)
    if not np.isclose(grid[-1], PER_NUCLEON_MAX_GEV):
        fail(f"grid ends at {grid[-1]:g} GeV/n, expected {PER_NUCLEON_MAX_GEV:g}")
    return grid


def point_rows(model, ratio_table: np.ndarray):
    """Evaluate the central flux density for every species and point."""
    per_nucleon = make_grid()
    rows = {}
    for label, (a, z, mass, target) in SPECIES.items():
        kinetic = a * per_nucleon  # total kinetic energy per nucleus, GeV
        rigidity = np.sqrt((kinetic + mass) ** 2 - mass**2) / z
        energy_total = np.sqrt((z * rigidity) ** 2 + mass**2)
        jacobian = energy_total / (z**2 * rigidity)  # dR/dE_k
        model_flux = model.flux(rigidity, target)
        if label in ("p", "D", "He"):
            flux = model_flux
        else:
            fraction = np.empty_like(rigidity)
            for i, value in enumerate(rigidity):
                ratio = helium3_to_helium4(float(value), ratio_table)
                if label == "4He":
                    fraction[i] = 1.0 / (1.0 + ratio)
                else:
                    fraction[i] = ratio / (1.0 + ratio)
            flux = model_flux * fraction
        rows[label] = {"ek": kinetic, "flux": flux * jacobian}
    return rows


def write_file(path: Path, group) -> str:
    """Write one species CSV file (header row, then numeric rows)."""
    lines = [FILE_HEADER]
    for i in range(NPOINTS):
        lines.append(f"{group['ek'][i]:.12g},{group['flux'][i]:.12g}")
    text = "\n".join(lines) + "\n"
    path.write_text(text, encoding="utf-8")
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Generate the GSF 2026 dense point tables for MusAirS.")
    parser.add_argument(
        "--helium-ratio-file", type=Path, required=True,
        help="measured 3He/4He ratio CSV file")
    parser.add_argument(
        "--output-dir", type=Path, default=Path("."),
        help="output directory (default: current directory)")
    args = parser.parse_args()

    model = load_model()
    ratio_table = load_helium_ratio_table(args.helium_ratio_file)
    print(f"  measured 3He/4He ratio table: {len(ratio_table)} bins, "
          f"{ratio_table[0, 0]:g}-{ratio_table[-1, 1]:g} GV")
    rows = point_rows(model, ratio_table)

    print("\nWrote GSF tables")
    for label, group in rows.items():
        path = args.output_dir / FILES[label]
        path.parent.mkdir(parents=True, exist_ok=True)
        digest = write_file(path, group)
        print(f"  {path}")
        print(f"    {NPOINTS} data rows, columns {FILE_HEADER}")
        print(f"    SHA-256 {digest}")
    print("\nAll checks passed.")


if __name__ == "__main__":
    main()
