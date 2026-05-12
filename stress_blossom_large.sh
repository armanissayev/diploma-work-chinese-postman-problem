#!/bin/bash

set -u

GENERATOR="./generator"
BENCHMARK="./benchmark_blossom"

RESULT_DIR="blossom_upper_results"
INPUT_DIR="$RESULT_DIR/inputs"
LOG_DIR="$RESULT_DIR/logs"
CSV_FILE="$RESULT_DIR/results.csv"

mkdir -p "$INPUT_DIR"
mkdir -p "$LOG_DIR"

REPEATS=1
TIMEOUT_SEC=600
MAX_CONSECUTIVE_TIMEOUTS=5

if [ ! -x "$GENERATOR" ]; then
    echo "Error: generator executable not found: $GENERATOR"
    echo "Compile it first:"
    echo "  g++ -O2 -std=c++17 generator.cpp -o generator"
    exit 1
fi

if [ ! -x "$BENCHMARK" ]; then
    echo "Error: benchmark executable not found: $BENCHMARK"
    echo "Compile it first:"
    echo "  g++ -O2 -std=c++17 -I. -Iblossom5 benchmark_blossom.cpp CPP_solutions/CPP_blossom.cpp \$(find blossom5 -name \"*.cpp\") -o benchmark_blossom"
    exit 1
fi

echo "test_id,n,target_density,extra_edges,total_edges,max_weight,seed,actual_odd,actual_density,status,answer_distance,extra_cost,path_edges,avg_ms,min_ms,max_ms,peak_memory_kb,input_file,log_file" > "$CSV_FILE"

run_with_timeout() {
    local timeout_sec="$1"
    local benchmark="$2"
    local repeats="$3"
    local input_file="$4"
    local log_file="$5"
    local err_file="$6"

    python3 - "$timeout_sec" "$benchmark" "$repeats" "$input_file" "$log_file" "$err_file" << 'PY'
import sys
import subprocess

timeout_sec = int(sys.argv[1])
benchmark = sys.argv[2]
repeats = sys.argv[3]
input_file = sys.argv[4]
log_file = sys.argv[5]
err_file = sys.argv[6]

try:
    with open(input_file, "rb") as fin, open(log_file, "wb") as fout, open(err_file, "wb") as ferr:
        completed = subprocess.run(
            [benchmark, repeats],
            stdin=fin,
            stdout=fout,
            stderr=ferr,
            timeout=timeout_sec
        )
    sys.exit(completed.returncode)
except subprocess.TimeoutExpired:
    with open(err_file, "ab") as ferr:
        ferr.write(b"\nTIMEOUT\n")
    sys.exit(124)
PY
}

get_value() {
    local key="$1"
    local file="$2"

    grep "^${key}," "$file" | head -n 1 | cut -d',' -f2-
}

compute_extra_edges() {
    local n="$1"
    local density="$2"

    python3 - "$n" "$density" << 'PY'
import sys

n = int(sys.argv[1])
density = float(sys.argv[2])

max_edges = n * (n - 1) // 2
target_edges = int(round(max_edges * density))

tree_edges = n - 1
extra_edges = max(0, target_edges - tree_edges)

print(extra_edges)
PY
}

# Format:
# N DENSITY MAX_WEIGHT
#
# Density means:
# 0.05 = 5% of complete graph edges
# 0.25 = 25%
# 0.50 = 50%
# 0.80 = 80%

CONFIGS=(
    # Phase 1: larger sparse graphs
    "250 0.05 1000"
    "300 0.05 1000"
    "400 0.05 1500"
    "500 0.05 1500"
    "600 0.05 2000"
    "700 0.05 2000"
    "800 0.05 2500"
    "900 0.05 2500"
    "1000 0.05 3000"

    # Phase 2: medium-density graphs
    "250 0.15 1000"
    "300 0.15 1000"
    "400 0.15 1500"
    "500 0.15 1500"
    "600 0.15 2000"
    "700 0.15 2000"
    "800 0.15 2500"

    # Phase 3: dense graphs
    "250 0.35 1000"
    "300 0.35 1000"
    "400 0.35 1500"
    "500 0.35 1500"
    "600 0.35 2000"
    "700 0.35 2500"

    # Phase 4: very dense graphs
    "250 0.60 1000"
    "300 0.60 1000"
    "400 0.60 1500"
    "500 0.60 2000"
    "600 0.60 2500"

    # Phase 5: extreme density
    "250 0.80 1000"
    "300 0.80 1500"
    "400 0.80 2000"
    "500 0.80 2500"
)

SEEDS=(101 202 303)

test_id=0
passed=0
failed=0
timeouts=0
generation_failed=0
consecutive_timeouts=0

echo "Starting BlossomCPP upper-limit benchmark..."
echo "Repeats per test: $REPEATS"
echo "Timeout per test: $TIMEOUT_SEC seconds"
echo "CSV file: $CSV_FILE"
echo

