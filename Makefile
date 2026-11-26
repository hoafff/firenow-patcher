# External Root Patcher for com.dxx.firenow v5.4.1 (1670)
# Targets:
#   make arm64   -> build/fnp-arm64 (static freestanding AArch64 ELF, zero libc/linker deps)
#   make test    -> build/test_patcher + run unit tests on host
#   make host    -> build/fnp-host (standard POSIX host build)
#   make deploy  -> push build/fnp-arm64 to ADB_SERIAL:/data/adb/fnp/fnp (0700 root:root)

CLANG       ?= clang
HOST_CC     ?= clang
STRIP_ARM64 ?= llvm-strip
ADB         ?= adb
ADB_SERIAL  ?= 127.0.0.1:10003
REMOTE_DIR  ?= /data/adb/fnp
REMOTE_BIN  ?= $(REMOTE_DIR)/fnp

BUILD_DIR   := build

CORE_SRCS   := \
	src/strutil.c \
	src/patch_table.c \
	src/proc_mem.c \
	src/patch_engine.c \
	src/combos.c \
	src/cli.c

COMMON_WARN := -Wall -Wextra -Werror -Wno-unused-parameter

ARM64_CFLAGS := --target=aarch64-linux-gnu -std=c11 -O2 \
	-ffreestanding -nostdlib -fno-stack-protector -fno-asynchronous-unwind-tables \
	-DFNP_FREESTANDING -Isrc $(COMMON_WARN)
ARM64_LDFLAGS := --target=aarch64-linux-gnu -nostdlib -static -fuse-ld=lld -Wl,--build-id=none

HOST_CFLAGS  := -std=c11 -O2 -Isrc $(COMMON_WARN)

.PHONY: all arm64 host test deploy deploy-termux apk install-apk clean

all: arm64 test

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

arm64: $(BUILD_DIR)/fnp-arm64

$(BUILD_DIR)/fnp-arm64: $(CORE_SRCS) src/sys_aarch64.c src/main.c src/*.h | $(BUILD_DIR)
	$(CLANG) $(ARM64_CFLAGS) $(ARM64_LDFLAGS) $(CORE_SRCS) src/sys_aarch64.c src/main.c -o $@
	$(STRIP_ARM64) --strip-all $@

host: $(BUILD_DIR)/fnp-host

$(BUILD_DIR)/fnp-host: $(CORE_SRCS) src/sys_posix.c src/main.c src/*.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) $(CORE_SRCS) src/sys_posix.c src/main.c -o $@

$(BUILD_DIR)/test_patcher: $(CORE_SRCS) src/sys_posix.c tests/test_patcher.c src/*.h | $(BUILD_DIR)
	$(HOST_CC) $(HOST_CFLAGS) -DFNP_NO_MAIN $(CORE_SRCS) src/sys_posix.c tests/test_patcher.c -o $@

test: $(BUILD_DIR)/test_patcher
	./$(BUILD_DIR)/test_patcher

deploy: arm64
	$(ADB) -s $(ADB_SERIAL) push $(BUILD_DIR)/fnp-arm64 /data/local/tmp/.fnp_stage
	$(ADB) -s $(ADB_SERIAL) shell 'su -c "mkdir -p $(REMOTE_DIR) && chmod 700 $(REMOTE_DIR) && mv /data/local/tmp/.fnp_stage $(REMOTE_BIN) && chown 0:0 $(REMOTE_BIN) && chmod 700 $(REMOTE_BIN)"'

deploy-termux: deploy
	$(ADB) -s $(ADB_SERIAL) push termux/login.sh /data/local/tmp/.fnp_login_stage
	$(ADB) -s $(ADB_SERIAL) push termux/termux.properties /data/local/tmp/.fnp_tprop_stage
	$(ADB) -s $(ADB_SERIAL) shell 'su -c "TBASE=/data/data/com.termux/files; TOWNER=\$$(stat -c %u:%g /data/data/com.termux); mkdir -p \$$TBASE/usr/bin \$$TBASE/usr/tmp \$$TBASE/home/.termux && mv /data/local/tmp/.fnp_login_stage \$$TBASE/usr/bin/login && mv /data/local/tmp/.fnp_tprop_stage \$$TBASE/home/.termux/termux.properties && chmod 755 \$$TBASE \$$TBASE/usr \$$TBASE/usr/bin \$$TBASE/usr/bin/login \$$TBASE/usr/tmp && chmod 700 \$$TBASE/home \$$TBASE/home/.termux && chmod 600 \$$TBASE/home/.termux/termux.properties && chown -R \$$TOWNER \$$TBASE/usr \$$TBASE/home"'

apk:
	bash overlay_app/build_apk.sh

install-apk: deploy apk
	$(ADB) -s $(ADB_SERIAL) push build/FNPPanel-v4.6.1.apk /data/local/tmp/.fnp_panel.apk
	$(ADB) -s $(ADB_SERIAL) shell 'su -c "pm install -r /data/local/tmp/.fnp_panel.apk && rm -f /data/local/tmp/.fnp_panel.apk"'

clean:
	rm -rf $(BUILD_DIR)
