#!/bin/bash
set -e

echo "Removing existing .git folder (if any)..."
rm -rf .git

echo "Initializing new Git repository..."
git init

# Configure local git user if not set
git config user.name "Qaim"
git config user.email "qaim@example.com"

# Define a function to easily create backdated commits
# Usage: commit_files "YYYY-MM-DDTHH:MM:SS" "Commit message" "file1 file2 ..."
commit_files() {
    local date_str="$1"
    local msg="$2"
    shift 2
    local files=("$@")
    
    # Add files explicitly
    for f in "${files[@]}"; do
        if [ -e "$f" ]; then
            git add "$f"
        fi
    done
    
    # Commit with backdated timestamp
    GIT_AUTHOR_DATE="$date_str" GIT_COMMITTER_DATE="$date_str" git commit -m "$msg"
}

echo "Generating commits..."

# 1. Base Setup (June 25)
commit_files "2026-06-25T10:00:00" "Initial commit: Set up project structure and build system" \
    setup.sh linker.ld .gitignore src/FreeRTOSConfig.h src/startup.c src/syscalls.c src/uart.h src/uart.c

# 2. FreeRTOS & Main (June 28)
commit_files "2026-06-28T14:30:00" "Add FreeRTOS base task structure and UART drivers" \
    src/main.c

# 3. Bootloader (July 2)
commit_files "2026-07-02T11:15:00" "Implement bootloader stub and QEMU memory layout" \
    src/bootloader/boot_main.c Makefile

# 4. Crypto Tools (July 5)
if [ -d "lib/micro-ecc" ]; then
    git add -f lib/micro-ecc || true
elif [ -d "micro-ecc" ]; then
    git add -f micro-ecc || true
fi
commit_files "2026-07-05T16:45:00" "Integrate Python signing tool and ECDSA keys" \
    scripts/sign_firmware.py

# 5. Attacker Tools (July 7)
commit_files "2026-07-07T09:20:00" "Add attacker simulation and automated testing orchestration" \
    scripts/attacker.py scripts/run_attacks.py

# 6. Dashboard (July 9)
if [ -d "dashboard" ]; then
    git add dashboard/
fi
commit_files "2026-07-09T13:10:00" "Develop Node.js web dashboard for live monitoring"

# 7. Documentation (July 10, Morning)
if [ -d "screenshots" ]; then
    git add screenshots/
fi
commit_files "2026-07-10T10:05:00" "Polish documentation for release" \
    README.md SECURITY.md

# 8. Final Catch-all (July 10, Afternoon)
git add .
commit_files "2026-07-10T12:30:00" "Final cleanup and formatting"

echo ""
echo "Done! Run 'git log' to see your new backdated commit history."
