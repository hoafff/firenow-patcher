#ifndef FNP_BUILD_CONFIG_H
#define FNP_BUILD_CONFIG_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// Build-dependent configuration & provenance
// Target:       com.dxx.firenow (Survivor.io) v5.4.1 (versionCode 1670)
// ABI:          arm64-v8a (AArch64 little-endian)
// Module:       libil2cpp.so
// Source:       ver4.6.1.lua (87 STATIC_ORIG + 2 LEGACY_ORIG + 34 features)
//               + live ELF PT_LOAD verification on Android 11_MOD
// Addressing:   ALL offsets below are RVAs relative to libil2cpp.so ELF base
//               (PT_LOAD[1] vaddr = 0x00000000).
// ============================================================================

#define FNP_VERSION             "4.6.2-ext1"
#define FNP_TARGET_PKG          "com.dxx.firenow"
#define FNP_TARGET_BUILD        "v5.4.1 (1670)"
#define FNP_EXPECTED_VER_CODE   1670
#define FNP_LIB_NAME            "libil2cpp.so"
#define FNP_DEFAULT_DATA_DIR    "/data/adb/fnp"
#define FNP_COMBO_FILENAME      "combos.cfg"

// ARM64 common instructions
#define FNP_INS_RET             0xD65F03C0U
#define FNP_INS_NOP             0xD503201FU

// libil2cpp.so ELF PT_LOAD[2] (r-x .text) bounds (RVAs):
//   PT_LOAD[1]: r--  vaddr 0x00000000 .. 0x05AC4D54
//   PT_LOAD[2]: r-x  vaddr 0x05AC8D54 .. 0x0E1B1FB0 (page-aligned: 0x05AC8000 .. 0x0E1B2000)
//   PT_LOAD[3]: rw-  vaddr 0x0E1B5FB0 .. 0x0EBD84B8
//   PT_LOAD[4]: rw-  vaddr 0x0EBDC4B8 .. 0x0F6644B0
#define FNP_IL2CPP_TEXT_VA      0x05AC8000ULL
#define FNP_IL2CPP_TEXT_MIN_RVA 0x05AC8000ULL
#define FNP_IL2CPP_TEXT_MAX_RVA 0x0E1B2000ULL

// Dual plaintext anchor signatures (never patched by this tool):
// Anchor 1 (RVA): Survivor.BattlePlayerInfo.get_Def1 + set_Def1 (0x072E5130..0x072E513C)
#define FNP_SIG1_RVA            0x072E5130ULL
#define FNP_SIG1_COUNT          4U
// Anchor 2 (RVA): Survivor.Game.StatsGroup.GetBulletShapeRadius (0x075243E0..0x075243E4)
#define FNP_SIG2_RVA            0x075243E0ULL
#define FNP_SIG2_COUNT          2U

// Structural upper bounds (for static allocation, zero heap fragmentation)
#define FNP_MAX_INS_WORDS       16U
#define FNP_TOGGLE_COUNT        19U
#define FNP_TIER_COUNT          15U
#define FNP_TOTAL_FEATURES      (FNP_TOGGLE_COUNT + FNP_TIER_COUNT)
#define FNP_STATIC_ORIG_COUNT   87U
#define FNP_LEGACY_ORIG_COUNT   2U
#define FNP_MAX_TIER_LEVELS     6U
#define FNP_MENU_GROUP_COUNT    5U
#define FNP_MAX_GROUP_ITEMS     10U
#define FNP_BUILTIN_PRESET_CNT  3U

typedef struct {
    uint64_t        rva;
    const uint32_t *words;
    uint8_t         count;
    bool            is_stealth;
    bool            is_legacy;
} OrigEntry;

typedef struct {
    uint64_t        rva;
    const uint32_t *words;
    uint8_t         count;
} PatchTarget;

typedef struct {
    const char        *key;
    const char        *label;
    const char        *short_label;
    bool               is_stealth;
    const PatchTarget *targets;
    uint8_t            target_count;
} ToggleFeature;

typedef struct {
    const char        *name;
    const char        *badge;
    const char        *cli_alias;   // short alias for CLI, e.g. "100k", "3", "2x"
    const PatchTarget *targets;     // NULL for level 1 (Gốc / OFF)
    uint8_t            target_count;
} TierLevel;

typedef struct {
    const char      *key;
    const char      *label;
    const char      *short_label;
    uint8_t          level_count;                       // includes level index 1 (Gốc) at [0]
    TierLevel        levels[FNP_MAX_TIER_LEVELS];       // 0-based: index 0 == Lua level 1
    uint8_t          display_order[FNP_MAX_TIER_LEVELS];// 1-based Lua level indices
} TierFeature;

typedef enum {
    ITEM_TOGGLE = 0,
    ITEM_TIER   = 1
} MenuItemKind;

typedef struct {
    MenuItemKind kind;
    uint8_t      index; // index into g_toggles or g_tiers
} MenuGroupItem;

typedef struct {
    const char   *id;
    const char   *title;
    bool          is_stealth;
    uint8_t       item_count;
    MenuGroupItem items[FNP_MAX_GROUP_ITEMS];
} MenuGroup;

typedef struct {
    const char *cli_name;
    const char *label;
    const char *summary;
    bool        toggles[FNP_TOGGLE_COUNT];
    uint8_t     tiers[FNP_TIER_COUNT]; // 1-based Lua tier index (1 = Gốc/OFF)
} PresetDef;

// Immutable build tables defined in src/patch_table.c
extern const uint32_t      g_sig1_words[FNP_SIG1_COUNT];
extern const uint32_t      g_sig2_words[FNP_SIG2_COUNT];
extern const OrigEntry     g_static_orig[FNP_STATIC_ORIG_COUNT];
extern const OrigEntry     g_legacy_orig[FNP_LEGACY_ORIG_COUNT];
extern const ToggleFeature g_toggles[FNP_TOGGLE_COUNT];
extern const TierFeature   g_tiers[FNP_TIER_COUNT];
extern const MenuGroup     g_menu_groups[FNP_MENU_GROUP_COUNT];
extern const PresetDef     g_builtin_presets[FNP_BUILTIN_PRESET_CNT];

// Stealth ordering indices into g_toggles
extern const uint8_t       g_stealth_on_order[3];
extern const uint8_t       g_stealth_off_order[3];

// Pure table lookup helpers
const OrigEntry *fnp_find_orig(uint64_t rva);
int              fnp_find_toggle_by_key(const char *key);
int              fnp_find_tier_by_key(const char *key);
int              fnp_find_preset_by_name(const char *name);
// Resolves a tier level string ("1", "2", "off", "goc", "100k", "5", ...) to 1-based level index, or 0 if invalid.
int              fnp_parse_tier_level(const TierFeature *tf, const char *arg);
// Checks if `words[0..count-1]` matches either original bytes or any known patch target for `rva`.
bool             fnp_is_known_words_for_rva(uint64_t rva, const uint32_t *words, uint8_t count);

#endif // FNP_BUILD_CONFIG_H