for config in "${CONFIGS[@]}"; do
    read -r N DENSITY MAXW <<< "$config"

    EXTRA=$(compute_extra_edges "$N" "$DENSITY")

    for base_seed in "${SEEDS[@]}"; do
        test_id=$((test_id + 1))
        seed=$((base_seed + test_id * 1009))

        input_file="$INPUT_DIR/test_${test_id}.txt"
        gen_err_file="$LOG_DIR/test_${test_id}_generator.err"
        log_file="$LOG_DIR/test_${test_id}.log"
        err_file="$LOG_DIR/test_${test_id}.err"

        echo "[$test_id] N=$N density=$DENSITY extra=$EXTRA W=$MAXW seed=$seed"

        # No target_odd is passed.
        # This avoids generation bottlenecks on large dense graphs.
        if ! "$GENERATOR" "$N" "$EXTRA" "$MAXW" "$seed" > "$input_file" 2> "$gen_err_file"; then
            echo "  Generation failed"

            echo "$test_id,$N,$DENSITY,$EXTRA,NA,$MAXW,$seed,NA,NA,GENERATION_FAILED,NA,NA,NA,NA,NA,NA,NA,$input_file,$gen_err_file" >> "$CSV_FILE"

            generation_failed=$((generation_failed + 1))
            continue
        fi

        run_with_timeout "$TIMEOUT_SEC" "$BENCHMARK" "$REPEATS" "$input_file" "$log_file" "$err_file"
        exit_code=$?

        status=$(get_value "STATUS" "$log_file")
        total_edges=$(get_value "M" "$log_file")
        actual_odd=$(get_value "ODD_VERTICES" "$log_file")
        actual_density=$(get_value "DENSITY" "$log_file")
        answer_distance=$(get_value "ANSWER_DISTANCE" "$log_file")
        extra_cost=$(get_value "EXTRA_COST" "$log_file")
        path_edges=$(get_value "PATH_EDGE_TRAVERSALS" "$log_file")
        avg_ms=$(get_value "AVG_MS" "$log_file")
        min_ms=$(get_value "MIN_MS" "$log_file")
        max_ms=$(get_value "MAX_MS" "$log_file")
        peak_memory_kb=$(get_value "PEAK_MEMORY_KB" "$log_file")

        if [ -z "$status" ]; then status="NA"; fi
        if [ -z "$total_edges" ]; then total_edges="NA"; fi
        if [ -z "$actual_odd" ]; then actual_odd="NA"; fi
        if [ -z "$actual_density" ]; then actual_density="NA"; fi
        if [ -z "$answer_distance" ]; then answer_distance="NA"; fi
        if [ -z "$extra_cost" ]; then extra_cost="NA"; fi
        if [ -z "$path_edges" ]; then path_edges="NA"; fi
        if [ -z "$avg_ms" ]; then avg_ms="NA"; fi
        if [ -z "$min_ms" ]; then min_ms="NA"; fi
        if [ -z "$max_ms" ]; then max_ms="NA"; fi
        if [ -z "$peak_memory_kb" ]; then peak_memory_kb="NA"; fi

        if [ "$exit_code" -eq 124 ]; then
            final_status="TIMEOUT"
            timeouts=$((timeouts + 1))
            consecutive_timeouts=$((consecutive_timeouts + 1))

            echo "  Timeout"

            if [ "$consecutive_timeouts" -ge "$MAX_CONSECUTIVE_TIMEOUTS" ]; then
                echo
                echo "Stopped early after $MAX_CONSECUTIVE_TIMEOUTS consecutive timeouts."
                echo "This probably means the upper practical limit has been reached."
                echo
                echo "$test_id,$N,$DENSITY,$EXTRA,$total_edges,$MAXW,$seed,$actual_odd,$actual_density,$final_status,$answer_distance,$extra_cost,$path_edges,$avg_ms,$min_ms,$max_ms,$peak_memory_kb,$input_file,$log_file" >> "$CSV_FILE"
                break 2
            fi

        elif [ "$exit_code" -ne 0 ]; then
            final_status="RUNTIME_ERROR_OR_INVALID"
            failed=$((failed + 1))
            consecutive_timeouts=0

            echo "  Failed: $status"

        elif [ "$status" = "OK" ]; then
            final_status="OK"
            passed=$((passed + 1))
            consecutive_timeouts=0

            echo "  OK | M=$actual_odd | density=$actual_density | avg=${avg_ms} ms | memory=${peak_memory_kb} KB"

        else
            final_status="$status"
            failed=$((failed + 1))
            consecutive_timeouts=0

            echo "  Failed: $status"
        fi

        echo "$test_id,$N,$DENSITY,$EXTRA,$total_edges,$MAXW,$seed,$actual_odd,$actual_density,$final_status,$answer_distance,$extra_cost,$path_edges,$avg_ms,$min_ms,$max_ms,$peak_memory_kb,$input_file,$log_file" >> "$CSV_FILE"
    done
done

echo
echo "========== SUMMARY =========="
echo "Total tests:        $test_id"
echo "Passed:             $passed"
echo "Failed:             $failed"
echo "Timeouts:           $timeouts"
echo "Generation failed:  $generation_failed"
echo "CSV file:           $CSV_FILE"
echo "Logs directory:     $LOG_DIR"