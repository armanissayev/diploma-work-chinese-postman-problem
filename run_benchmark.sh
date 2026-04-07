#!/usr/bin/env bash
set -euo pipefail

# Portable benchmark script for this Chinese Postman project.
# It is designed for macOS and Linux.
# It measures:
#   - wall-clock time in milliseconds
#   - peak memory in megabytes
#   - checker status
#   - odd-degree count M and 2^M
#
# Important for THIS project:
#   1) compile the solver only with main.cpp + CPP_bitmasks.cpp
#      because CPP_factorial.cpp defines the same global variables
#      (deg, number_of_vertices) and causes multiple-definition linker errors.
#   2) this solver is exponential in M = number of odd vertices, not in N.
#      So the script filters cases by M after generation.
#
# Usage examples:
#   chmod +x cpp_benchmark_portable.sh
#   ./cpp_benchmark_portable.sh
#   ./cpp_benchmark_portable.sh --runs 100 --timeout 10 --max-odd 18
#   ./cpp_benchmark_portable.sh --solver ./solver --generator ./generator --checker ./checker
#   ./cpp_benchmark_portable.sh --csv my_results.csv

RUNS=10
TIMEOUT_SEC=100
MAX_ODD=50
CSV_FILE="benchmark_results.csv"
SUMMARY_FILE="benchmark_summary.txt"
SOLVER_BIN="./solver"
GENERATOR_BIN="./generator"
CHECKER_BIN="./checker"
REBUILD=1

while [[ $# -gt 0 ]]; do
  case "$1" in
    --runs) RUNS="$2"; shift 2 ;;
    --timeout) TIMEOUT_SEC="$2"; shift 2 ;;
    --max-odd) MAX_ODD="$2"; shift 2 ;;
    --csv) CSV_FILE="$2"; shift 2 ;;
    --summary) SUMMARY_FILE="$2"; shift 2 ;;
    --solver) SOLVER_BIN="$2"; shift 2 ;;
    --generator) GENERATOR_BIN="$2"; shift 2 ;;
    --checker) CHECKER_BIN="$2"; shift 2 ;;
    --no-rebuild) REBUILD=0; shift ;;
    -h|--help)
      sed -n '2,40p' "$0"
      exit 0
      ;;
    *) echo "Unknown option: $1" >&2; exit 1 ;;
  esac
done

ROOT_DIR="$(pwd)"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

if [[ "$REBUILD" -eq 1 ]]; then
  echo "[build] Compiling generator.cpp"
  g++ -O2 -std=c++17 -Wall -Wextra -pedantic generator.cpp -o "$GENERATOR_BIN"

  echo "[build] Compiling checker.cpp"
  g++ -O2 -std=c++17 -Wall -Wextra -pedantic checker.cpp -o "$CHECKER_BIN"

  echo "[build] Compiling solver: main.cpp + CPP_bitmasks.cpp"
  g++ -O2 -std=c++17 -Wall -Wextra -pedantic main.cpp CPP_bitmasks.cpp -o "$SOLVER_BIN"
fi

if [[ ! -x "$GENERATOR_BIN" || ! -x "$CHECKER_BIN" || ! -x "$SOLVER_BIN" ]]; then
  echo "One of the binaries is missing or not executable." >&2
  exit 1
fi

# These profiles are chosen for an exponential-in-M solver.
# N is kept moderate, while graph density varies to change M in practice.
CONFIGS=(
  "8  4  20"
  "10 4  30"
  "10 8  30"
  "14 8  50"
  "14 12 80"
  "16 10 100"
  "16 14 100"

  # N=20 (baseline dense)
  "20 80 150"
  "20 120 150"

  # N=24
  "24 150 200"
  "24 250 200"

  # N=28
  "28 200 250"
  "28 350 250"

  # N=30
  "30 300 300"
  "30 400 300"

  # N=32
  "32 350 350"
  "32 500 350"

  # N=35
  "35 500 400"
  "35 600 400"

  # N=38
  "38 600 450"
  "38 700 450"

  # N=40 (very dense / near-complete)
  "40 700 500"

  "30 0 100"
  "32 1 100"
  "34 2 100"

)

printf 'run_id,n,extra_edges,max_weight,seed,edges,odd_vertices_m,bitmask_states,status,time_ms,memory_mb,declared_cost,path_edges,checker_note\n' > "$CSV_FILE"

