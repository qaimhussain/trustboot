#!/usr/bin/env python3
"""
run_attacks.py — Automated Test Orchestrator for Secure Boot Attacks

Runs specified attacks using attacker.py, launches QEMU to execute the
tampered image, captures UART output via a timeout, parses the result,
logs it to logs/attack_results.log, and prints a summary table.
"""

import argparse
import datetime
import os
import subprocess
import sys
from pathlib import Path

LOG_FILE = "logs/attack_results.log"
ATTACK_MODES = ["corrupt", "strip-sig", "swap-payload"]

# Expected result for all tamper attacks is REJECT
EXPECTED_RESULT = "REJECT"

def generate_tampered_image(mode):
    print(f"--- Generating '{mode}' attack image ---")
    cmd = [sys.executable, "scripts/attacker.py", mode]
    result = subprocess.run(cmd, capture_output=True)
    
    out = result.stdout if result.stdout else b""
    if isinstance(out, bytes):
        out = out.decode('utf-8', errors='replace')
        
    err = result.stderr if result.stderr else b""
    if isinstance(err, bytes):
        err = err.decode('utf-8', errors='replace')

    if result.returncode != 0:
        print(f"Failed to generate {mode} image:\n{err}")
        return False
    print(out.strip())
    return True

def run_qemu_and_capture(mode):
    print(f"--- Running QEMU for '{mode}' attack ---")
    
    bootloader_elf = "build/bootloader.elf"
    tampered_bin = f"build/attacks/firmware_{mode}.bin"
    
    if not os.path.exists(bootloader_elf):
        print("ERROR: bootloader.elf not found. Run 'make all' first.")
        return None
    
    if not os.path.exists(tampered_bin):
        print(f"ERROR: {tampered_bin} not found.")
        return None

    cmd = [
        "qemu-system-arm",
        "-M", "mps2-an386",
        "-nographic",
        "-kernel", bootloader_elf,
        "-device", f"loader,file={tampered_bin},addr=0x10000,force-raw=on"
    ]

    output = b""
    try:
        # Run QEMU with a 2-second timeout.
        # It's expected to timeout because the bootloader will either halt or enter an infinite idle loop.
        result = subprocess.run(cmd, capture_output=True, timeout=2)
        output = result.stdout if result.stdout else b""
    except subprocess.TimeoutExpired as e:
        # If it times out, grab the output captured up to the timeout
        output = e.stdout if e.stdout else b""
        
    if isinstance(output, bytes):
        output = output.decode('utf-8', errors='replace')
        
    return output

def parse_result(output):
    """Parses bootloader UART output for ACCEPT or REJECT signatures."""
    if not output:
        return "UNKNOWN (No Output)"
        
    if "Signature INVALID - halting" in output:
        return "REJECT"
    elif "Signature VALID - booting firmware" in output:
        return "ACCEPT"
    else:
        return "UNKNOWN (Not Found)"

def append_to_log(mode, actual, defense):
    Path("logs").mkdir(parents=True, exist_ok=True)
    timestamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    
    # Format: Timestamp | Attack Type | Expected | Actual | Defense
    log_line = f"[{timestamp}] Attack: {mode:<13} | Expected: {EXPECTED_RESULT:<7} | Actual: {actual:<7} | Defense: {defense}\n"
    
    with open(LOG_FILE, "a") as f:
        f.write(log_line)

def execute_attack(mode):
    if not generate_tampered_image(mode):
        return None
        
    output = run_qemu_and_capture(mode)
    if output is None:
        return None
        
    actual_result = parse_result(output)
    defense_status = "PASS" if actual_result == EXPECTED_RESULT else "FAIL"
    
    append_to_log(mode, actual_result, defense_status)
    return (actual_result, defense_status)

def main():
    parser = argparse.ArgumentParser(description="Automated Secure Boot Attack Runner")
    parser.add_argument("mode", choices=ATTACK_MODES + ["all"], help="Attack mode to run, or 'all'")
    args = parser.parse_args()
    
    results = []
    
    modes_to_run = ATTACK_MODES if args.mode == "all" else [args.mode]
    
    for mode in modes_to_run:
        res = execute_attack(mode)
        if res:
            actual, defense = res
            results.append((mode, EXPECTED_RESULT, actual, defense))
            print(f"-> Result: Actual={actual}, Defense={defense}\n")
        else:
            print(f"-> Result: FAILED to run attack\n")
            
    # If 'all', print summary table
    if args.mode == "all" and len(results) == len(ATTACK_MODES):
        print("=====================================================")
        print("                ATTACK SUMMARY TABLE                 ")
        print("=====================================================")
        print(f"{'Attack Type':<18} | {'Expected':<10} | {'Actual':<10} | {'Defense'}")
        print("-" * 53)
        for mode, expected, actual, defense in results:
            print(f"{mode:<18} | {expected:<10} | {actual:<10} | {defense}")
        print("=====================================================\n")

if __name__ == "__main__":
    main()
