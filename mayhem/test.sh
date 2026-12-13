#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's own GoogleTest suites (tests/src), built by build.sh with normal flags in mayhem/build-test:
# Base, App, zipios++, Mesh, Points, Part, CAM, Material, Sketcher and PartDesign. Each runner writes a
# gtest JSON report, whose "tests" count includes the disabled tests: CTRF passed = tests - failures -
# disabled, failed = failures, skipped = disabled. A runner that is missing, or exits without writing
# its report, counts as one failed test. No test is excluded. Not built (see build.sh): the Gui suite.
T="$SRC/mayhem/build-test"
SUITES="Base App Zipios Mesh Points Part CAM Material Sketcher PartDesign"
declare -A FILTER=()
declare -A EXCLUDED=()

# The App-based suites run App::Application::init, which needs writable user/config/cache dirs, and
# some suites write scratch files into the working directory.
WORK=$(mktemp -d "${TMPDIR:-/tmp}/freecad-tests.XXXXXX")
export HOME="$WORK/home" FREECAD_USER_HOME="$WORK/home" XDG_CONFIG_HOME="$WORK/config" \
  XDG_DATA_HOME="$WORK/data" XDG_CACHE_HOME="$WORK/cache"
mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"

passed=0; failed=0; skipped=0
for s in $SUITES; do
  exe="$T/tests/${s}_tests_run"; json="$WORK/$s.json"
  if [ ! -x "$exe" ]; then
    echo "FAIL: missing $exe — run mayhem/build.sh first" >&2
    failed=$((failed + 1)); continue
  fi
  args=(--gtest_output="json:$json")
  [ -n "${FILTER[$s]:-}" ] && args+=(--gtest_filter="${FILTER[$s]}")
  (cd "$WORK" && "$exe" "${args[@]}") > "$WORK/$s.log" 2>&1
  rc=$?
  if [ ! -s "$json" ]; then
    echo "FAIL: $s suite (exit $rc) wrote no gtest report" >&2; tail -20 "$WORK/$s.log" >&2
    failed=$((failed + 1)); continue
  fi
  read -r t f d < <(python3 -c 'import json,sys; r=json.load(open(sys.argv[1])); print(r["tests"], r["failures"]+r.get("errors",0), r.get("disabled",0))' "$json")
  ex=${EXCLUDED[$s]:-0}
  echo "$s: $t run, $f failed, $d disabled, $ex excluded (exit $rc)"
  grep -E '^\[  FAILED  \] [A-Za-z0-9_/]+\.[A-Za-z0-9_/]+ \(' "$WORK/$s.log" >&2 || true
  # A runner that crashes after writing a clean report still fails.
  if [ "$f" -eq 0 ] && [ "$rc" -ne 0 ]; then f=1; fi
  passed=$((passed + t - f - d)); failed=$((failed + f)); skipped=$((skipped + d + ex))
done
emit_ctrf "gtest" "$passed" "$failed" "$skipped"
