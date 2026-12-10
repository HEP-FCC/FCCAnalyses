#!/usr/bin/env bash
#
# Run a set of examples in test mode and store their outputs under fixed names,
# so that outputs of two builds can be compared with compare_outputs.py:
#
#   tests/scripts/regression_outputs.sh <output dir> [extra example scripts...]
#   python tests/scripts/compare_outputs.py <reference dir> <output dir>
#
# Needs an environment with FCCAnalyses set up (e.g. "source setup.sh") and has
# to be run from the top FCCAnalyses directory.

set -uo pipefail

if [ $# -lt 1 ]; then
  echo "Usage: $0 <output dir> [extra example scripts...]"
  exit 1
fi

OUT_DIR=$(mkdir -p "$1" && cd "$1" && pwd)
shift

# Examples run by fccanalysis, the same as the integration tests
RUN_EXAMPLES=(
  examples/FCCee/higgs/mH-recoil/mumu/analysis_stage1.py
  examples/FCCee/higgs/mH-recoil/ee/analysis_stage1.py
  examples/FCCee/flavour/Bc2TauNu/analysis_B2TauNu_truth.py
  examples/FCCee/test/jet_constituents.py
  examples/FCCee/vertex_lcfiplus/analysis_V0.py
  examples/FCCee/weaver/stage1.py
  examples/data_source/histmaker_source.py
  examples/data_source/stages_source.py
  examples/data_source/analysis_stage1.py
)
# Not included: examples/FCChh/ggHH_bbyy/analysis_stage1.py, which currently
# fails when run by fccanalysis (KeyError: 'unknown' in its __init__).

# Examples run directly by python, the same as the standalone tests
STANDALONE_EXAMPLES=(
  examples/FCCee/fullSim/caloNtupleizer/analysis.py
  examples/data_source/standalone.py
)

N_FAILED=0

run_example() {
  local runner=$1
  local script=$2
  local name
  name=$(echo "${script%.py}" | sed 's|^examples/||; s|/|_|g')
  echo "----> Running ${script}"
  touch "${OUT_DIR}/.marker"
  if [ "${runner}" == "fccanalysis" ]; then
    fccanalysis run "${script}" --test --nevents 100 \
                    -o "${OUT_DIR}/${name}.root" > "${OUT_DIR}/${name}.log" 2>&1
  else
    python "${script}" --test \
           -o "${OUT_DIR}/${name}.root" > "${OUT_DIR}/${name}.log" 2>&1
  fi
  if [ $? -ne 0 ]; then
    echo "      FAILED, see ${OUT_DIR}/${name}.log"
    N_FAILED=$((N_FAILED + 1))
  fi
  # Some examples treat the output as a directory
  if [ -d "${OUT_DIR}/${name}.root" ]; then
    for f in "${OUT_DIR}/${name}.root"/*.root; do
      [ -e "${f}" ] && mv "${f}" "${OUT_DIR}/${name}__$(basename "${f}")"
    done
    rmdir "${OUT_DIR}/${name}.root"
  fi
  # Some examples ignore the output option and write to the working directory
  find . -maxdepth 1 -name '*.root' -newer "${OUT_DIR}/.marker" | \
  while read -r f; do
    mv "${f}" "${OUT_DIR}/${name}__$(basename "${f}")"
  done
  rm -f "${OUT_DIR}/.marker"
}

for script in "${RUN_EXAMPLES[@]}" "$@"; do
  run_example fccanalysis "${script}"
done

for script in "${STANDALONE_EXAMPLES[@]}"; do
  run_example python "${script}"
done

echo "----> Outputs stored in ${OUT_DIR}, ${N_FAILED} example(s) failed"
exit ${N_FAILED}
