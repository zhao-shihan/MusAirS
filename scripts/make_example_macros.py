#!/usr/bin/env python3
"""Generate the nine MusAirS example Geant4 macros.

The nine example macros are the Cartesian product of three primary spectra
and three detector configurations:

    spectra                configurations
    AMS  AMS-02 histograms  full       no suppression
    GSF  GSF 2026 graphs    lite       KillEMShower yes (1 pc EM cuts)
    p    p spectrum x^-2.7  wo_pipm    lite + KillChargedPion yes

so the generated files, in this directory, are

    run_AMS_{full,lite,wo_pipm}.mac
    run_GSF_{full,lite,wo_pipm}.mac
    run_p_pow2.7_{full,lite,wo_pipm}.mac

The generator is one data table plus one template:

  * `SPECTRA` holds everything that identifies a spectrum: the header text,
    the commands that select the spectrum, and the list of runs (particle,
    spectrum command and minimum energy) or the single formula run;
  * `CONFIGURATIONS` holds the only configuration-dependent initialization
    commands (the particle-killing switches; `KillEMShower yes` also sets the
    EM production cuts to 1 pc, so no explicit /run/setCutForAGivenParticle
    line is needed);
  * `render()` assembles header + common initialization + spectrum commands +
    configuration commands + runs, so the nine macros differ only in those
    two blocks, their header text and the output file name.

The output is deterministic (no timestamps or environment-dependent text):
re-running the script reproduces the files byte for byte.  `run_gamma_pow2.mac`
and `vis.mac` are hand-written, not part of the matrix, and are neither
generated nor modified here.

The AMS-02 macros read the AMS_* histograms and the GSF macros the GSF_*
graphs from primary_cosmic_ray.root, built by create_primary_cosmic_ray.cxx;
the p spectrum macro uses the built-in formula spectrum.  All macros use the
same LogUniformBiased energy sampling, ZenithPowerBiased direction sampling
and the 13.3 GV geomagnetic cutoff at Zhaoqing (minimum total kinetic energy
12.40 GeV for protons, 23.13 GeV for 4He, 11.56 GeV for deuterons, 23.94 GeV
for 3He; the p spectrum uses 12.4 GeV and a 10 TeV maximum).  The four species
of each AMS-02 and GSF macro follow the p:4He:D:3He = 100:10:1:1 composition,
i.e. 10000, 1000, 100 and 100 events per configuration; the p x^-2.7 macro runs
10000 events.

Usage
-----
From the repository root:

    python3 code/scripts/make_example_macros.py            # (re)write the nine files
    python3 code/scripts/make_example_macros.py --check    # verify they are up to date

`--check` writes nothing: it compares the generated text with the files in the
output directory and exits non-zero, printing a unified diff per file, when a
file is missing or differs.  `--output-dir` selects another directory.
"""

from __future__ import annotations

import argparse
import difflib
import sys
from pathlib import Path

SEPARATOR = "#" * 77

# Event counts of the four species, in the run order p, 4He, D, 3He.  They
# follow the p:4He:D:3He = 100:10:1:1 composition used by the AMS-02 and GSF
# macros; the counts, not just their ratios, set the statistical precision of
# the output-volume comparison.
RUN_EVENTS = {
    "AMS": (10000, 1000, 100, 100),
    "GSF": (10000, 1000, 100, 100),
    "pow2.7": 10000,
}

# Common initialization commands, shared by every spectrum: control/verbose,
# the (commented) geometry import, /run/initialize and the PCR switch.  The
# spectrum-specific commands (`SPECTRA[...]["init"]`) follow the switch, then
# the sampling modes, which are common to all spectra.
COMMON_INIT_HEAD = (
    "/control/verbose 0",
    "/run/verbose 0",
    "",
    "#/Mustard/Detector/Description/Emport MusAirS.yaml",
    "",
    "/run/initialize",
    "",
    "/MusAirS/Action/SwitchToPCR",
)
SAMPLING_COMMANDS = (
    "/MusAirS/PCR/Energy/Sampling/Mode            LogUniformBiased",
    "/MusAirS/PCR/Direction/Sampling/Mode         ZenithPowerBiased",
)