PASS_COUNT=0
FAIL_COUNT=0
SKIP_COUNT=0
TLE_COUNT=0
CRASH_COUNT=0
TOTAL_TIME_MS=0
MAX_TIME_MS=0
MAX_MEMORY_MB=0
ACTUAL_RUNS=0

run_id=0

for ((seed = 1; seed <= RUNS; seed++)); do
  for cfg in "${CONFIGS[@]}"; do
    read -r N EXTRA MAX_W <<< "$cfg"
    run_id=$((run_id + 1))

    GRAPH_FILE="$TMP_DIR/graph_${run_id}.txt"
    GEN_ERR_FILE="$TMP_DIR/gen_${run_id}.err"
    SOLVER_OUT_FILE="$TMP_DIR/out_${run_id}.txt"
    SOLVER_ERR_FILE="$TMP_DIR/solver_${run_id}.err"
    CHECKER_FILE="$TMP_DIR/check_${run_id}.txt"
    PERF_FILE="$TMP_DIR/perf_${run_id}.json"

    "$GENERATOR_BIN" "$N" "$EXTRA" "$MAX_W" "$seed" > "$GRAPH_FILE" 2> "$GEN_ERR_FILE"

    GEN_LINE="$(tr '\n' ' ' < "$GEN_ERR_FILE")"
    EDGES="$(echo "$GEN_LINE" | sed -n 's/.*edges=\([0-9][0-9]*\).*/\1/p')"
    M="$(echo "$GEN_LINE" | sed -n 's/.*odd_degree_vertices(M)=\([0-9][0-9]*\).*/\1/p')"
    STATES="$(echo "$GEN_LINE" | sed -n 's/.*bitmask_states=2\^[0-9][0-9]*=\([0-9][0-9]*\).*/\1/p')"

    if [[ -z "$EDGES" || -z "$M" || -z "$STATES" ]]; then
      echo "[fatal] Failed to parse generator stderr:" >&2
      cat "$GEN_ERR_FILE" >&2
      exit 1
    fi

    if (( M > MAX_ODD )); then
      printf '%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%s,%s,%s\n' \
        "$run_id" "$N" "$EXTRA" "$MAX_W" "$seed" "$EDGES" "$M" "$STATES" \
        "SKIPPED_M_TOO_LARGE" "" "" "" "" "M>${MAX_ODD}" >> "$CSV_FILE"
      SKIP_COUNT=$((SKIP_COUNT + 1))
      continue
    fi

    python3 - "$SOLVER_BIN" "$GRAPH_FILE" "$SOLVER_OUT_FILE" "$SOLVER_ERR_FILE" "$TIMEOUT_SEC" <<'PY' > "$PERF_FILE"
import json, os, resource, signal, subprocess, sys, time
solver, graph_file, out_file, err_file, timeout_sec = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], float(sys.argv[5])
start = time.perf_counter()
with open(graph_file, 'rb') as fin, open(out_file, 'wb') as fout, open(err_file, 'wb') as ferr:
    try:
        p = subprocess.Popen([solver], stdin=fin, stdout=fout, stderr=ferr)
        p.wait(timeout=timeout_sec)
        timed_out = False
        returncode = p.returncode
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
        timed_out = True
        returncode = 124
elapsed_ms = int(round((time.perf_counter() - start) * 1000))
ru = resource.getrusage(resource.RUSAGE_CHILDREN)
peak = ru.ru_maxrss
# Linux reports KB, macOS reports bytes.
if sys.platform == 'darwin':
    memory_mb = peak / (1024.0 * 1024.0)
else:
    memory_mb = peak / 1024.0
print(json.dumps({
    'returncode': returncode,
    'timed_out': timed_out,
    'time_ms': elapsed_ms,
    'memory_mb': round(memory_mb, 3),
}))
PY

    RETURN_CODE="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["returncode"])' "$PERF_FILE")"
    TIME_MS="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["time_ms"])' "$PERF_FILE")"
    MEMORY_MB="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["memory_mb"])' "$PERF_FILE")"

    TOTAL_TIME_MS=$((TOTAL_TIME_MS + TIME_MS))
    (( TIME_MS > MAX_TIME_MS )) && MAX_TIME_MS=$TIME_MS
    python3 - <<PY >/dev/null
