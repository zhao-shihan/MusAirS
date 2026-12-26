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
qgsjet_iii_env=${4:-}
epos_lhc_r_env=${5:-}
script_dir=$(cd "$(dirname "$0")" && pwd)
macro_dir=$script_dir/macros

if [[ "$crmc" == ON ]]; then
    for env_script in "$qgsjet_iii_env" "$epos_lhc_r_env"; do
        if [[ -z "$env_script" || ! -f "$env_script" ]]; then
            printf 'Missing CRMC environment script: %s\n' "$env_script" >&2
            exit 1
        fi
    done
    default_list=QGSJET-III_FTFP_BERT
else
    default_list=FTFP_BERT
fi
physical_cores() {
    local count=''
    if command -v lscpu >/dev/null 2>&1; then
        count=$(lscpu -p=Core,Socket 2>/dev/null | awk -F, '!/^#/ && NF >= 2 { print $1 ":" $2 }' | sort -u | wc -l)
    fi
    if [[ -z "$count" || "$count" -lt 1 ]]; then
        count=$(nproc 2>/dev/null || printf '1')
    fi
    printf '%s\n' "$count"
}
max_jobs=${MUSAIRS_REGRESSION_JOBS:-$(physical_cores)}
if ! [[ "$max_jobs" =~ ^[1-9][0-9]*$ ]]; then
    printf 'MUSAIRS_REGRESSION_JOBS must be a positive integer: %s\n' "$max_jobs" >&2
    exit 1
fi

rm -rf "$work_dir"
mkdir -p "$work_dir"
cd "$work_dir"

