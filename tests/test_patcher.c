#include "build_config.h"
#include "proc_mem.h"
#include "patch_engine.h"
#include "combos.h"
#include "strutil.h"
#include "sys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

#define EXPECT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        g_failures++; \
    } \
} while (0)

// ============================================================================
// In-memory mock backend for pure engine testing (no /proc required)
// ============================================================================

typedef struct {
    uint64_t rva;
    uint32_t words[FNP_MAX_INS_WORDS];
    uint8_t  count;
} MockSlot;

typedef struct {
    MockSlot slots[128];
    size_t   slot_count;
    bool     alive;
    int      fail_on_write_num; // 1-based write index to fail, 0 = never fail
    int      write_calls;
    uint64_t write_log[256];
    size_t   write_log_cnt;
} MockMem;

static void mock_add_slot(MockMem *m, uint64_t rva, const uint32_t *words, uint8_t count) {
    MockSlot *s = &m->slots[m->slot_count++];
    s->rva = rva;
    s->count = count;
    memcpy(s->words, words, (size_t)count * sizeof(uint32_t));
}

static void mock_init_clean(MockMem *m) {
    memset(m, 0, sizeof(*m));
    m->alive = true;
    mock_add_slot(m, FNP_SIG1_RVA, g_sig1_words, FNP_SIG1_COUNT);
    mock_add_slot(m, FNP_SIG2_RVA, g_sig2_words, FNP_SIG2_COUNT);
    for (size_t i = 0; i < FNP_STATIC_ORIG_COUNT; i++) {
        mock_add_slot(m, g_static_orig[i].rva, g_static_orig[i].words, g_static_orig[i].count);
    }
    for (size_t i = 0; i < FNP_LEGACY_ORIG_COUNT; i++) {
        mock_add_slot(m, g_legacy_orig[i].rva, g_legacy_orig[i].words, g_legacy_orig[i].count);
    }
}

static MockSlot *mock_find(MockMem *m, uint64_t rva, size_t count) {
    for (size_t i = 0; i < m->slot_count; i++) {
        if (m->slots[i].rva == rva && m->slots[i].count == count) {
            return &m->slots[i];
        }
    }
    return NULL;
}

static bool mock_read(void *ctx, uint64_t rva, uint32_t *out_words, size_t count, int *out_err) {
    MockMem *m = (MockMem *)ctx;
    MockSlot *s = mock_find(m, rva, count);
    if (!s) {
        if (out_err) *out_err = FNP_EFAULT;
        return false;
    }
    memcpy(out_words, s->words, count * sizeof(uint32_t));
    if (out_err) *out_err = 0;
    return true;
}

static bool mock_write(void *ctx, uint64_t rva, const uint32_t *words, size_t count, int *out_err) {
    MockMem *m = (MockMem *)ctx;
    m->write_calls++;
    if (m->fail_on_write_num > 0 && m->write_calls == m->fail_on_write_num) {
        if (out_err) *out_err = FNP_EIO;
        return false;
    }
    MockSlot *s = mock_find(m, rva, count);
    if (!s) {
        if (out_err) *out_err = FNP_EFAULT;
        return false;
    }
    memcpy(s->words, words, count * sizeof(uint32_t));
    if (m->write_log_cnt < 256) {
        m->write_log[m->write_log_cnt++] = rva;
    }
    if (out_err) *out_err = 0;
    return true;
}

static bool mock_alive(void *ctx) {
    return ((MockMem *)ctx)->alive;
}

static MemBackend make_mock_backend(MockMem *m) {
    MemBackend b = { m, mock_read, mock_write, mock_alive };
    return b;
}

// ============================================================================
// Unit Tests
// ============================================================================

