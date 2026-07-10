# TrustBoot: Secure Boot Emulator & Attack Simulator

## Overview
This project is a bare-metal embedded system emulator that demonstrates a complete **Secure Boot chain** on an ARM Cortex-M4 architecture. Secure Boot is a critical defense mechanism that ensures a device only executes code cryptographically signed by a trusted entity. Without it, embedded devices (like IoT cameras, automotive ECUs, or medical devices) are highly vulnerable to malicious firmware updates and supply chain attacks.

This repository features a custom FreeRTOS firmware, a cryptographic bootloader utilizing ECDSA P-256 and SHA-256, an automated attacker simulation suite, and a sleek web dashboard to visualize the execution flow and defensive capabilities.

## Architecture

```mermaid
graph TD
    A[Attacker Tool] -->|Corrupt, Strip, or Swap| B(Tampered Firmware)
    O[Original Firmware] -->|Sign| S(Signed Firmware)
    
    S --> C{Bootloader}
    B --> C
    
    C -->|SHA-256 Hash + ECDSA Verify| D{Signature Valid?}
    
    D -->|Yes| E[Jump to Firmware\nFreeRTOS Boot]
    D -->|No| F[Halt Execution\nDefense PASS]
    
    style E fill:#10B981,stroke:#047857,color:white
    style F fill:#EF4444,stroke:#B91C1C,color:white
    style C fill:#3B82F6,stroke:#1D4ED8,color:white
```

## Tech Stack
- **Emulator:** QEMU (`qemu-system-arm`, `mps2-an386`)
- **OS / Runtime:** FreeRTOS (Bare-metal C)
- **Cryptography:** `micro-ecc` (Cortex-M optimized ECDSA), `cryptography` (Python signing)
- **Algorithms:** ECDSA P-256, SHA-256
- **Toolchain:** `arm-none-eabi-gcc`
- **Dashboard:** Node.js, Express, HTML/JS/CSS (Server-Sent Events)

## Quick Start (WSL / Linux)

### 1. Prerequisites
Ensure you have the ARM toolchain, QEMU, Python 3, and Node.js installed:
```bash
sudo apt update
sudo apt install gcc-arm-none-eabi qemu-system-arm python3 python3-pip nodejs npm make
pip3 install cryptography
```

### 2. Build and Sign
Compile the bootloader and firmware, generate the ECDSA keypair, and sign the binary:
```bash
make clean && make all
make keygen
make sign
```

### 3. Automated Attack Simulation
Run the full suite of simulated attacks. The bootloader will verify the signatures and reject tampered images.
```bash
make attack-all
```

### 4. Launch the Web Dashboard
Visualize the boot sequence and attacks in a live dashboard:
```bash
cd dashboard
npm install
npm start
```
Open **`http://localhost:3000`** in your browser.

## Attack Results

When running `make attack-all`, you should see the bootloader successfully detect and reject all malicious modifications:

```text
=====================================================
                ATTACK SUMMARY TABLE                 
=====================================================
Attack Type        | Expected   | Actual     | Defense
-----------------------------------------------------
corrupt            | REJECT     | REJECT     | PASS
strip-sig          | REJECT     | REJECT     | PASS
swap-payload       | REJECT     | REJECT     | PASS
=====================================================
```

See [SECURITY.md](SECURITY.md) for a detailed breakdown of what these attacks simulate in the real world.

## Screenshots

*(Placeholder for dashboard images and terminal outputs)*

- **Dashboard View**: `![Dashboard](screenshots/dashboard.png)`
- **Terminal Execution**: `![Terminal](screenshots/terminal.png)`
