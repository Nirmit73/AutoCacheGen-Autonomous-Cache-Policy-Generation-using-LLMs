#!/bin/bash

# Paths
work_dir="<your-ChampSim-directory>"
ex_dir="$work_dir/example"
trace_dir="$work_dir/trace_dir"
trace="$trace_dir/mcf_250B.trace_dir.gz"

cand_ID="$1"  

if [ -z "$cand_ID" ]; then
    echo "Error: Candidate ID not provided."
    exit 1
fi

cd "$ex_dir" || { echo "Failed to cd into $ex_dir"; exit 1; }

src_file="candidate${cand_ID}.cc"
out_file="candidate${cand_ID}"

echo "Compiling $src_file..."
g++ -Wall --std=c++11 -o "$out_file" "$src_file" ../lib/config1.a
if [ $? -ne 0 ]; then
    echo "Compilation failed for $src_file!"
    exit 1
fi

echo "Running $out_file simulation..."
./"$out_file" -warmup_instructions 1000000 -simulation_instructions 10000000 -trace_dirs "$trace" > "simulation_output${cand_ID}.txt"
if [ $? -ne 0 ]; then
    echo "Simulation failed for $out_file!"
    exit 2
fi

echo "Simulation for candidate${cand_ID} completed!"