mx = float("$MAX_MEMORY_MB")
cur = float("$MEMORY_MB")
print(cur if cur > mx else mx)
PY
    MAX_MEMORY_MB="$(python3 - <<PY
mx = float("$MAX_MEMORY_MB")
cur = float("$MEMORY_MB")
print(cur if cur > mx else mx)
PY
)"
    ACTUAL_RUNS=$((ACTUAL_RUNS + 1))

    STATUS=""
    DECLARED_COST=""
    PATH_EDGES=""
    CHECKER_NOTE=""

    if [[ "$RETURN_CODE" == "124" ]]; then
      STATUS="TLE"
      TLE_COUNT=$((TLE_COUNT + 1))
    elif [[ "$RETURN_CODE" != "0" ]]; then
      STATUS="CRASH"
      CRASH_COUNT=$((CRASH_COUNT + 1))
      CHECKER_NOTE="$(head -n 1 "$SOLVER_ERR_FILE" | tr ',' ';')"
    else
      DECLARED_COST="$(grep -E '^[[:space:]]*[0-9]+[[:space:]]*$' "$SOLVER_OUT_FILE" | head -n 1 | tr -d '[:space:]' || true)"
      PATH_LINE="$(grep -E '[0-9]' "$SOLVER_OUT_FILE" | tail -n 1 || true)"
      if [[ -n "$PATH_LINE" ]]; then
        WORDS="$(echo "$PATH_LINE" | wc -w | tr -d ' ')"
        PATH_EDGES=$((WORDS > 0 ? WORDS - 1 : 0))
      else
        PATH_EDGES=""
      fi

      "$CHECKER_BIN" "$GRAPH_FILE" "$SOLVER_OUT_FILE" > "$CHECKER_FILE" 2>&1 || true

      if grep -q 'ALL CHECKS PASSED' "$CHECKER_FILE"; then
        STATUS="PASS"
        PASS_COUNT=$((PASS_COUNT + 1))
      else
        STATUS="FAIL"
        FAIL_COUNT=$((FAIL_COUNT + 1))
        CHECKER_NOTE="$(grep -E '\[FAIL\]|\[WARN\]|optimal|disconnected|parse' "$CHECKER_FILE" | head -n 3 | tr '\n' ' ' | tr ',' ';')"
      fi
    fi

    printf '%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%s,%s,%s\n' \
      "$run_id" "$N" "$EXTRA" "$MAX_W" "$seed" "$EDGES" "$M" "$STATES" \
      "$STATUS" "$TIME_MS" "$MEMORY_MB" "${DECLARED_COST:-}" "${PATH_EDGES:-}" "${CHECKER_NOTE:-}" >> "$CSV_FILE"

    printf '[%4d] N=%-2d extra=%-2d seed=%-3d M=%-2d states=%-8s status=%-6s time=%4sms mem=%8sMB\n' \
      "$run_id" "$N" "$EXTRA" "$seed" "$M" "$STATES" "$STATUS" "$TIME_MS" "$MEMORY_MB"
  done
done

AVG_TIME_MS="0"
if (( ACTUAL_RUNS > 0 )); then
  AVG_TIME_MS=$((TOTAL_TIME_MS / ACTUAL_RUNS))
fi

{
  echo "Chinese Postman benchmark summary"
  echo "Root directory: $ROOT_DIR"
  echo "Runs requested per config: $RUNS"
  echo "Configs: ${#CONFIGS[@]}"
  echo "Max allowed odd vertices M: $MAX_ODD"
  echo "Timeout per test: ${TIMEOUT_SEC}s"
  echo
  echo "Executed cases : $ACTUAL_RUNS"
  echo "Passed         : $PASS_COUNT"
  echo "Failed         : $FAIL_COUNT"
  echo "Skipped        : $SKIP_COUNT"
  echo "TLE            : $TLE_COUNT"
  echo "Crash          : $CRASH_COUNT"
  echo
  echo "Average time   : ${AVG_TIME_MS} ms"
  echo "Max time       : ${MAX_TIME_MS} ms"
  echo "Max memory     : ${MAX_MEMORY_MB} MB"
  echo
  echo "CSV saved to   : $CSV_FILE"
} | tee "$SUMMARY_FILE"
