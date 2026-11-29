export TZ := UTC

SDK := $(abspath build/toolchain/armv5-eabi--musl--stable-2026.08-1)
ARM_PREFIX := $(SDK)/bin/arm-buildroot-linux-musleabi
OUTPUT := build/musl
CFLAGS ?= -Os -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -Ivendor/cjson -DCJSON_NESTING_LIMIT=32 \
            -Ivendor/mbedtls/include -Ivendor/mbedtls \
            -DMBEDTLS_CONFIG_FILE=\"zigma_crypto_config.h\"
CJSON := vendor/cjson/cJSON.c
CRYPTO := vendor/mbedtls/library/sha256.c vendor/mbedtls/library/platform_util.c
HEADERS := $(wildcard src/*.h vendor/cjson/*.h vendor/mbedtls/*.h \
                       vendor/mbedtls/include/mbedtls/*.h vendor/mbedtls/library/*.h)

COMPONENTS := free-zigma-agent-arm zigma-observe-arm zigma-core-arm zigma-network-arm \
              zigma-area-arm zigma-zones-arm zigma-maps-arm zigma-options-arm zigmactl
ARM_BINARIES := $(addprefix $(OUTPUT)/,$(COMPONENTS))

.PHONY: all $(COMPONENTS) zigma-nor-backup-arm
all: $(ARM_BINARIES)

$(COMPONENTS) zigma-nor-backup-arm: %: $(OUTPUT)/%

$(OUTPUT)/free-zigma-agent-arm: private CPPFLAGS += -DNOR_EMBED
$(OUTPUT)/free-zigma-agent-arm: src/zigma_agent.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-observe-arm: src/zigma_observe.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-core-arm: src/zigma_core.c src/zigma_local_ipc.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-network-arm: src/zigma_network.c
$(OUTPUT)/zigma-area-arm: src/zigma_area.c $(CRYPTO)
$(OUTPUT)/zigma-zones-arm: src/zigma_zones.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-maps-arm: src/zigma_maps.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-options-arm: src/zigma_options.c
$(OUTPUT)/zigmactl: src/zigmactl.c $(CJSON) $(CRYPTO)
$(OUTPUT)/zigma-nor-backup-arm: src/zigma_nor_backup.c $(CRYPTO)

$(ARM_BINARIES) $(OUTPUT)/zigma-nor-backup-arm: $(HEADERS) src/zigma_versions_generated.h Makefile $(SDK)/.ready
	mkdir -p $(@D)
	"$(ARM_PREFIX)-gcc" $(CPPFLAGS) $(CFLAGS) -static $(filter %.c,$^) -lm -o $@

src/zigma_versions_generated.h: versions.json tools/generate-version-catalog.py
	python3 tools/generate-version-catalog.py

.PHONY: transport
transport: $(SDK)/.ready
	sh telegram/build-transport.sh $(OUTPUT)/transport "$(ARM_PREFIX)"

$(SDK)/.ready: tools/install-arm-toolchain.sh
	sh tools/install-arm-toolchain.sh build/toolchain

# Host-only regression test: synthetic process memory, no robot access.
HOST_CC ?= cc
.PHONY: test-puron-settings
test-puron-settings:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_puron_settings.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-puron-settings
	build/tests/test-puron-settings

.PHONY: test-navigation
test-navigation:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_navigation.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-navigation
	build/tests/test-navigation

.PHONY: test-puron-zones
test-puron-zones:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_puron_zones.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-puron-zones
	build/tests/test-puron-zones

.PHONY: test-zone-commands
test-zone-commands:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_zone_commands.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-zone-commands
	build/tests/test-zone-commands

.PHONY: test-map-formats
test-map-formats:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_map_formats.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-map-formats
	build/tests/test-map-formats

.PHONY: test-map-native
test-map-native:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_map_native.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-map-native
	build/tests/test-map-native

.PHONY: test-navigation-profiles
test-navigation-profiles:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_navigation_profiles.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-navigation-profiles
	build/tests/test-navigation-profiles

.PHONY: test-app-profiles
test-app-profiles:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_app_profiles.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-app-profiles
	build/tests/test-app-profiles

.PHONY: test-robojet
test-robojet:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_robojet.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-robojet
	build/tests/test-robojet

.PHONY: test-setfan
test-setfan:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_setfan.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-setfan
	build/tests/test-setfan

.PHONY: test-release
test-release:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_release.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-release
	build/tests/test-release

.PHONY: test-web-fan
test-web-fan:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_web_fan.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-web-fan
	build/tests/test-web-fan

.PHONY: test-report-history
test-report-history:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_report_history.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-report-history
	build/tests/test-report-history

.PHONY: test-wake
test-wake:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_wake.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-wake
	build/tests/test-wake
	python3 tests/test_wake_process.py

.PHONY: test-map-reset
test-map-reset:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_map_reset.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-map-reset
	build/tests/test-map-reset

.PHONY: test-manual-control
test-manual-control:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_manual_control.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-manual-control
	build/tests/test-manual-control

# Local two-thread process only; never attaches to a robot or vendor process.
.PHONY: test-manual-queue
test-manual-queue:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -no-pie tests/test_manual_queue.c $(CJSON) $(CRYPTO) -lm -pthread -o build/tests/test-manual-queue
	build/tests/test-manual-queue release
	build/tests/test-manual-queue

.PHONY: test-manual-web
test-manual-web:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_manual_web.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-manual-web
	build/tests/test-manual-web
	node ../../installer/tests/test_manual_web.js

.PHONY: test-web-dock
test-web-dock:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_web_dock.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-web-dock
	build/tests/test-web-dock
	node ../../installer/tests/test_web_dock.js

.PHONY: test-experimental
test-experimental:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_experimental.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-experimental
	build/tests/test-experimental
	python3 ../../installer/tests/test_experimental_defaults.py

.PHONY: test-web-goto
test-web-goto:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_web_goto.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-web-goto
	build/tests/test-web-goto

# These tests can also be cross-compiled and run inside the ARM QEMU guest.
.PHONY: test-okami-issue15 test-telemetry-only
test-okami-issue15:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_okami_issue15.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-okami-issue15
	build/tests/test-okami-issue15

test-telemetry-only:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_telemetry_only.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-telemetry-only
	build/tests/test-telemetry-only

.PHONY: test-xstyle-issue16
test-xstyle-issue16:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_xstyle_issue16.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-xstyle-issue16
	build/tests/test-xstyle-issue16

.PHONY: test-issue15-active
test-issue15-active:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_issue15_active.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-issue15-active
	build/tests/test-issue15-active

.PHONY: test-core-raw-status
test-core-raw-status:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_core_raw_status.c src/zigma_local_ipc.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-core-raw-status
	build/tests/test-core-raw-status

.PHONY: test-geometry-dispatch
test-geometry-dispatch:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_geometry_dispatch.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-geometry-dispatch
	build/tests/test-geometry-dispatch

.PHONY: test-spatial-feedback
test-spatial-feedback:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_spatial_feedback.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-spatial-feedback
	build/tests/test-spatial-feedback

.PHONY: test-xstyle-active
test-xstyle-active:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_xstyle_active.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-xstyle-active
	build/tests/test-xstyle-active

.PHONY: test-cleanzone
test-cleanzone:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/test_cleanzone.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-cleanzone
	build/tests/test-cleanzone

# Host-only check of the zigma-area native JSON for 1..10 rectangles (dry run).
.PHONY: test-area
test-area:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) src/zigma_area.c $(CRYPTO) -lm -o build/tests/zigma-area-host
	sh tests/test_area.sh build/tests/zigma-area-host

.PHONY: test-web-area
test-web-area:
	mkdir -p build/tests
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DNOR_EMBED tests/test_web_area.c src/zigma_nor_backup.c $(CJSON) $(CRYPTO) -lm -o build/tests/test-web-area
	build/tests/test-web-area

# Code formatting (style comes from the repository-root .clang-format).
#   make format        - reformat all project C sources and headers in place
#   make format-check  - fail if any file is not clang-format clean (for CI)
CLANG_FORMAT ?= $(shell command -v clang-format 2>/dev/null || echo $(HOME)/.local/bin/clang-format)

# Tracked .c/.h files, excluding third-party vendored code and generated
# files (a generator rewrites them, which would undo the formatting).
FORMAT_FILES := $(shell git ls-files '*.c' '*.h' | grep -Ev '(^|/)vendor/|_generated\.[ch]$$')

.PHONY: format format-check

format:
	@$(CLANG_FORMAT) -i --style=file $(FORMAT_FILES)
	@echo "Formatted $(words $(FORMAT_FILES)) files."

format-check:
	@$(CLANG_FORMAT) --dry-run --Werror --style=file $(FORMAT_FILES)

# Run clang-format on staged C files at every commit (see .githooks/pre-commit).
.PHONY: install-hooks
install-hooks:
	git config core.hooksPath .githooks
	@echo "Installed pre-commit hook from .githooks/."