static void test_table_invariants(void) {
    for (size_t i = 0; i < FNP_STATIC_ORIG_COUNT; i++) {
        const OrigEntry *oe = &g_static_orig[i];
        EXPECT((oe->rva & 3ULL) == 0);
        EXPECT(oe->count > 0 && oe->count <= FNP_MAX_INS_WORDS);
        EXPECT(oe->rva >= FNP_IL2CPP_TEXT_MIN_RVA);
        EXPECT(oe->rva + (uint64_t)oe->count * 4ULL <= FNP_IL2CPP_TEXT_MAX_RVA);
        // Must not cross a 4KB page boundary
        EXPECT((oe->rva >> 12) == ((oe->rva + (uint64_t)oe->count * 4ULL - 1ULL) >> 12));
        // Must not overlap any other entry
        for (size_t j = i + 1; j < FNP_STATIC_ORIG_COUNT; j++) {
            uint64_t a0 = oe->rva, a1 = oe->rva + (uint64_t)oe->count * 4ULL;
            uint64_t b0 = g_static_orig[j].rva, b1 = b0 + (uint64_t)g_static_orig[j].count * 4ULL;
            EXPECT(a1 <= b0 || b1 <= a0);
        }
    }

    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        const ToggleFeature *tf = &g_toggles[i];
        EXPECT(tf->target_count > 0);
        for (uint8_t j = 0; j < tf->target_count; j++) {
            const OrigEntry *oe = fnp_find_orig(tf->targets[j].rva);
            EXPECT(oe != NULL);
            if (oe) {
                EXPECT(oe->count == tf->targets[j].count);
                EXPECT(!oe->is_legacy);
                EXPECT(oe->is_stealth == tf->is_stealth);
            }
        }
    }

    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        const TierFeature *tf = &g_tiers[i];
        EXPECT(tf->level_count >= 2 && tf->level_count <= FNP_MAX_TIER_LEVELS);
        EXPECT(tf->levels[0].targets == NULL);
        for (uint8_t l = 1; l < tf->level_count; l++) {
            EXPECT(tf->levels[l].targets != NULL && tf->levels[l].target_count > 0);
            for (uint8_t j = 0; j < tf->levels[l].target_count; j++) {
                const OrigEntry *oe = fnp_find_orig(tf->levels[l].targets[j].rva);
                EXPECT(oe != NULL);
                if (oe) {
                    EXPECT(oe->count == tf->levels[l].targets[j].count);
                    EXPECT(!oe->is_stealth);
                }
            }
        }
    }
}

static void test_maps_and_status_parsers(void) {
    VmaEntry v1, v2;
    EXPECT(fnp_parse_maps_line(
        "7730a00000-773fe09000 r--p 00000000 fe:3d 1166729 /data/app/x/lib/arm64/libil2cpp.so",
        &v1));
    EXPECT(v1.start == 0x7730a00000ULL && v1.end == 0x773fe09000ULL);
    EXPECT(v1.perm_r && !v1.perm_w && !v1.perm_x);

    EXPECT(fnp_parse_maps_line(
        "78062cb000-780e9b5000 r-xp 05ac4000 fe:3d 1166729 /data/app/x/lib/arm64/libil2cpp.so",
        &v2));
    EXPECT(v2.start == 0x78062cb000ULL && v2.end == 0x780e9b5000ULL);
    EXPECT(v2.perm_r && !v2.perm_w && v2.perm_x);
    EXPECT(v2.start - FNP_IL2CPP_TEXT_VA == 0x7800803000ULL);

    // Non-exec VMA must fail require_exec=true
    EXPECT(!fnp_vmas_cover_range(&v1, 1, 0x7730a00000ULL + 0x100, 16, true));
    EXPECT(fnp_vmas_cover_range(&v2, 1, 0x7800803000ULL + FNP_SIG1_RVA, 16, true));

    // Malformed lines rejected
    VmaEntry bad;
    EXPECT(!fnp_parse_maps_line("not-a-maps-line", &bad));
    EXPECT(!fnp_parse_maps_line("2000-1000 r-xp 0000 00:00 0", &bad));

    ProcStatusInfo st;
    EXPECT(fnp_parse_status_text("Name:\tcom.dxx.firenow\nPid:\t29110\nTracerPid:\t0\nUid:\t10147\t10147\t10147\t10147\n", &st));
    EXPECT(st.valid && st.tracer_pid == 0 && st.uid == 10147U);
    EXPECT(strcmp(st.name, "com.dxx.firenow") == 0);
}

