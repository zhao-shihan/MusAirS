#!/usr/bin/env bash

set -euo pipefail

binary_dir=$(cd "$(dirname "${1:?}")" && pwd)
binary=$binary_dir/$(basename "${1:?}")
crmc=${2:?}
case ${crmc,,} in
    on|true|1|yes|y) crmc=ON ;;
    off|false|0|no|n) crmc=OFF ;;
    *)
        printf 'Unknown MUSAIRS_USE_CRMC value: %s\n' "$crmc" >&2
        exit 1
        ;;
esac
work_dir=${3:?}
case $work_dir in
    /*) ;;
    *) work_dir=$PWD/$work_dir ;;
esac
script_dir=$(cd "$(dirname "$0")" && pwd)
macro_dir=$script_dir/macros

if [[ "$crmc" == ON ]]; then
    env_script=$binary_dir/musairs-env-epos-lhc-r.sh
    if [[ ! -f "$env_script" ]]; then
        printf 'Missing CRMC environment script: %s\n' "$env_script" >&2
        exit 1
    fi
    # shellcheck disable=SC1090
    source "$env_script"
    default_list=EPOS.LHC-R_FTFP_BERT
else
    default_list=FTFP_BERT
fi

rm -rf "$work_dir"
mkdir -p "$work_dir"
cd "$work_dir"

expect_log() {
    local name=$1
    local pattern=$2
    if ! grep -Fq -- "$pattern" "$name.log"; then
        printf 'Missing log pattern for %s: %s\n' "$name" "$pattern"
        tail -n 80 "$name.log"
        exit 1
    fi
}

reject_log() {
    local name=$1
    local pattern=$2
    if grep -Fq -- "$pattern" "$name.log"; then
        printf 'Unexpected log pattern for %s: %s\n' "$name" "$pattern"
        tail -n 80 "$name.log"
        exit 1
    fi
}

run_case() {
    local name=$1
    local macro=$2
    local physics_list=${3:-}
    local -a args=(--seed 12345)
    local expected_list=$default_list
    if [[ -n "$physics_list" ]]; then
        args+=(--physics-list "$physics_list")
        expected_list=$physics_list
    fi
    args+=(-v "$macro_dir/$macro")

    printf '==> %s\n' "$name"
    if ! "$binary" "${args[@]}" >"$name.log" 2>&1; then
        printf 'MusAirS failed for %s\n' "$name"
        tail -n 80 "$name.log"
        exit 1
    fi
    expect_log "$name" "G4Run 0 completed"
    expect_log "$name" "Reference Physics List $expected_list is built"
    if [[ "$crmc" == ON && "$expected_list" == EPOS.LHC-R* ]]; then
        expect_log "$name" "loaded the inelastic cross-section table"
    fi
}

fail_case() {
    local name=$1
    local macro=$2
    local pattern=$3
    printf '==> %s (expected failure)\n' "$name"
    if "$binary" --seed 12345 -v "$macro_dir/$macro" >"$name.log" 2>&1; then
        printf 'MusAirS unexpectedly succeeded for %s\n' "$name"
        tail -n 80 "$name.log"
        exit 1
    fi
    expect_log "$name" "$pattern"
    if grep -Fq -- "G4Run 0 completed" "$name.log"; then
        printf 'Unexpected run completion for %s\n' "$name"
        tail -n 80 "$name.log"
        exit 1
    fi
}

if [[ "$crmc" == ON ]]; then
    run_case default default.mac
    expect_log default "registered EPOS.LHC-R for 5"

    for physics_list in \
        EPOS.LHC-R_QGSP_BERT \
        EPOS.LHC-R_FTFP_INCLXX \
        EPOS.LHC-R-noHS_FTFP_BERT; do
        run_case "list-${physics_list//./_}" default.mac "$physics_list"
    done

    run_case transition transition-preinit.mac
    expect_log transition "registered EPOS.LHC-R for 5"

    fail_case idle transition-idle-invalid.mac "transition lower edge 600 GeV"
    fail_case preinit-invalid transition-preinit-invalid.mac "transition lower edge 50 GeV"

    run_case bounds transition-bounds.mac
    expect_log bounds "registered EPOS.LHC-R for 5"

    run_case gamma gamma.mac

    run_case reference default.mac FTFP_BERT
    reject_log reference "registered EPOS.LHC-R"

    run_case two-run two-run.mac
    expect_log two-run "G4Run 1 completed"
else
    run_case default default.mac
    reject_log default "registered EPOS.LHC-R"
    run_case reference default.mac FTFP_BERT
    reject_log reference "registered EPOS.LHC-R"
    run_case gamma gamma.mac
    run_case two-run two-run.mac
    expect_log two-run "G4Run 1 completed"
fi

printf 'All simulation regression tests passed.\n'
