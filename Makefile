# LIBSIG evasion PoC -- builds the baseline and five semantics-preserving variants.
# macOS (Apple clang) and Linux (gcc/clang) both work. v6 (freestanding) is Linux-only.

UNAME := $(shell uname)
CC    ?= cc
CFLAGS = -Wall -Wno-deprecated-declarations
BUILD  = build

ifeq ($(UNAME),Darwin)
  LIBM  =
  LIBDL =
else
  LIBM  = -lm
  LIBDL = -ldl
endif

VARIANTS = $(BUILD)/v0_baseline $(BUILD)/v1_optimize $(BUILD)/v2_substitute \
           $(BUILD)/v3_reimpl $(BUILD)/v4_noise $(BUILD)/v5_dlopen $(BUILD)/v6_nolibc

ifeq ($(UNAME),Darwin)
all:
	@echo "This PoC is container-only (it targets Linux/glibc)."
	@echo "Build and run it with Podman:"
	@echo "    podman build -t libsig-poc . && podman run --rm libsig-poc"
	@exit 1
else
all: $(VARIANTS)
endif

$(BUILD):
	mkdir -p $(BUILD)

# v0: reference program, no optimization -> full signature { atoi, sqrt, printf }
$(BUILD)/v0_baseline: src/v0_baseline.c | $(BUILD)
	$(CC) $(CFLAGS) -O0 $< -o $@ $(LIBM)

# v1: SAME SOURCE as v0, but optimized. -ffast-math/-fno-math-errno turn sqrt into a
# hardware instruction, so it leaves the signature with no source change at all.
# (This reproduces the paper's Section V-B finding that -O alone alters signatures.)
$(BUILD)/v1_optimize: src/v0_baseline.c | $(BUILD)
	$(CC) $(CFLAGS) -O2 -ffast-math -fno-math-errno $< -o $@ $(LIBM)

$(BUILD)/v2_substitute: src/v2_substitute.c | $(BUILD)
	$(CC) $(CFLAGS) -O0 $< -o $@ $(LIBM)

$(BUILD)/v3_reimpl: src/v3_reimpl.c | $(BUILD)
	$(CC) $(CFLAGS) -O0 $< -o $@

$(BUILD)/v4_noise: src/v4_noise.c | $(BUILD)
	$(CC) $(CFLAGS) -O0 $< -o $@ $(LIBM)

$(BUILD)/v5_dlopen: src/v5_dlopen.c | $(BUILD)
	$(CC) $(CFLAGS) -O0 $< -o $@ $(LIBDL)

# Linux-only freestanding build -> empty signature.
$(BUILD)/v6_nolibc: src/v6_nolibc_linux.c | $(BUILD)
	$(CC) -nostdlib -static -ffreestanding -fno-stack-protector -O2 $< -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