regression_status=0
declare -a regression_pids=()
launch() {
    "$@" &
    regression_pids+=("$!")
    if (( ${#regression_pids[@]} >= max_jobs )); then
        local pid="${regression_pids[0]}"
        regression_pids=("${regression_pids[@]:1}")
        wait "$pid" || regression_status=1
    fi
}

finish_cases() {
    local pid
    for pid in "${regression_pids[@]}"; do
        wait "$pid" || regression_status=1
    done
    regression_pids=()
    if (( regression_status != 0 )); then
        printf 'One or more regression cases failed.\n' >&2
        exit 1
    fi
}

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

run_in_env() {
    local env_script=$1
    shift
    if [[ -n "$env_script" ]]; then
        (set -e
         # shellcheck disable=SC1090
         source "$env_script"
         exec "$@")
    else
        "$@"
    fi
}

run_case() {
    local name=$1
    local macro=$2
    local physics_list=${3:-}
    local env_script=${4:-$qgsjet_iii_env}
    local -a args=(--seed 12345)
    local expected_list=$default_list
    if [[ -n "$physics_list" ]]; then
        args+=(--physics-list "$physics_list")
        expected_list=$physics_list
    fi
    args+=(-v "$macro_dir/$macro")

    local case_dir="$work_dir/$name"
    mkdir -p "$case_dir"
    printf '==> %s\n' "$name"
    if ! (cd "$case_dir" && run_in_env "$env_script" "$binary" "${args[@]}") >"$name.log" 2>&1; then
        printf 'MusAirS failed for %s\n' "$name"
        tail -n 80 "$name.log"
        exit 1
    fi
    expect_log "$name" "G4Run 0 completed"
    expect_log "$name" "Physics List $expected_list is built"
    if [[ "$crmc" == ON && ( "$expected_list" == QGSJET-III* || "$expected_list" == EPOS.LHC-R* ) ]]; then
        expect_log "$name" "loaded the inelastic cross-section table"
    fi
    if [[ "$expected_list" == QGSJET-III* ]]; then
        expect_log "$name" "registered QGSJET-III for "
    elif [[ "$expected_list" == EPOS.LHC-R* ]]; then
        expect_log "$name" "registered EPOS.LHC-R for "
    else
        reject_log "$name" "registered "
    fi
}

run_case_two_run() {
    run_case "$@"
    expect_log "$1" "G4Run 1 completed"
}

fail_case() {
    local name=$1
    local macro=$2
    local pattern=$3
    local env_script=${4:-$qgsjet_iii_env}
    local physics_list=${5:-}
    local -a args=(--seed 12345)
    if [[ -n "$physics_list" ]]; then
        args+=(--physics-list "$physics_list")
    fi
    args+=(-v "$macro_dir/$macro")
    local case_dir="$work_dir/$name"
    mkdir -p "$case_dir"
    printf '==> %s (expected failure)\n' "$name"
    if (cd "$case_dir" && run_in_env "$env_script" "$binary" "${args[@]}") >"$name.log" 2>&1; then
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
    launch run_case qgsjet-iii-default default.mac "" "$qgsjet_iii_env"
    for physics_list in \
        QGSJET-III_QGSP_BERT \
        QGSJET-III_FTFP_INCLXX; do
        launch run_case "qgsjet-iii-list-${physics_list//./_}" default.mac "$physics_list" "$qgsjet_iii_env"
    done

    launch run_case qgsjet-iii-transition qgsjet-iii-transition-preinit.mac QGSJET-III_FTFP_BERT "$qgsjet_iii_env"
    launch fail_case qgsjet-iii-idle qgsjet-iii-transition-idle-invalid.mac "transition lower edge 600 GeV" "$qgsjet_iii_env" QGSJET-III_FTFP_BERT
    launch fail_case qgsjet-iii-preinit-invalid qgsjet-iii-transition-preinit-invalid.mac "transition lower edge 25 GeV" "$qgsjet_iii_env" QGSJET-III_FTFP_BERT
    launch run_case qgsjet-iii-bounds qgsjet-iii-transition-bounds.mac QGSJET-III_FTFP_BERT "$qgsjet_iii_env"
    launch run_case qgsjet-iii-gamma gamma.mac QGSJET-III_FTFP_BERT "$qgsjet_iii_env"
    launch run_case_two_run qgsjet-iii-two-run two-run.mac QGSJET-III_FTFP_BERT "$qgsjet_iii_env"

    launch run_case epos-lhc-r-default default.mac EPOS.LHC-R_FTFP_BERT "$epos_lhc_r_env"
    for physics_list in \
        EPOS.LHC-R_QGSP_BERT \
        EPOS.LHC-R_FTFP_INCLXX \
        EPOS.LHC-R-noHS_FTFP_BERT; do
        launch run_case "epos-lhc-r-list-${physics_list//./_}" default.mac "$physics_list" "$epos_lhc_r_env"
    done

    launch run_case epos-lhc-r-transition epos-lhc-r-transition-preinit.mac EPOS.LHC-R_FTFP_BERT "$epos_lhc_r_env"
    launch fail_case epos-lhc-r-idle epos-lhc-r-transition-idle-invalid.mac "transition lower edge 600 GeV" "$epos_lhc_r_env" EPOS.LHC-R_FTFP_BERT
    launch fail_case epos-lhc-r-preinit-invalid epos-lhc-r-transition-preinit-invalid.mac "transition lower edge 25 GeV" "$epos_lhc_r_env" EPOS.LHC-R_FTFP_BERT
    launch run_case epos-lhc-r-bounds epos-lhc-r-transition-bounds.mac EPOS.LHC-R_FTFP_BERT "$epos_lhc_r_env"
    launch run_case epos-lhc-r-gamma gamma.mac EPOS.LHC-R_FTFP_BERT "$epos_lhc_r_env"
    launch run_case_two_run epos-lhc-r-two-run two-run.mac EPOS.LHC-R_FTFP_BERT "$epos_lhc_r_env"

    launch run_case geant4-default default.mac FTFP_BERT
    launch run_case geant4-gamma gamma.mac
else
    launch run_case geant4-default default.mac
    launch run_case geant4-gamma gamma.mac
    launch run_case_two_run geant4-two-run two-run.mac
fi

finish_cases
printf 'All simulation regression tests passed.\n'
