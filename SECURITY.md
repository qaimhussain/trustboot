# Security Analysis & Real-World Context

This document explains the simulated attack vectors in this repository and contextualizes them against historical, real-world security breaches.

## Attack Vectors Simulated

### 1. Corrupt Bytes (`attack-corrupt`)
**What it does:** Flips a random byte in the firmware payload.
**What it simulates:** 
- **Environmental Corruption:** Flash memory wear, cosmic ray bit flips, or transmission noise during an over-the-air (OTA) update.
- **Blind Fault Injection:** An attacker attempting a glitching attack to bypass security checks.
**Defense Mechanism:** The SHA-256 hash calculated by the bootloader will not match the hash signed by the ECDSA signature. The verification fails, preventing the execution of unpredictable or malicious code.

### 2. Strip Signature (`attack-strip-sig`)
**What it does:** Zeroes out the 64-byte ECDSA signature in the binary header.
**What it simulates:** 
- **Unsigned Firmware Flashing:** An attacker attempting to flash their own custom, unsigned firmware via a hardware debug port (JTAG/SWD) or an exposed OTA update mechanism.
- **Downgrade Attacks (Contextual):** If a device lacks anti-rollback, an attacker might push an older, vulnerable (and potentially unsigned if the system is poorly designed) firmware.
**Defense Mechanism:** The ECDSA verification will fail immediately since a signature of all zeros does not mathematically correspond to the payload hash and the hardcoded public key.

### 3. Swap Payload (`attack-swap-payload`)
**What it does:** Retains a valid header and signature but completely replaces (XORs) the firmware payload.
**What it simulates:** 
- **Supply Chain & Splicing Attacks:** An attacker steals a valid signature block from a legitimate update and attempts to append it to a completely different, malicious firmware payload.
- **Compromised Update Servers:** An attacker gains access to an OTA server and pushes malware, but lacks the private key to properly sign it.
**Defense Mechanism:** The cryptographic binding between the signature and the payload is broken. The ECDSA signature is valid for the *original* payload, but not for the *swapped* payload.

---

## Real-World Incidents (Why Secure Boot Matters)

The lack of robust secure boot implementations has led to massive, highly publicized security breaches in the real world:

### 1. The Mirai Botnet (2016)
- **The Incident:** Millions of IoT devices (IP cameras, routers) were infected and weaponized to launch the largest DDoS attacks in history.
- **The Failure:** These devices lacked secure boot and trusted firmware updates. Attackers could easily log in via default telnet credentials or exploit vulnerabilities to load malicious binaries into memory. Had the hardware enforced a cryptographic signature check before running code, the botnet could not have established persistence or executed its payloads.

### 2. The Jeep Cherokee Hack (2015)
- **The Incident:** Security researchers Charlie Miller and Chris Valasek remotely compromised a Jeep Cherokee, gaining control of the steering, brakes, and transmission while it was driving on the highway.
- **The Failure:** The attackers pivoted from the entertainment system (head unit) to the CAN bus by reflashing a V850 microcontroller. The V850 lacked secure boot and accepted an unsigned, modified firmware payload. The researchers explicitly noted that if the chip had required cryptographic signatures for updates, the remote physical control attack would have been impossible.

### 3. ASUS ShadowHammer Supply Chain Attack (2019)
- **The Incident:** Attackers compromised the ASUS Live Update utility and pushed malicious updates to over a million computers.
- **The Failure:** Interestingly, the attackers *did* have access to compromised ASUS digital certificates, allowing them to bypass OS-level signature checks. While Secure Boot primarily protects the lower layers (BIOS/UEFI to OS loader), this incident highlights the devastation of a "Swap Payload" equivalent attack in a supply chain context when cryptographic keys are stolen. Robust secure boot chains often incorporate hardware-backed key storage (e.g., TPMs, TrustZone) to prevent key exfiltration.
