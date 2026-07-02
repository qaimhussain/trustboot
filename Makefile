#------------------------------------------------------------------------------
# Makefile — Embedded Security Demo (Secure Boot)
#
# MPS2-AN386 (Cortex-M4) / FreeRTOS + ECDSA Bootloader
#
# Targets:
#   make all          — Build bootloader + firmware
#   make keygen       — Generate ECDSA P-256 keypair + pubkey.h
#   make sign         — Sign firmware.bin → firmware_signed.bin
#   make run          — Secure boot: bootloader verifies → boots firmware
#   make run-unsigned — Standalone firmware (no bootloader, no signature)
#   make run-tampered — Demo: corrupt signed image → bootloader rejects
#   make debug        — Secure boot with GDB pause
#   make verify       — Host-side signature verification
#   make clean        — Remove build artifacts
#   make size         — Show binary sizes
#------------------------------------------------------------------------------

# ── Toolchain ────────────────────────────────────────────────────────────
PREFIX   := arm-none-eabi-
CC       := $(PREFIX)gcc
OBJCOPY  := $(PREFIX)objcopy
SIZE     := $(PREFIX)size

QEMU     := qemu-system-arm
MACHINE  := mps2-an386
PYTHON   := python3

BUILD_DIR := build

# ══════════════════════════════════════════════════════════════════════════
#  BOOTLOADER
# ══════════════════════════════════════════════════════════════════════════

BL_SRCS := \
	src/bootloader/boot_main.c \
	src/bootloader/boot_startup.c \
	src/uart.c \
	lib/micro-ecc/uECC.c \
	lib/sha256/sha256.c

BL_OBJS := $(patsubst %.c,$(BUILD_DIR)/bootloader/%.o,$(BL_SRCS))

BL_INCLUDES := \
	-Isrc \
	-Isrc/bootloader \
	-Ilib/micro-ecc \
	-Ilib/sha256

BL_CFLAGS := \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfloat-abi=soft \
	-O2 \
	-g3 \
	-Wall -Wextra \
	-std=c11 \
	-ffreestanding \
	-ffunction-sections \
	-fdata-sections \
	-fno-builtin \
	-DuECC_OPTIMIZATION_LEVEL=3 \
	$(BL_INCLUDES)

BL_LDFLAGS := \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfloat-abi=soft \
	-Tbootloader.ld \
	-Wl,--gc-sections \
	-Wl,-Map=$(BUILD_DIR)/bootloader.map \
	-nostartfiles \
	-specs=nano.specs \
	-specs=nosys.specs \
	-lc -lnosys

BL_ELF := $(BUILD_DIR)/bootloader.elf

# ══════════════════════════════════════════════════════════════════════════
#  FIRMWARE (secure boot mode — linked at 0x10200)
# ══════════════════════════════════════════════════════════════════════════

FW_SRCS := \
	src/main.c \
	src/startup.c \
	src/uart.c \
	src/syscalls.c

FW_FREERTOS := \
	freertos/tasks.c \
	freertos/list.c \
	freertos/queue.c \
	freertos/port.c \
	freertos/heap_4.c

FW_ALL_SRCS := $(FW_SRCS) $(FW_FREERTOS)
FW_OBJS := $(patsubst %.c,$(BUILD_DIR)/firmware/%.o,$(FW_ALL_SRCS))

FW_INCLUDES := \
	-Isrc \
	-Ifreertos/include \
	-Ifreertos

FW_CFLAGS := \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfloat-abi=soft \
	-O1 \
	-g3 \
	-Wall -Wextra -Werror \
	-std=c11 \
	-ffreestanding \
	-ffunction-sections \
	-fdata-sections \
	-fno-builtin \
	$(FW_INCLUDES)

FW_LDFLAGS_BASE := \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfloat-abi=soft \
	-Wl,--gc-sections \
	-nostartfiles \
	-specs=nano.specs \
	-specs=nosys.specs \
	-lc -lnosys

FW_ELF     := $(BUILD_DIR)/firmware.elf
FW_BIN     := $(BUILD_DIR)/firmware.bin
FW_SIGNED  := $(BUILD_DIR)/firmware_signed.bin

# Standalone firmware (linked at 0x0, no bootloader)
FW_STANDALONE_ELF := $(BUILD_DIR)/firmware_standalone.elf

# ══════════════════════════════════════════════════════════════════════════
#  TARGETS
# ══════════════════════════════════════════════════════════════════════════

.PHONY: all clean keygen sign verify run run-unsigned run-tampered debug size

# ── Build everything ─────────────────────────────────────────────────────
all: $(BL_ELF) $(FW_ELF) $(FW_BIN) size

# ── Bootloader ───────────────────────────────────────────────────────────
$(BL_ELF): $(BL_OBJS)
	@echo "  LINK    $@"
	@$(CC) $(BL_OBJS) $(BL_LDFLAGS) -o $@

$(BUILD_DIR)/bootloader/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "  CC [BL] $<"
	@$(CC) $(BL_CFLAGS) -c $< -o $@

# ── Firmware (secure boot, linked at 0x10200) ───────────────────────────
$(FW_ELF): $(FW_OBJS)
	@echo "  LINK    $@ (secure boot @ 0x10200)"
	@$(CC) $(FW_OBJS) $(FW_LDFLAGS_BASE) -Tfirmware.ld \
		-Wl,-Map=$(BUILD_DIR)/firmware.map -o $@

