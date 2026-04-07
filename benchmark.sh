#!/usr/bin/env bash
# =============================================================================
# benchmark.sh — measures CPP solver performance across a sweep of graph sizes
#
# For each (N, extra_edges, max_weight, seed) combination it:
#   1. Generates a graph                 → captures N, E, M
#   2. Times the solver                  → wall-clock ms
#   3. Runs the checker                  → PASS / FAIL / TLE / CRASH
#   4. Appends one row to the CSV
#
# CSV columns:
#   n, edges, odd_vertices_m, bitmask_states, max_weight,
#   seed, solver_exit, status, time_ms, distance, path_steps
#
# Solver input modes (auto-detected, or forced with --stdin / --file):
#   stdin  — solver reads the graph from stdin:    ./solver < graph.txt
#   file   — solver takes a filename argument:     ./solver graph.txt
#
# Usage:
#   chmod +x benchmark.sh
#   ./benchmark.sh --solver ./main         # auto-detects stdin vs file
#   ./benchmark.sh --solver ./main --stdin # force stdin mode
#   ./benchmark.sh --solver ./main --file  # force file-argument mode
#   ./benchmark.sh -o results.csv          # custom output file
#   ./benchmark.sh -t 30 -r 5             # 30s timeout, 5 seeds per config
#   ./benchmark.sh --no-check              # skip checker (faster)
#
# Requires: generator, checker, solver/main in the same directory or on PATH.
#           python3 must be installed (ships with macOS).
# =============================================================================

set -uo pipefail

# ── Defaults ──────────────────────────────────────────────────────────────────
OUTPUT_CSV="benchmark_results.csv"
TIMEOUT_SEC=60
RUNS_PER_CONFIG=3
RUN_CHECKER=1
SOLVER_BIN=""
INPUT_MODE="auto"   # auto | stdin | file

# ── Argument parsing ──────────────────────────────────────────────────────────
while [[ $# -gt 0 ]]; do
    case "$1" in
        -o|--output)   OUTPUT_CSV="$2";       shift 2 ;;
        -t|--timeout)  TIMEOUT_SEC="$2";      shift 2 ;;
        -r|--runs)     RUNS_PER_CONFIG="$2";  shift 2 ;;
        --no-check)    RUN_CHECKER=0;         shift   ;;
        --solver)      SOLVER_BIN="$2";       shift 2 ;;
        --stdin)       INPUT_MODE="stdin";    shift   ;;
        --file)        INPUT_MODE="file";     shift   ;;
        -h|--help)
            sed -n '2,/^[^#]/p' "$0" | sed '/^[^#]/d; s/^# \{0,1\}//'
            exit 0 ;;
        *) echo "Unknown option: $1" >&2; exit 1 ;;
    esac
done

# ── Locate binaries ───────────────────────────────────────────────────────────
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CALL_DIR="$(pwd)"


