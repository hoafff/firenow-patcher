#ifndef FNP_PATCH_ENGINE_H
#define FNP_PATCH_ENGINE_H

#include "build_config.h"
#include "proc_mem.h"

typedef struct {
    void *ctx;
    bool (*read_rva)(void *ctx, uint64_t rva, uint32_t *out_words, size_t count, int *out_err);
    bool (*write_rva)(void *ctx, uint64_t rva, const uint32_t *words, size_t count, int *out_err);
    bool (*recheck_alive)(void *ctx);
} MemBackend;

typedef struct {
    bool    synced;
    bool    toggles[FNP_TOGGLE_COUNT];
    uint8_t tiers[FNP_TIER_COUNT]; // 1-based: 1 = Gốc/OFF
} PatchState;

typedef struct {
    uint64_t rva;
    uint32_t expected0;
    uint32_t actual0;
    bool     is_legacy;
} VerifyAnomaly;

#define FNP_MAX_VERIFY_ANOMALIES 16U

typedef struct {
    bool          sig1_ok;
    bool          sig2_ok;
    size_t        total_checked;
    size_t        orig_count;
    size_t        patched_count;
    size_t        unknown_count;
    size_t        read_err_count;
    size_t        anomaly_count;
    VerifyAnomaly anomalies[FNP_MAX_VERIFY_ANOMALIES];
} VerifyReport;

typedef struct {
    uint64_t rva;
    uint32_t words[FNP_MAX_INS_WORDS];
    uint8_t  count;
} WriteOp;

#define FNP_MAX_BATCH_OPS 128U

MemBackend fnp_backend_from_session(ProcMemSession *session);

void   fnp_state_init(PatchState *st);
size_t fnp_state_count_active(const PatchState *st);
size_t fnp_state_count_active_gameplay(const PatchState *st);
size_t fnp_state_count_group_active(const PatchState *st, const MenuGroup *g);
bool   fnp_state_matches(const PatchState *st, const bool want_toggles[FNP_TOGGLE_COUNT],
                         const uint8_t want_tiers[FNP_TIER_COUNT]);
bool   fnp_config_has_gameplay(const bool toggles[FNP_TOGGLE_COUNT],
                               const uint8_t tiers[FNP_TIER_COUNT]);

void fnp_format_stealth_tag(const PatchState *st, char *buf, size_t cap);
void fnp_format_stealth_bracket(const PatchState *st, char *buf, size_t cap);
void fnp_format_stealth_detail(const PatchState *st, char *buf, size_t cap);

bool fnp_verify_anchors(MemBackend *mem, bool *sig1_ok, bool *sig2_ok);
bool fnp_sync_state(MemBackend *mem, PatchState *st, char *err_buf, size_t err_cap);
bool fnp_verify_all(MemBackend *mem, VerifyReport *rep);

bool fnp_apply_write_ops(MemBackend *mem, const WriteOp *ops, size_t op_count,
                         bool force_unknown, size_t *out_written,
                         char *err_buf, size_t err_cap);

bool fnp_set_toggle(MemBackend *mem, PatchState *st, size_t toggle_idx, bool enable,
                    bool force_unknown, char *err_buf, size_t err_cap);
bool fnp_set_tier(MemBackend *mem, PatchState *st, size_t tier_idx, uint8_t want_level,
                  bool force_unknown, char *err_buf, size_t err_cap);
bool fnp_apply_desired_state(MemBackend *mem, PatchState *st,
                             const bool want_toggles[FNP_TOGGLE_COUNT],
                             const uint8_t want_tiers[FNP_TIER_COUNT],
                             bool force_unknown, char *err_buf, size_t err_cap);
bool fnp_disable_group(MemBackend *mem, PatchState *st, const MenuGroup *g,
                       bool force_unknown, size_t *out_disabled,
                       char *err_buf, size_t err_cap);
bool fnp_disable_gameplay_only(MemBackend *mem, PatchState *st, bool force_unknown,
                               size_t *out_disabled, char *err_buf, size_t err_cap);
bool fnp_restore_all(MemBackend *mem, PatchState *st, bool force_unknown,
                     size_t *out_restored_game, size_t *out_restored_stealth,
                     char *err_buf, size_t err_cap);

#endif // FNP_PATCH_ENGINE_H