# The three primary spectra.
#
#   title        first line of the descriptive header (None: no header)
#   description  remaining descriptive header lines (without the leading "#")
#   object_width name-column width of the header run table (AMS/GSF only)
#   init         commands inserted between SwitchToPCR and the sampling modes
#   runs         list of runs: section label, Geant4 particle, ROOT access
#                mode (Histogram/Graph), ROOT object name and minimum energy;
#                None for the single-run formula spectrum
#   access/objects are only used by the multi-species (histogram/graph) runs
SPECTRA = {
    "AMS": {
        "title": "AMS-02 primary spectra: protons, 4He, deuterons and 3He in one session.",
        "description": (
            "# The spectra are built by create_primary_cosmic_ray.cxx, whose header documents the",
            "# data sources and the decomposition of the measured Z = 1 and Z = 2 fluxes.",
            "# The minimum kinetic energies correspond to the 13.3 GV vertical geomagnetic",
            "# cutoff at Zhaoqing through E_k = sqrt((Z R_c)^2 + M^2) - M; they differ",
            "# between species because the kinetic energy is not proportional to the",
            "# rigidity for different masses.",
        ),
        "object_width": 15,
        "init": (),
        "runs": (
            ("protons", "proton", "AMS_Proton", "12.40 GeV"),
            ("helium-4", "alpha", "AMS_Helium4", "23.13 GeV"),
            ("deuterons", "deuteron", "AMS_Deuteron", "11.56 GeV"),
            ("helium-3", "He3", "AMS_Helium3", "23.94 GeV"),
        ),
        "access": "Histogram",
        "run_table_labels": ("protons", "4He", "deuterons", "3He"),
    },
    "GSF": {
        "title": "GSF 2026 primary spectra: protons, deuterons, 4He and 3He in one session.",
        "description": (
            "# The GSF 2026 spectra are continuous spline fits, so they are stored as",
            "# TGraph objects and read with Spectrum/Graph; the AMS-02 example macros read",
            "# the AMS_* histograms with Spectrum/Histogram.  The graphs are built by",
            "# create_primary_cosmic_ray.cxx and are sampled with 1000 points per decade of kinetic",
            "# energy per nucleon from 1 GeV/n to 100 TeV/n.  Their abscissae are the total",
            "# kinetic energy of the nucleus, so the ranges are 1 GeV-100 TeV for protons,",
            "# 2 GeV-200 TeV for deuterons, 4 GeV-400 TeV for 4He and 3 GeV-300 TeV for 3He.  The file",
            "# also contains GSF_Helium, the total helium flux of the fit (4.003 GeV-400.3 TeV),",
            "# which is kept for reference and is not sampled here.  The graphs store the",
            "# model's central values only; the generator samples central values.",
            "#",
            "# The minimum kinetic energies are the same as for the AMS-02 set and",
            "# correspond to the 13.3 GV vertical geomagnetic cutoff at Zhaoqing through",
            "# E_k = sqrt((Z R_c)^2 + M^2) - M; they differ between species because the",
            "# kinetic energy is not proportional to the rigidity for different masses.",
        ),
        "object_width": 16,
        "init": (),
        "runs": (
            ("protons", "proton", "GSF_Proton", "12.40 GeV"),
            ("helium-4", "alpha", "GSF_Helium4", "23.13 GeV"),
            ("deuterons", "deuteron", "GSF_Deuteron", "11.56 GeV"),
            ("helium-3", "He3", "GSF_Helium3", "23.94 GeV"),
        ),
        "access": "Graph",
        "run_table_labels": ("protons", "4He", "deuterons", "3He"),
    },
    "p_pow2.7": {
        "title": None,
        "description": (),
        "object_width": 0,
        "init": (
            "/MusAirS/PCR/Particle                        proton",
            "/MusAirS/PCR/Energy/Spectrum/Formula         x^-2.7",
            "/MusAirS/PCR/Energy/Min                      12.4 GeV  # vertical geomagnetic cutoff at Zhaoqing (13.3 GV)",
            "/MusAirS/PCR/Energy/Max                      10 TeV",
        ),
        "runs": None,
        "access": None,
        "run_table_labels": (),
    },
}

# The three detector configurations: the particle-killing switches in the
# initialization section.  `KillEMShower yes` sets the e+/e-/gamma production
# cuts to 1 pc as well, so no explicit cut command is needed.
CONFIGURATIONS = {
    "full": (),
    "lite": ("/MusAirS/Action/KillEMShower yes",),
    "wo_pipm": (
        "/MusAirS/Action/KillEMShower yes",
        "/MusAirS/Action/KillChargedPion yes",
    ),
}

