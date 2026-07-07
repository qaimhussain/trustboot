#!/usr/bin/env python3
"""
attacker.py — Attacker Simulation CLI Tool

Simulates three types of attacks against a signed firmware image:
  1. corrupt: Flips a random byte in the firmware payload.
  2. strip-sig: Zeroes out the ECDSA signature in the header.
  3. swap-payload: Keeps the valid header/signature but XORs the payload
     (simulating a completely different payload that mismatches the signature).

Outputs the tampered binaries to build/attacks/.
"""

import argparse
import os
import random
from pathlib import Path

HEADER_SIZE = 512

def load_image(filepath):
    path = Path(filepath)
    if not path.exists():
        raise FileNotFoundError(f"Input file not found: {filepath}")
    with open(path, "rb") as f:
        return bytearray(f.read())

def save_image(data, filepath):
    path = Path(filepath)
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    print(f"[attacker] Saved tampered image to: {filepath}")

def attack_corrupt(data):
    """Flips a random byte in the firmware payload."""
    if len(data) <= HEADER_SIZE:
        raise ValueError("Image has no payload to corrupt.")
    
    target_idx = random.randint(HEADER_SIZE, len(data) - 1)
    # XOR with 0xFF to guarantee the byte changes
    original = data[target_idx]
    data[target_idx] ^= 0xFF
    print(f"[attacker] Mode: corrupt -> Flipped byte at offset {target_idx} (0x{original:02X} -> 0x{data[target_idx]:02X})")
    return data

def attack_strip_sig(data):
    """Zeroes out the 64-byte signature field (offset 16-80)."""
    if len(data) < 80:
        raise ValueError("Image too small to contain a signature.")
    
    # ECDSA signature is at offset 16, length 64
    data[16:80] = b'\x00' * 64
    print("[attacker] Mode: strip-sig -> Zeroed out 64-byte signature at offset 16")
    return data

def attack_swap_payload(data):
    """XORs the entire payload to simulate different code with a valid signature."""
    if len(data) <= HEADER_SIZE:
        raise ValueError("Image has no payload to swap.")
    
    for i in range(HEADER_SIZE, len(data)):
        data[i] ^= 0xFF
    print(f"[attacker] Mode: swap-payload -> Modified {len(data) - HEADER_SIZE} bytes of payload while retaining valid header/signature")
    return data

def main():
    parser = argparse.ArgumentParser(description="Secure Boot Attacker Simulation")
    parser.add_argument("mode", choices=["corrupt", "strip-sig", "swap-payload"], help="Attack mode to run")
    parser.add_argument("--input", default="build/firmware_signed.bin", help="Path to signed firmware (default: build/firmware_signed.bin)")
    parser.add_argument("--outdir", default="build/attacks", help="Output directory for tampered files (default: build/attacks)")

    args = parser.parse_args()

    try:
        data = load_image(args.input)
        
        if args.mode == "corrupt":
            data = attack_corrupt(data)
        elif args.mode == "strip-sig":
            data = attack_strip_sig(data)
        elif args.mode == "swap-payload":
            data = attack_swap_payload(data)
            
        output_file = os.path.join(args.outdir, f"firmware_{args.mode}.bin")
        save_image(data, output_file)
    except Exception as e:
        print(f"ERROR: {e}")
        exit(1)

if __name__ == "__main__":
    main()
