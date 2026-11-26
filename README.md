# firenow_patcher (v4.6.2-ext1)

External root memory patcher and independent floating overlay panel for `com.dxx.firenow` (`v5.4.1`, `versionCode 1670`, `arm64-v8a`).

## Architecture

- **Core binary (`fnp`, `/data/adb/fnp/fnp`)**: Static freestanding AArch64 Linux ELF (~83 KB, direct `svc #0` syscalls, zero `libc` or dynamic linker dependencies).
  - Reads and patches `libil2cpp.so` `.text` (`r-xp`) via `/proc/<pid>/mem` (`pread64` / `pwrite64`) **without `ptrace`** (`TracerPid` remains `0`) and **without `.so` injection**.
  - Matches exact `cmdline == "com.dxx.firenow"`, skips read-only full-file mmaps, validates dual plaintext anchor signatures (`0x072E5130`, `0x075243E0`) inside executable VMAs, verifies pre-write plausibility against all 87 `STATIC_ORIG` + 2 `LEGACY_ORIG` RVAs, and rolls back batches on mid-batch write errors.
  - Supports all **34 features** (19 toggles + 15 tiered features), **3 built-in presets** (`safe`, `fast`, `clear`), persistent custom combos (`/data/adb/fnp/combos.cfg`), single-call `--kv` action+state output, stealth-first enable ordering, and gameplay-first full restore.
- **Floating Overlay APK (`overlay_app/`, package `com.local.tileutil`, label `FNP Panel`)**: Independent Android 8–11 overlay UI with 2-row fixed tab grid, edge-snapping auto-dim floating bubble, PID-restart quick re-apply, single-`su` `--kv` actions, integrated environment health check (`TracerPid`, Magisk DenyList, HMA) + diagnostics latency log (`diag.log`), and clean full process shutdown while keeping patches active.
- **Termux 1-tap launcher (`termux/`)**: Optional Termux `login` + `termux.properties` 2-row numeric keypad.

## Build & Test

Requirements on Linux host: `clang`, `lld`, `llvm-strip`, `make`, `adb` (plus `javac`, `keytool`, `python3`, `curl`, `unzip` for the APK).

```bash
# Build static ARM64 binary + run host unit tests
make all

# Or with CMake + CTest (POSIX host build & tests)
cmake -B build_cmake -S . && cmake --build build_cmake && ctest --test-dir build_cmake --output-on-failure

# Deploy core binary to Android device over ADB
make deploy ADB_SERIAL=127.0.0.1:10003

# Download Android build-tools + android-30 jar once, then build & install FNP Panel APK
bash overlay_app/setup_sdk.sh
make install-apk ADB_SERIAL=127.0.0.1:10003
```

## CLI Quick Reference

```sh
su -c "/data/adb/fnp/fnp"                    # Interactive menu
su -c "/data/adb/fnp/fnp status"             # PID, TracerPid, libil2cpp base, active features
su -c "/data/adb/fnp/fnp verify"             # Verify dual anchors + 89 RVAs + TracerPid
su -c "/data/adb/fnp/fnp preset safe"        # Apply preset (safe | fast | clear)
su -c "/data/adb/fnp/fnp on def magnet"      # Enable toggles (auto-enables stealth 28 first)
su -c "/data/adb/fnp/fnp tier atk 100k"      # Set tier level
su -c "/data/adb/fnp/fnp off-gameplay"       # Disable gameplay only, keep stealth
su -c "/data/adb/fnp/fnp restore"            # Restore all 89 RVAs (gameplay first, stealth last)
```