# Output ROOT file tags; the p x^-2.7 spectrum has no dots in the file name.
FILE_TAGS = {"AMS": "AMS", "GSF": "GSF", "p_pow2.7": "p_pow2_7"}

# Deterministic file order: spectrum-major, configuration-minor.
SPECTRUM_ORDER = ("AMS", "GSF", "p_pow2.7")
CONFIGURATION_ORDER = ("full", "lite", "wo_pipm")


def command(name: str, value: str) -> str:
    """Format one column-aligned user-interface command line."""
    return f"{name:<45}{value}"


def header(spectrum: str) -> list[str]:
    """Descriptive header block; empty for the p x^-2.7 macros."""
    definition = SPECTRA[spectrum]
    if definition["title"] is None:
        return []
    lines = [
        SEPARATOR,
        f"# {definition['title']}",
        "#",
        "# Every /run/beamOn is a separate Geant4 run and all runs are written to the",
        "# same output file, where they are distinguished by the run number:",
        "#",
    ]
    for index, run in enumerate(definition["runs"]):
        label = definition["run_table_labels"][index]
        minimum = run[3]
        lines.append(f"#     G4Run{index}  {label:<12}"
                     f"{run[2]:<{definition['object_width']}}Min {minimum}")
    lines.append("#")
    lines.extend(definition["description"])
    lines.append(SEPARATOR)
    return lines


def render(spectrum: str, configuration: str) -> str:
    """Render one example macro: header, init, config switches and runs."""
    definition = SPECTRA[spectrum]
    lines = header(spectrum)
    if lines:
        lines.append("")

    lines += [SEPARATOR, "# Initialization settings", SEPARATOR, ""]
    lines += COMMON_INIT_HEAD
    lines += definition["init"]
    lines += SAMPLING_COMMANDS
    lines.append("")
    lines += CONFIGURATIONS[configuration]
    lines += [
        "/MusAirS/Analysis/SavePrimaryVertexData no",
        "",
        SEPARATOR,
        "# Run" if definition["runs"] is None else "# Runs",
        SEPARATOR,
        "",
        f"/Mustard/Analysis/FilePath MusAirS_{FILE_TAGS[spectrum]}_{configuration}.root",
        "/Mustard/Analysis/FileMode NEW",
    ]

    if definition["runs"] is None:
        # Single formula run of the p x^-2.7 spectrum.
        lines.append(f"/run/beamOn {RUN_EVENTS['pow2.7']}")
    else:
        for index, (label, particle, root_object, minimum) in enumerate(definition["runs"]):
            lines += [
                "",
                f"# --- {label} ---",
                command("/MusAirS/PCR/Particle", particle),
                command(f"/MusAirS/PCR/Energy/Spectrum/{definition['access']}",
                        f"primary_cosmic_ray.root {root_object}"),
                command("/MusAirS/PCR/Energy/Min", minimum),
                f"/run/beamOn {RUN_EVENTS[spectrum][index]}",
            ]
    return "\n".join(lines) + "\n"


def generate() -> dict[str, str]:
    """Return {file name: content} for the nine example macros."""
    return {
        f"run_{spectrum}_{configuration}.mac": render(spectrum, configuration)
        for spectrum in SPECTRUM_ORDER
        for configuration in CONFIGURATION_ORDER
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Generate the nine MusAirS example Geant4 macros.")
    parser.add_argument(
        "--output-dir", type=Path, default=Path(__file__).resolve().parent,
        help="directory of the macros (default: next to this script)")
    parser.add_argument(
        "--check", action="store_true",
        help="write nothing; report missing or outdated macros and exit non-zero")
    args = parser.parse_args()

    macros = generate()
    if args.check:
        outdated = 0
        for name, content in macros.items():
            path = args.output_dir / name
            if not path.exists():
                print(f"missing: {path}")
                outdated += 1
                continue
            if path.read_text() == content:
                continue
            outdated += 1
            print(f"outdated: {name}")
            sys.stdout.writelines(difflib.unified_diff(
                path.read_text().splitlines(keepends=True),
                content.splitlines(keepends=True),
                fromfile=str(path), tofile=f"{name} (generated)"))
        if outdated:
            print(f"\n{outdated} of {len(macros)} macros are missing or outdated.")
            return 1
        print(f"all {len(macros)} macros are up to date.")
        return 0

    for name, content in macros.items():
        (args.output_dir / name).write_text(content)
        print(f"wrote {args.output_dir / name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
