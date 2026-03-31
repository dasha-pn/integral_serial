#!/usr/bin/env python3

import sys
import os
import subprocess
import statistics
import argparse
from pathlib import Path

EPSILON = 1e-7
FUNCTIONS = [1, 2, 3]

def run_integration(executable, func_id, config_file):
    result = subprocess.run(
        [str(executable), str(func_id), str(config_file)],
        capture_output=True,
        text=True,
        check=True
    )
    if result.returncode != 0:
            print(f"Error integrating function {func_id}. Return code: {result.returncode}")
            print(f"Stderr: {result.stderr}")
            sys.exit(1)

    lines = result.stdout.strip().split('\n')
    lines = [line.strip() for line in lines if line.strip()]

    try:
        res_val = float(lines[0])
        abs_err = float(lines[1])
        rel_err = float(lines[2])
        time_ms = int(lines[3])
    except ValueError as e:
        print(f"\nFailed to parse output for function {func_id}: {e}")
        sys.exit(1)

    return res_val, abs_err, rel_err, time_ms

def main():
    parser = argparse.ArgumentParser(description="Script for automatic execution of integration functions. Please run from the root folder")
    parser.add_argument("repeats", type=int, help="How many times to repeat integration of each function")
    parser.add_argument("--exec", default="./bin/integrate_serial", help="Specify path to the executable (default: ./bin/integrate_serial). .exe is appended automatically")
    
    args = parser.parse_args()
    
    executable_path = Path(args.exec)
    repeats = args.repeats
    
    if os.name == 'nt' and not executable_path.suffix:
        executable_path = executable_path.with_suffix('.exe')
        
    if not executable_path.exists():
        print(f"Executable '{executable_path}' does not exist.")
        sys.exit(1)

    for func_id in FUNCTIONS:
        config_file = f"./config/func{func_id}.cfg"

        if not os.path.exists(config_file):
            print(f"Config file '{config_file}' not found.")
            sys.exit(1)

        results = []
        
        for _ in range(repeats):
            results.append(run_integration(executable_path, func_id, config_file))

        base_res = results[0][0]
        for idx, r in enumerate(results[1:]):
            if abs(r[0] - base_res) > EPSILON:
                print(f"\nResults mismatch for function {func_id}!")
                print(f"Run 0: {base_res}")
                print(f"Run {idx + 1}: {r['res']}")
                sys.exit(1)

        times = [r[3] for r in results]
        
        min_time = min(times)
        avg_time = statistics.mean(times)
        stdev_time = statistics.stdev(times) if len(times) > 1 else 0.0
        
        final_res = f"{results[-1][0]:.6e}"
        final_abs = min(r[1] for r in results)
        final_rel = min(r[2] for r in results)

        print(final_res, final_abs, final_rel, min_time, avg_time, stdev_time, '', sep='\n')

if __name__ == "__main__":
    main()