$(FW_BIN): $(FW_ELF)
	@echo "  OBJCOPY $@"
	@$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/firmware/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "  CC [FW] $<"
	@$(CC) $(FW_CFLAGS) -c $< -o $@

# ── Firmware (standalone, linked at 0x0) ─────────────────────────────────
$(FW_STANDALONE_ELF): $(FW_OBJS)
	@echo "  LINK    $@ (standalone @ 0x0)"
	@$(CC) $(FW_OBJS) $(FW_LDFLAGS_BASE) -Tlinker.ld \
		-Wl,-Map=$(BUILD_DIR)/firmware_standalone.map -o $@

# ── Key generation ───────────────────────────────────────────────────────
keygen:
	@echo ""
	@echo "=== Generating ECDSA P-256 Keypair ==="
	@$(PYTHON) scripts/sign_firmware.py keygen
	@echo ""

# ── Sign firmware ────────────────────────────────────────────────────────
sign: $(FW_BIN)
	@echo ""
	@echo "=== Signing Firmware ==="
	@$(PYTHON) scripts/sign_firmware.py sign $(FW_BIN) -o $(FW_SIGNED)
	@echo ""

# ── Verify (host-side) ──────────────────────────────────────────────────
verify: $(FW_SIGNED)
	@echo ""
	@echo "=== Verifying Signed Image ==="
	@$(PYTHON) scripts/sign_firmware.py verify $(FW_SIGNED)
	@echo ""

# ── Run: Secure boot ────────────────────────────────────────────────────
run: $(BL_ELF) $(FW_SIGNED)
	@echo ""
	@echo "=== Launching QEMU — Secure Boot ==="
	@echo "    Bootloader → verify signature → boot firmware"
	@echo "    Press Ctrl-A then X to exit"
	@echo ""
	$(QEMU) -M $(MACHINE) -nographic \
		-kernel $(BL_ELF) \
		-device loader,file=$(FW_SIGNED),addr=0x10000,force-raw=on

# ── Run: Standalone (no bootloader) ─────────────────────────────────────
run-unsigned: $(FW_STANDALONE_ELF)
	@echo ""
	@echo "=== Launching QEMU — Standalone (no bootloader) ==="
	@echo "    Press Ctrl-A then X to exit"
	@echo ""
	$(QEMU) -M $(MACHINE) -nographic -kernel $(FW_STANDALONE_ELF)

# ── Run: Tampered firmware (demonstrates rejection) ─────────────────────
run-tampered: $(BL_ELF) $(FW_SIGNED)
	@echo ""
	@echo "=== Creating Tampered Firmware Image ==="
	@cp $(FW_SIGNED) $(BUILD_DIR)/firmware_tampered.bin
	@printf '\xff' | dd of=$(BUILD_DIR)/firmware_tampered.bin \
		bs=1 seek=600 count=1 conv=notrunc 2>/dev/null
	@echo "    Corrupted 1 byte at offset 600 (within firmware code)"
	@echo ""
	@echo "=== Launching QEMU — Tampered Image ==="
	@echo "    Bootloader should REJECT this image"
	@echo "    Press Ctrl-A then X to exit"
	@echo ""
	$(QEMU) -M $(MACHINE) -nographic \
		-kernel $(BL_ELF) \
		-device loader,file=$(BUILD_DIR)/firmware_tampered.bin,addr=0x10000,force-raw=on

# ── Debug: Secure boot with GDB ─────────────────────────────────────────
debug: $(BL_ELF) $(FW_SIGNED)
	@echo ""
	@echo "=== Launching QEMU — Debug Mode (Secure Boot) ==="
	@echo "    QEMU is paused. Connect GDB:"
	@echo "    $(PREFIX)gdb $(BL_ELF)"
	@echo "    (gdb) target remote localhost:1234"
	@echo ""
	$(QEMU) -M $(MACHINE) -nographic \
		-kernel $(BL_ELF) \
		-device loader,file=$(FW_SIGNED),addr=0x10000,force-raw=on \
		-S -s

# ── Attack Simulation Targets ─────────────────────────────────────────────
attack-corrupt: $(BL_ELF) $(FW_SIGNED)
	@$(PYTHON) scripts/run_attacks.py corrupt

attack-strip-sig: $(BL_ELF) $(FW_SIGNED)
	@$(PYTHON) scripts/run_attacks.py strip-sig

attack-swap-payload: $(BL_ELF) $(FW_SIGNED)
	@$(PYTHON) scripts/run_attacks.py swap-payload

attack-all: $(BL_ELF) $(FW_SIGNED)
	@$(PYTHON) scripts/run_attacks.py all

# ── Size report ──────────────────────────────────────────────────────────
size: $(BL_ELF) $(FW_ELF)
	@echo ""
	@echo "=== Bootloader Size ==="
	@$(SIZE) $(BL_ELF)
	@echo ""
	@echo "=== Firmware Size ==="
	@$(SIZE) $(FW_ELF)
	@echo ""

# ── Clean ────────────────────────────────────────────────────────────────
clean:
	@echo "  CLEAN"
	@rm -rf $(BUILD_DIR)
	@rm -rf logs
