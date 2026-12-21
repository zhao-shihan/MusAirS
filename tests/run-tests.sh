#!/usr/bin/env bash

set -euo pipefail

binary_dir=$(cd "$(dirname "${1:?}")" && pwd)
binary=$binary_dir/$(basename "${1:?}")
crmc=${2:?}
work_dir=${3:?}
case $work_dir in
    /*) ;;
    *) work_dir=$PWD/$work_dir ;;
esac
script_dir=$(cd "$(dirname "$0")" && pwd)
macro_dir=$script_dir/macros

if [[ "$crmc" == ON ]]; then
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
}

if [[ "$crmc" == ON ]]; then
    run_case default default.mac
    expect_log default "registered EPOS.LHC-R for 5"

    for physics_list in \
        EPOS.LHC-R_FTFP_BERT \
        EPOS.LHC-R_QGSP_BERT \
        EPOS.LHC-R_FTFQGSP_BERT \
        EPOS.LHC-R_FTFP_INCLXX \
        EPOS.LHC-R_QGSP_INCLXX \
        EPOS.LHC-R-noHadResc_FTFP_BERT \
        EPOS.LHC-R-noHadResc_QGSP_BERT \
        EPOS.LHC-R-noHadResc_FTFQGSP_BERT \
        EPOS.LHC-R-noHadResc_FTFP_INCLXX \
        EPOS.LHC-R-noHadResc_QGSP_INCLXX; do
        run_case "list-${physics_list//./_}" default.mac "$physics_list"
    done

    run_case transition transition-preinit.mac
    expect_log transition "registered EPOS.LHC-R for 5"

    run_case idle transition-idle-invalid.mac
    expect_log idle "transition lower edge 600 GeV"

    run_case bounds transition-bounds.mac
    expect_log bounds "transition lower edge 1 GeV"
    expect_log bounds "transition upper edge 1e+06 GeV"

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
