#!/bin/bash

set -u

GENERATOR="./generator"
BENCHMARK="./benchmark"

REPEATS=3
TIMEOUT_SEC=30

RESULT_DIR="benchmark_results"
INPUT_DIR="$RESULT_DIR/inputs"
LOG_DIR="$RESULT_DIR/logs"
CSV_FILE="$RESULT_DIR/results.csv"

mkdir -p "$INPUT_DIR"
mkdir -p "$LOG_DIR"

if [ ! -x "$GENERATOR" ]; then
    echo "Error: generator executable not found: $GENERATOR"
    echo "Compile it first:"
    echo "  g++ -O2 -std=c++17 generator.cpp -o generator"
    exit 1
fi

if [ ! -x "$BENCHMARK" ]; then
    echo "Error: benchmark executable not found: $BENCHMARK"
    echo "Compile it first."
    exit 1
fi

echo "test_id,n,extra_edges,max_weight,seed,target_odd,actual_odd,status,correctness,bitmask_avg_ms,blossom_avg_ms,time_ratio,input_file,log_file" > "$CSV_FILE"

# Format:
# N EXTRA_EDGES MAX_WEIGHT TARGET_ODD
#
# These configurations are selected to test:
# 1. small correctness cases
# 2. sparse graphs
# 3. medium-density graphs
# 4. dense graphs
# 5. exponential stress by increasing M

CONFIGS=(
    # Small correctness tests
    "8 4 20 2"
    "10 6 30 4"
    "12 8 30 6"
    "14 10 50 6"

    # Sparse realistic graphs
    "16 8 50 6"
    "18 10 80 8"
    "20 12 80 8"
    "22 14 100 10"
    "24 16 100 10"
    "26 18 120 12"

    # Medium-density graphs
    "18 25 100 8"
    "20 30 100 8"
    "22 35 120 10"
    "24 40 120 10"
    "26 50 150 12"
    "28 60 150 12"

    # Dense graphs
    "18 45 150 8"
    "20 70 150 8"
    "22 90 200 10"
    "24 110 200 10"
    "26 140 250 12"
    "28 170 250 12"

    # Stress tests for larger M
    "24 40 150 14"
    "26 45 150 16"
    "28 50 200 16"
    "30 60 200 18"
)

BASE_SEEDS=(101 202 303 404 505)

test_id=0
passed=0
failed=0
timeouts=0
generation_failed=0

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

extract_field() {
    local pattern="$1"
    local file="$2"

    grep "$pattern" "$file" | head -n 1 | awk -F: '{gsub(/^ +| +$/, "", $2); print $2}'
}

extract_avg_time() {
    local solver_name="$1"
    local file="$2"

    awk -v solver="$solver_name" '
        $0 ~ "========== " solver " ==========" {
            inside = 1
            next
        }

        /^==========/ && inside == 1 {
            inside = 0
        }

        inside == 1 && /Average time:/ {
            print $(NF - 1)
            exit
        }
    ' "$file"
}

extract_correctness() {
    local file="$1"

    grep "Correctness verdict:" "$file" | head -n 1 | awk -F: '{gsub(/^ +| +$/, "", $2); print $2}'
}

extract_ratio() {
    local file="$1"

    grep "BitmasksCPP / BlossomCPP time ratio:" "$file" | head -n 1 | awk -F: '{gsub(/^ +| +$/, "", $2); print $2}'
}

echo "Starting stress benchmark..."
echo "Repeats per test: $REPEATS"
echo "Timeout per test: $TIMEOUT_SEC seconds"
echo "Results directory: $RESULT_DIR"
echo

for config in "${CONFIGS[@]}"; do
    read -r N EXTRA MAXW TARGET_ODD <<< "$config"

    for base_seed in "${BASE_SEEDS[@]}"; do
        test_id=$((test_id + 1))
        seed=$((base_seed + test_id * 17))

        input_file="$INPUT_DIR/test_${test_id}.txt"
        gen_err_file="$LOG_DIR/test_${test_id}_generator.err"
        log_file="$LOG_DIR/test_${test_id}.log"
        err_file="$LOG_DIR/test_${test_id}.err"

        echo "[$test_id] N=$N extra=$EXTRA W=$MAXW target_odd=$TARGET_ODD seed=$seed"

        if ! "$GENERATOR" "$N" "$EXTRA" "$MAXW" "$seed" "$TARGET_ODD" > "$input_file" 2> "$gen_err_file"; then
            echo "  Generation failed"

            echo "$test_id,$N,$EXTRA,$MAXW,$seed,$TARGET_ODD,NA,GENERATION_FAILED,NA,NA,NA,NA,$input_file,$gen_err_file" >> "$CSV_FILE"

            generation_failed=$((generation_failed + 1))
            continue
        fi

        run_with_timeout "$TIMEOUT_SEC" "$BENCHMARK" "$REPEATS" "$input_file" "$log_file" "$err_file"
        exit_code=$?

        actual_odd=$(extract_field "Odd-degree vertices M:" "$log_file")
        correctness=$(extract_correctness "$log_file")
        bitmask_avg=$(extract_avg_time "BitmasksCPP" "$log_file")
        blossom_avg=$(extract_avg_time "BlossomCPP" "$log_file")
        ratio=$(extract_ratio "$log_file")

        if [ -z "$actual_odd" ]; then actual_odd="NA"; fi
        if [ -z "$correctness" ]; then correctness="NA"; fi
        if [ -z "$bitmask_avg" ]; then bitmask_avg="NA"; fi
        if [ -z "$blossom_avg" ]; then blossom_avg="NA"; fi
        if [ -z "$ratio" ]; then ratio="NA"; fi

        if [ "$exit_code" -eq 124 ]; then
            status="TIMEOUT"
            timeouts=$((timeouts + 1))
            echo "  Timeout"
        elif [ "$exit_code" -ne 0 ]; then
            status="RUNTIME_ERROR"
            failed=$((failed + 1))
            echo "  Runtime error"
        elif [ "$correctness" = "PASS" ]; then
            status="OK"
            passed=$((passed + 1))
            echo "  OK | Bitmask=${bitmask_avg} ms | Blossom=${blossom_avg} ms | ratio=${ratio}"
        else
            status="WRONG_ANSWER"
            failed=$((failed + 1))
            echo "  Wrong answer"
        fi

        echo "$test_id,$N,$EXTRA,$MAXW,$seed,$TARGET_ODD,$actual_odd,$status,$correctness,$bitmask_avg,$blossom_avg,$ratio,$input_file,$log_file" >> "$CSV_FILE"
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