find_bin() {
    local name="$1"
    # 1. Exact path given (absolute or ./relative) — resolve from call directory
    if [[ "$name" == /* && -x "$name" ]]; then
        echo "$name"; return
    fi
    if [[ "$name" == ./* && -x "$CALL_DIR/$name" ]]; then
        echo "$CALL_DIR/$name"; return
    fi
    # 2. Bare name — check call directory, then script directory, then PATH
    if   [[ -x "$CALL_DIR/$name"   ]]; then echo "$CALL_DIR/$name"
    elif [[ -x "$SCRIPT_DIR/$name" ]]; then echo "$SCRIPT_DIR/$name"
    elif command -v "$name" &>/dev/null; then command -v "$name"
    else echo ""; fi
}

GENERATOR_BIN="$(find_bin generator)"
CHECKER_BIN="$(find_bin checker)"

if [[ -z "$SOLVER_BIN" ]]; then
    SOLVER_BIN="$(find_bin main)"
    [[ -z "$SOLVER_BIN" ]] && SOLVER_BIN="$(find_bin solver)"
else
    # --solver was explicitly set — still resolve it to a full path
    SOLVER_BIN="$(find_bin "$SOLVER_BIN")"
fi

[[ -z "$GENERATOR_BIN" ]] && { echo "ERROR: 'generator' not found." >&2; exit 1; }
[[ -z "$SOLVER_BIN"    ]] && { echo "ERROR: 'main'/'solver' not found." >&2; exit 1; }
if [[ "$RUN_CHECKER" -eq 1 && -z "$CHECKER_BIN" ]]; then
    echo "WARN: 'checker' not found — skipping correctness checks." >&2
    RUN_CHECKER=0
fi

# ── Auto-detect input mode ────────────────────────────────────────────────────
# Probe: run the solver with /dev/null as stdin and no arguments for 1 second.
# If it exits 0 or produces output → it doesn't need stdin (file mode).
# If it blocks or exits non-zero with nothing on stdout → stdin mode.
if [[ "$INPUT_MODE" == "auto" ]]; then
    PROBE_OUT="$(mktemp /tmp/bench_probe.XXXXXX)"
    PROBE_ERR="$(mktemp /tmp/bench_probe_err.XXXXXX)"

    # Give it a real minimal graph on stdin as the probe
    PROBE_GRAPH="$(mktemp /tmp/bench_probe_graph.XXXXXX)"
    printf '4\n2 1 1 3 1\n2 0 1 2 1\n2 1 1 3 1\n2 2 1 0 1\n' > "$PROBE_GRAPH"

    timeout 3 "$SOLVER_BIN" < "$PROBE_GRAPH" > "$PROBE_OUT" 2>"$PROBE_ERR"
    PROBE_EXIT=$?
    PROBE_LINES=$(wc -l < "$PROBE_OUT" | tr -d ' ')

    timeout 3 "$SOLVER_BIN" "$PROBE_GRAPH" >> "$PROBE_OUT" 2>>"$PROBE_ERR"
    FILE_EXIT=$?
    FILE_LINES=$(wc -l < "$PROBE_OUT" | tr -d ' ')

    rm -f "$PROBE_OUT" "$PROBE_ERR" "$PROBE_GRAPH"

    if [[ $PROBE_EXIT -eq 0 && $PROBE_LINES -ge 2 ]]; then
        INPUT_MODE="stdin"
    elif [[ $FILE_EXIT -eq 0 && $FILE_LINES -ge 2 ]]; then
        INPUT_MODE="file"
    else
        # Default to stdin — the common case when solver reads from cin
        INPUT_MODE="stdin"
    fi
fi

echo "Generator  : $GENERATOR_BIN"
echo "Solver     : $SOLVER_BIN"
echo "Input mode : $INPUT_MODE"
echo "Checker    : ${CHECKER_BIN:-<disabled>}"
echo "Output CSV : $OUTPUT_CSV"
echo "Timeout    : ${TIMEOUT_SEC}s"
echo "Runs/config: $RUNS_PER_CONFIG"
echo ""

# ── Graph configuration matrix ────────────────────────────────────────────────
CONFIGS=(
    "4    1    10"
    "6    2    10"
    "8    4    20"
    "10   5    20"
    "12   6    30"
    "14   8    30"
    "16   10   50"
    "18   12   50"
    "20   15   50"
    "22   18   100"
    "24   20   100"
    "26   22   100"
    "28   25   100"
    "30   28   100"
    "35   35   200"
    "40   45   200"
)

# ── Millisecond timer (macOS + Linux) ─────────────────────────────────────────
ms_now() {
    python3 -c 'import time; print(int(time.perf_counter() * 1000))'
}

# ── run_solver <graph_file> <out_file> <err_file> ─────────────────────────────
# Runs the solver respecting INPUT_MODE. Sets SOLVER_EXIT.
run_solver() {
    local graph_file="$1" out_file="$2" err_file="$3"
    if [[ "$INPUT_MODE" == "file" ]]; then
        timeout "$TIMEOUT_SEC" "$SOLVER_BIN" "$graph_file" \
            > "$out_file" 2>"$err_file"
    else
        timeout "$TIMEOUT_SEC" "$SOLVER_BIN" \
            < "$graph_file" > "$out_file" 2>"$err_file"
    fi
    SOLVER_EXIT=$?
}

# ── Temp files ────────────────────────────────────────────────────────────────
TMP_GRAPH="$(mktemp /tmp/bench_graph.XXXXXX)"
TMP_OUT="$(mktemp   /tmp/bench_out.XXXXXX)"
TMP_ERR="$(mktemp   /tmp/bench_err.XXXXXX)"
TMP_GEN_ERR="$(mktemp /tmp/bench_gen.XXXXXX)"
trap 'rm -f "$TMP_GRAPH" "$TMP_OUT" "$TMP_ERR" "$TMP_GEN_ERR"' EXIT

# ── CSV header ────────────────────────────────────────────────────────────────
printf 'n,edges,odd_vertices_m,bitmask_states,max_weight,seed,solver_exit,status,time_ms,distance,path_steps\n' \
    > "$OUTPUT_CSV"

# ── Counters ──────────────────────────────────────────────────────────────────
total_runs=$(( ${#CONFIGS[@]} * RUNS_PER_CONFIG ))
run_num=0
pass_count=0
fail_count=0
tle_count=0
crash_count=0

# ── Main loop ─────────────────────────────────────────────────────────────────
for config in "${CONFIGS[@]}"; do
    read -r N EXTRA MAX_W <<< "$config"

    for ((run = 0; run < RUNS_PER_CONFIG; run++)); do
        SEED=$(( N * 1000 + EXTRA * 100 + run * 37 + 1 ))
        run_num=$(( run_num + 1 ))

        # 1. Generate graph
        "$GENERATOR_BIN" "$N" "$EXTRA" "$MAX_W" "$SEED" \
            > "$TMP_GRAPH" 2>"$TMP_GEN_ERR" || true

        GEN_LINE="$(cat "$TMP_GEN_ERR")"
        G_N=$(     echo "$GEN_LINE" | sed 's/.*N=\([0-9]*\).*/\1/')
        G_E=$(     echo "$GEN_LINE" | sed 's/.*edges=\([0-9]*\).*/\1/')
        G_M=$(     echo "$GEN_LINE" | sed 's/.*odd_degree_vertices(M)=\([0-9]*\).*/\1/')
        G_EXP=$(   echo "$GEN_LINE" | sed 's/.*bitmask_states=2\^\([0-9]*\).*/\1/')
        G_STATES=$(awk "BEGIN{print 2^${G_EXP}}")

        # 2. Run solver (timed)
        T_START=$(ms_now)
        run_solver "$TMP_GRAPH" "$TMP_OUT" "$TMP_ERR"
        T_END=$(ms_now)
        TIME_MS=$(( T_END - T_START ))

        # 3. Determine status
        if [[ $SOLVER_EXIT -eq 124 ]]; then
            STATUS="TLE"
            DISTANCE="N/A"
            PATH_STEPS="N/A"
            tle_count=$(( tle_count + 1 ))

        elif [[ $SOLVER_EXIT -ne 0 ]]; then
            CRASH_HINT="$(head -1 "$TMP_ERR" 2>/dev/null | tr -d '\n' || true)"
            if [[ $SOLVER_EXIT -eq 127 ]]; then
                CRASH_HINT="binary not found — check path"
            fi
            STATUS="CRASH(exit=${SOLVER_EXIT}${CRASH_HINT:+: ${CRASH_HINT:0:60}})"
            DISTANCE="N/A"
            PATH_STEPS="N/A"
            crash_count=$(( crash_count + 1 ))

        else
            CLEAN="$(grep -v '^[0-9][0-9]* [0-9][0-9]*:[[:space:]]*$' "$TMP_OUT" || true)"
            DISTANCE="$(echo "$CLEAN" \
                | grep -E '^[[:space:]]*[0-9]+[[:space:]]*$' \
                | head -1 \
                | tr -d '[:space:]' || true)"
            PATH_LINE="$(echo "$CLEAN" | grep -E '[0-9]' | tail -1 || true)"
            PATH_STEPS="$(echo "$PATH_LINE" | wc -w | tr -d '[:space:]')"
            PATH_STEPS=$(( PATH_STEPS > 0 ? PATH_STEPS - 1 : 0 ))

            if [[ -z "$DISTANCE" ]]; then
                STATUS="PARSE_ERROR"
                DISTANCE="N/A"
                PATH_STEPS="N/A"
                crash_count=$(( crash_count + 1 ))

            elif [[ "$RUN_CHECKER" -eq 1 ]]; then
                CHECKER_OUT=$("$CHECKER_BIN" "$TMP_GRAPH" "$TMP_OUT" 2>/dev/null || true)
                if echo "$CHECKER_OUT" | grep -q "ALL CHECKS PASSED"; then
                    STATUS="PASS"
                    pass_count=$(( pass_count + 1 ))
                else
                    FAILED=$(echo "$CHECKER_OUT" \
                        | grep '\[FAIL\]' \
                        | sed 's/.*CHECK \([0-9][^)]*\).*/CHECK \1/' \
                        | tr '\n' '|' \
                        | sed 's/|$//')
                    STATUS="FAIL(${FAILED})"
                    fail_count=$(( fail_count + 1 ))
                fi
            else
                STATUS="OK"
                pass_count=$(( pass_count + 1 ))
            fi
        fi

        # 4. Write CSV row
        printf '%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n' \
            "$G_N" "$G_E" "$G_M" "$G_STATES" \
            "$MAX_W" "$SEED" "$SOLVER_EXIT" \
            "$STATUS" "$TIME_MS" "$DISTANCE" "$PATH_STEPS" \
            >> "$OUTPUT_CSV"

        # 5. Progress line
        printf "[%3d/%3d]  N=%-3s  E=%-3s  M=%-3s  %6d ms  %s\n" \
            "$run_num" "$total_runs" \
            "$G_N" "$G_E" "$G_M" \
            "$TIME_MS" "$STATUS"
    done
done

# ── Summary ───────────────────────────────────────────────────────────────────
echo ""
echo "══════════════════════════════════════"
printf " Benchmark complete — %d runs\n" "$total_runs"
echo "══════════════════════════════════════"
printf "  PASS  : %d\n" "$pass_count"
printf "  FAIL  : %d\n" "$fail_count"
printf "  TLE   : %d\n" "$tle_count"
printf "  CRASH : %d\n" "$crash_count"
echo "--------------------------------------"
echo "  Saved : $OUTPUT_CSV"
echo ""

echo "Top 5 slowest runs:"
printf "  %-5s %-6s %-5s %-10s %s\n" "N" "E" "M" "time_ms" "status"
tail -n +2 "$OUTPUT_CSV" \
    | sort -t',' -k9 -rn \
    | head -5 \
    | awk -F',' '{printf "  %-5s %-6s %-5s %-10s %s\n", $1,$2,$3,$9,$8}'
echo ""

# ── Crash diagnosis hint ──────────────────────────────────────────────────────
if [[ $crash_count -gt 0 ]]; then
    echo "── Crash diagnosis ──────────────────────────────────────────────"
    echo "  All runs crashed. Common causes:"
    echo ""
    echo "  1. Solver reads from a FILE ARGUMENT, not stdin."
    echo "     Fix: recompile with a stdin reader, or try --file flag."
    echo "     Quick test:  echo '4\n2 1 1 3 1\n2 0 1 2 1\n2 1 1 3 1\n2 2 1 0 1' | $SOLVER_BIN"
    echo ""
    echo "  2. Solver has the graph hardcoded (no input reading at all)."
    echo "     Fix: add a read_graph() function that reads from cin."
    echo "     See the read_graph() snippet in generator.cpp comments."
    echo ""
    echo "  3. Sanitizer or runtime error on startup (ASAN/UBSAN)."
    echo "     Fix: check stderr of a manual run:"
    echo "     \$GENERATOR_BIN 4 1 10 42 | $SOLVER_BIN"
    echo "-----------------------------------------------------------------"
fi