static void test_sync_and_bspeed_tier_diff(void) {
    MockMem mm;
    mock_init_clean(&mm);
    MemBackend mem = make_mock_backend(&mm);
    PatchState st;
    char err[256] = {0};

    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));
    EXPECT(fnp_state_count_active(&st) == 0);

    int bspeed_idx = fnp_find_tier_by_key("bspeed");
    EXPECT(bspeed_idx >= 0);

    // Set bspeed to level 5 (4x Full: 3 RVAs including 0x0752597C)
    EXPECT(fnp_set_tier(&mem, &st, (size_t)bspeed_idx, 5U, false, err, sizeof(err)));
    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));
    EXPECT(st.tiers[bspeed_idx] == 5U);

    // Switch bspeed down to level 2 (2x Basic: 2 RVAs — must restore 0x0752597C to STATIC_ORIG!)
    EXPECT(fnp_set_tier(&mem, &st, (size_t)bspeed_idx, 2U, false, err, sizeof(err)));
    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));
    EXPECT(st.tiers[bspeed_idx] == 2U);

    uint32_t w = 0;
    EXPECT(mock_read(&mm, 0x0752597CULL, &w, 1, NULL));
    EXPECT(w == fnp_find_orig(0x0752597CULL)->words[0]);
}

static void test_preset_and_restore_ordering(void) {
    MockMem mm;
    mock_init_clean(&mm);
    MemBackend mem = make_mock_backend(&mm);
    PatchState st;
    char err[256] = {0};

    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));

    // Apply PRESET_CLEAR (index 2): stealth + stealthDeep MUST be written BEFORE any gameplay RVA
    int clear_idx = fnp_find_preset_by_name("clear");
    EXPECT(clear_idx >= 0);
    const PresetDef *p = &g_builtin_presets[clear_idx];
    EXPECT(fnp_apply_desired_state(&mem, &st, p->toggles, p->tiers, false, err, sizeof(err)));
    EXPECT(mm.write_log_cnt > 32);

    bool seen_gameplay_write = false;
    for (size_t i = 0; i < mm.write_log_cnt; i++) {
        const OrigEntry *oe = fnp_find_orig(mm.write_log[i]);
        EXPECT(oe != NULL);
        if (!oe->is_stealth) {
            seen_gameplay_write = true;
        } else {
            EXPECT(!seen_gameplay_write); // Stealth must NEVER come after gameplay on enable!
        }
    }

    // Also dirty both legacy RVAs with known patches? Use raw write on mock + force restore check,
    // or verify clean restore order on all active RVAs: gameplay FIRST, stealth LAST!
    mm.write_log_cnt = 0;
    size_t rg = 0, rs = 0;
    EXPECT(fnp_restore_all(&mem, &st, false, &rg, &rs, err, sizeof(err)));
    EXPECT(rg > 0 && rs == 32); // 28 stealth + 4 stealthDeep

    bool seen_stealth_restore = false;
    for (size_t i = 0; i < mm.write_log_cnt; i++) {
        const OrigEntry *oe = fnp_find_orig(mm.write_log[i]);
        EXPECT(oe != NULL);
        if (oe->is_stealth) {
            seen_stealth_restore = true;
        } else {
            EXPECT(!seen_stealth_restore); // Gameplay must NEVER restore after stealth!
        }
    }

    VerifyReport rep;
    EXPECT(fnp_verify_all(&mem, &rep));
    EXPECT(rep.orig_count == FNP_STATIC_ORIG_COUNT + FNP_LEGACY_ORIG_COUNT);
    EXPECT(rep.patched_count == 0 && rep.unknown_count == 0);
}

static void test_unknown_bytes_and_rollback(void) {
    MockMem mm;
    mock_init_clean(&mm);
    MemBackend mem = make_mock_backend(&mm);
    PatchState st;
    char err[256] = {0};

    // Corrupt one RVA of `def` (0x073F8908) with unknown garbage simulating un-decrypted page
    MockSlot *sl = mock_find(&mm, 0x073F8908ULL, 1);
    EXPECT(sl != NULL);
    sl->words[0] = 0x9D9D9D9DU;

    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));
    int def_idx = fnp_find_toggle_by_key("def");
    EXPECT(!fnp_set_toggle(&mem, &st, (size_t)def_idx, true, false, err, sizeof(err)));
    // Must not have touched the second RVA of `def` (0x07408EF8)
    uint32_t w2[2] = {0};
    EXPECT(mock_read(&mm, 0x07408EF8ULL, w2, 2, NULL));
    EXPECT(w2[0] == fnp_find_orig(0x07408EF8ULL)->words[0]);

    // Test mid-batch failure rollback on `freeRefresh` (4 RVAs): fail on 3rd write
    mock_init_clean(&mm);
    EXPECT(fnp_sync_state(&mem, &st, err, sizeof(err)));
    mm.fail_on_write_num = 3;
    int fr_idx = fnp_find_toggle_by_key("freeRefresh");
    EXPECT(!fnp_set_toggle(&mem, &st, (size_t)fr_idx, true, false, err, sizeof(err)));

    // Verify ALL 4 RVAs of freeRefresh are rolled back cleanly to STATIC_ORIG!
    VerifyReport rep;
    EXPECT(fnp_verify_all(&mem, &rep));
    EXPECT(rep.orig_count == FNP_STATIC_ORIG_COUNT + FNP_LEGACY_ORIG_COUNT);
    EXPECT(rep.patched_count == 0);
}

static void test_combos_and_tier_parser(void) {
    ComboStore s1, s2;
    fnp_combos_init(&s1);
    PatchState st;
    fnp_state_init(&st);
    st.toggles[fnp_find_toggle_by_key("stealth")] = true;
    st.toggles[fnp_find_toggle_by_key("def")] = true;
    st.tiers[fnp_find_tier_by_key("atk")] = 5U; // 300K
    st.tiers[fnp_find_tier_by_key("bossChest")] = 3U; // 5 KN

    fnp_combo_capture(&s1.items[0], "Farm An Toan", &st);
    s1.count = 1;

    char buf[4096];
    fnp_combos_serialize(&s1, buf, sizeof(buf));
    fnp_combos_parse_text(&s2, buf);
    EXPECT(s2.count == 1);
    EXPECT(strcmp(s2.items[0].name, "Farm An Toan") == 0);
    EXPECT(s2.items[0].toggles[fnp_find_toggle_by_key("stealth")]);
    EXPECT(s2.items[0].toggles[fnp_find_toggle_by_key("def")]);
    EXPECT(s2.items[0].tiers[fnp_find_tier_by_key("atk")] == 5U);
    EXPECT(s2.items[0].tiers[fnp_find_tier_by_key("bossChest")] == 3U);

    // Tier parser checks (including bossChest non-ambiguity)
    const TierFeature *atk = &g_tiers[fnp_find_tier_by_key("atk")];
    EXPECT(fnp_parse_tier_level(atk, "off") == 1);
    EXPECT(fnp_parse_tier_level(atk, "100k") == 2);
    EXPECT(fnp_parse_tier_level(atk, "1m") == 3);
    EXPECT(fnp_parse_tier_level(atk, "16.7m") == 4);
    EXPECT(fnp_parse_tier_level(atk, "300k") == 5);

    const TierFeature *bc = &g_tiers[fnp_find_tier_by_key("bossChest")];
    EXPECT(fnp_parse_tier_level(bc, "2") == 2);
    EXPECT(fnp_parse_tier_level(bc, "3") == 3);
    EXPECT(fnp_parse_tier_level(bc, "3kn") == 2);
    EXPECT(fnp_parse_tier_level(bc, "5kn") == 3);
}

int main(void) {
    test_table_invariants();
    test_maps_and_status_parsers();
    test_sync_and_bspeed_tier_diff();
    test_preset_and_restore_ordering();
    test_unknown_bytes_and_rollback();
    test_combos_and_tier_parser();

    if (g_failures == 0) {
        printf("ALL UNIT TESTS PASSED.\n");
        return 0;
    }
    fprintf(stderr, "UNIT TESTS FAILED: %d failures.\n", g_failures);
    return 1;
}
