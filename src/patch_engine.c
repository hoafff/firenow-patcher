#include "patch_engine.h"
#include "strutil.h"

static bool session_read_adapter(void *ctx, uint64_t rva, uint32_t *out_words, size_t count, int *out_err) {
    return fnp_session_read_rva((ProcMemSession *)ctx, rva, out_words, count, out_err);
}

static bool session_write_adapter(void *ctx, uint64_t rva, const uint32_t *words, size_t count, int *out_err) {
    return fnp_session_write_rva((ProcMemSession *)ctx, rva, words, count, out_err);
}

static bool session_alive_adapter(void *ctx) {
    return fnp_session_recheck_identity((ProcMemSession *)ctx);
}

MemBackend fnp_backend_from_session(ProcMemSession *session) {
    MemBackend b = {
        session,
        session_read_adapter,
        session_write_adapter,
        session_alive_adapter
    };
    return b;
}

static void set_err(char *buf, size_t cap, const char *msg) {
    if (buf && cap > 0) fnp_strlcpy(buf, msg, cap);
}

void fnp_state_init(PatchState *st) {
    if (!st) return;
    st->synced = false;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) st->toggles[i] = false;
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) st->tiers[i] = 1U;
}

size_t fnp_state_count_active(const PatchState *st) {
    if (!st) return 0;
    size_t n = 0;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (st->toggles[i]) n++;
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        if (st->tiers[i] > 1U) n++;
    }
    return n;
}

size_t fnp_state_count_active_gameplay(const PatchState *st) {
    if (!st) return 0;
    size_t n = 0;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (!g_toggles[i].is_stealth && st->toggles[i]) n++;
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        if (st->tiers[i] > 1U) n++;
    }
    return n;
}

size_t fnp_state_count_group_active(const PatchState *st, const MenuGroup *g) {
    if (!st || !g) return 0;
    size_t n = 0;
    for (uint8_t i = 0; i < g->item_count; i++) {
        const MenuGroupItem *it = &g->items[i];
        if (it->kind == ITEM_TOGGLE && st->toggles[it->index]) n++;
        else if (it->kind == ITEM_TIER && st->tiers[it->index] > 1U) n++;
    }
    return n;
}

bool fnp_state_matches(const PatchState *st, const bool want_toggles[FNP_TOGGLE_COUNT],
                       const uint8_t want_tiers[FNP_TIER_COUNT]) {
    if (!st) return false;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        bool wt = want_toggles ? want_toggles[i] : false;
        if (st->toggles[i] != wt) return false;
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        uint8_t wr = (want_tiers && want_tiers[i] >= 1U) ? want_tiers[i] : 1U;
        if (st->tiers[i] != wr) return false;
    }
    return true;
}

bool fnp_config_has_gameplay(const bool toggles[FNP_TOGGLE_COUNT],
                             const uint8_t tiers[FNP_TIER_COUNT]) {
    if (toggles) {
        for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
            if (!g_toggles[i].is_stealth && toggles[i]) return true;
        }
    }
    if (tiers) {
        for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
            if (tiers[i] > 1U) return true;
        }
    }
    return false;
}

static void build_stealth_parts(const PatchState *st, char *parts, size_t cap) {
    parts[0] = '\0';
    size_t pos = 0;
    bool s0 = st->toggles[g_stealth_on_order[0]];
    bool s1 = st->toggles[g_stealth_on_order[1]];
    bool s2 = st->toggles[g_stealth_on_order[2]];
    if (s0) pos += fnp_snprintf(parts + pos, cap - pos, "28");
    if (s1 && pos < cap) pos += fnp_snprintf(parts + pos, cap - pos, "+4");
    if (s2 && pos < cap) fnp_snprintf(parts + pos, cap - pos, "+EC");
}

void fnp_format_stealth_tag(const PatchState *st, char *buf, size_t cap) {
    if (!st || !buf || cap == 0) return;
    char parts[32];
    build_stealth_parts(st, parts, sizeof(parts));
    if (parts[0] == '\0') {
        fnp_strlcpy(buf, "Ẩn:OFF", cap);
    } else if (!st->toggles[g_stealth_on_order[0]]) {
        fnp_snprintf(buf, cap, "Ẩn:LẺ(%s)", parts);
    } else {
        fnp_snprintf(buf, cap, "Ẩn:%s", parts);
    }
}

void fnp_format_stealth_bracket(const PatchState *st, char *buf, size_t cap) {
    if (!st || !buf || cap == 0) return;
    char parts[32];
    build_stealth_parts(st, parts, sizeof(parts));
    bool s0 = st->toggles[g_stealth_on_order[0]];
    bool s2 = st->toggles[g_stealth_on_order[2]];
    if (parts[0] == '\0') {
        fnp_strlcpy(buf, "TẮT", cap);
    } else if (!s0) {
        fnp_snprintf(buf, cap, "LẺ: %s", parts);
    } else if (!s2) {
        fnp_snprintf(buf, cap, "%sđ", parts);
    } else {
        fnp_strlcpy(buf, parts, cap);
    }
}

void fnp_format_stealth_detail(const PatchState *st, char *buf, size_t cap) {
    if (!st || !buf || cap == 0) return;
    bool s0 = st->toggles[g_stealth_on_order[0]];
    bool s1 = st->toggles[g_stealth_on_order[1]];
    bool s2 = st->toggles[g_stealth_on_order[2]];
    char parts[64];
    parts[0] = '\0';
    size_t pos = 0;
    if (s0) pos += fnp_snprintf(parts + pos, sizeof(parts) - pos, "28 lõi");
    if (s1) pos += fnp_snprintf(parts + pos, sizeof(parts) - pos, "%s4 sâu", pos > 0 ? " + " : "");
    if (s2) fnp_snprintf(parts + pos, sizeof(parts) - pos, "%s1 Escape", pos > 0 ? " + " : "");
    if (parts[0] == '\0') {
        fnp_strlcpy(buf, "CHƯA BẬT", cap);
    } else if (!s0) {
        fnp_snprintf(buf, cap, "CHỈ BẬT LẺ (%s — thiếu 28 lõi!)", parts);
    } else {
        fnp_snprintf(buf, cap, "ĐANG BẬT (%s)", parts);
    }
}

static bool words_eq(const uint32_t *a, const uint32_t *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return false;
    }
    return true;
}

bool fnp_verify_anchors(MemBackend *mem, bool *sig1_ok, bool *sig2_ok) {
    bool ok1 = false, ok2 = false;
    if (mem && mem->read_rva) {
        uint32_t s1[FNP_SIG1_COUNT] = {0};
        uint32_t s2[FNP_SIG2_COUNT] = {0};
        if (mem->read_rva(mem->ctx, FNP_SIG1_RVA, s1, FNP_SIG1_COUNT, NULL) &&
            words_eq(s1, g_sig1_words, FNP_SIG1_COUNT)) {
            ok1 = true;
        }
        if (mem->read_rva(mem->ctx, FNP_SIG2_RVA, s2, FNP_SIG2_COUNT, NULL) &&
            words_eq(s2, g_sig2_words, FNP_SIG2_COUNT)) {
            ok2 = true;
        }
    }
    if (sig1_ok) *sig1_ok = ok1;
    if (sig2_ok) *sig2_ok = ok2;
    return ok1 && ok2;
}

bool fnp_sync_state(MemBackend *mem, PatchState *st, char *err_buf, size_t err_cap) {
    if (!mem || !st) return false;
    if (mem->recheck_alive && !mem->recheck_alive(mem->ctx)) {
        set_err(err_buf, err_cap, "Tiến trình game không còn hoạt động.");
        return false;
    }
    if (!fnp_verify_anchors(mem, NULL, NULL)) {
        set_err(err_buf, err_cap, "Kiểm tra 2 chữ ký neo libil2cpp.so thất bại (game đã khởi động lại hoặc sai build).");
        return false;
    }

    PatchState next;
    fnp_state_init(&next);

    // Sync toggles
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        const ToggleFeature *tf = &g_toggles[i];
        bool all_on = true;
        for (uint8_t j = 0; j < tf->target_count; j++) {
            uint32_t cur[FNP_MAX_INS_WORDS] = {0};
            int err = 0;
            if (!mem->read_rva(mem->ctx, tf->targets[j].rva, cur, tf->targets[j].count, &err)) {
                fnp_snprintf(err_buf, err_cap, "Đọc bộ nhớ thất bại tại RVA 0x%08llX (errno=%d).",
                             (unsigned long long)tf->targets[j].rva, err);
                return false;
            }
            if (!words_eq(cur, tf->targets[j].words, tf->targets[j].count)) {
                all_on = false;
                break;
            }
        }
        next.toggles[i] = all_on;
    }

    // Sync tiers: prefer level with highest target_count when subsets exist (e.g. bspeed)
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        const TierFeature *tf = &g_tiers[i];
        uint8_t matched_lvl = 1U;
        uint8_t best_targets = 0U;
        for (uint8_t l = 1; l < tf->level_count; l++) {
            const TierLevel *lv = &tf->levels[l];
            if (!lv->targets || lv->target_count == 0) continue;
            bool all_on = true;
            for (uint8_t j = 0; j < lv->target_count; j++) {
                uint32_t cur[FNP_MAX_INS_WORDS] = {0};
                int err = 0;
                if (!mem->read_rva(mem->ctx, lv->targets[j].rva, cur, lv->targets[j].count, &err)) {
                    fnp_snprintf(err_buf, err_cap, "Đọc bộ nhớ thất bại tại RVA 0x%08llX (errno=%d).",
                                 (unsigned long long)lv->targets[j].rva, err);
                    return false;
                }
                if (!words_eq(cur, lv->targets[j].words, lv->targets[j].count)) {
                    all_on = false;
                    break;
                }
            }
            if (all_on && lv->target_count > best_targets) {
                matched_lvl = (uint8_t)(l + 1U);
                best_targets = lv->target_count;
            }
        }
        next.tiers[i] = matched_lvl;
    }

    next.synced = true;
    *st = next;
    return true;
}

static void check_orig_table(MemBackend *mem, const OrigEntry *table, size_t count, VerifyReport *rep) {
    for (size_t i = 0; i < count; i++) {
        const OrigEntry *oe = &table[i];
        rep->total_checked++;
        uint32_t cur[FNP_MAX_INS_WORDS] = {0};
        if (!mem->read_rva(mem->ctx, oe->rva, cur, oe->count, NULL)) {
            rep->read_err_count++;
            if (rep->anomaly_count < FNP_MAX_VERIFY_ANOMALIES) {
                rep->anomalies[rep->anomaly_count++] = (VerifyAnomaly){
                    oe->rva, oe->words[0], 0U, oe->is_legacy
                };
            }
            continue;
        }
        if (words_eq(cur, oe->words, oe->count)) {
            rep->orig_count++;
        } else if (fnp_is_known_words_for_rva(oe->rva, cur, oe->count)) {
            rep->patched_count++;
        } else {
            rep->unknown_count++;
            if (rep->anomaly_count < FNP_MAX_VERIFY_ANOMALIES) {
                rep->anomalies[rep->anomaly_count++] = (VerifyAnomaly){
                    oe->rva, oe->words[0], cur[0], oe->is_legacy
                };
            }
        }
    }
}

bool fnp_verify_all(MemBackend *mem, VerifyReport *rep) {
    if (!mem || !rep) return false;
    fnp_memset(rep, 0, sizeof(*rep));
    fnp_verify_anchors(mem, &rep->sig1_ok, &rep->sig2_ok);
    if (!rep->sig1_ok || !rep->sig2_ok) return false;
    check_orig_table(mem, g_static_orig, FNP_STATIC_ORIG_COUNT, rep);
    check_orig_table(mem, g_legacy_orig, FNP_LEGACY_ORIG_COUNT, rep);
    return (rep->read_err_count == 0 && rep->unknown_count == 0);
}

typedef struct {
    WriteOp  op;
    uint32_t prev_words[FNP_MAX_INS_WORDS];
    bool     needs_write;
} PreparedOp;

bool fnp_apply_write_ops(MemBackend *mem, const WriteOp *ops, size_t op_count,
                         bool force_unknown, size_t *out_written,
                         char *err_buf, size_t err_cap) {
    if (out_written) *out_written = 0;
    if (!mem || !mem->read_rva || !mem->write_rva) {
        set_err(err_buf, err_cap, "Backend bộ nhớ không hợp lệ.");
        return false;
    }
    if (op_count == 0) return true;
    if (op_count > FNP_MAX_BATCH_OPS) {
        set_err(err_buf, err_cap, "Vượt giới hạn số thao tác trong 1 batch.");
        return false;
    }
    if (mem->recheck_alive && !mem->recheck_alive(mem->ctx)) {
        set_err(err_buf, err_cap, "Tiến trình game đã thoát trước khi ghi bộ nhớ.");
        return false;
    }
    if (!fnp_verify_anchors(mem, NULL, NULL)) {
        set_err(err_buf, err_cap, "Chữ ký neo libil2cpp.so không còn khớp — hủy ghi để tránh làm hỏng bộ nhớ.");
        return false;
    }

    // Deduplicate by RVA (last write wins), keeping insertion order
    PreparedOp prep[FNP_MAX_BATCH_OPS];
    size_t prep_cnt = 0;
    for (size_t i = 0; i < op_count; i++) {
        if (ops[i].count == 0 || ops[i].count > FNP_MAX_INS_WORDS) {
            set_err(err_buf, err_cap, "Độ dài mã lệnh patch không hợp lệ.");
            return false;
        }
        bool merged = false;
        for (size_t j = 0; j < prep_cnt; j++) {
            if (prep[j].op.rva == ops[i].rva) {
                prep[j].op = ops[i];
                merged = true;
                break;
            }
        }
        if (!merged) {
            if (prep_cnt >= FNP_MAX_BATCH_OPS) {
                set_err(err_buf, err_cap, "Vượt giới hạn số RVA trong 1 batch.");
                return false;
            }
            fnp_memset(&prep[prep_cnt], 0, sizeof(PreparedOp));
            prep[prep_cnt].op = ops[i];
            prep_cnt++;
        }
    }

    // Phase 1: pre-flight read & plausibility validation (zero mutations!)
    for (size_t i = 0; i < prep_cnt; i++) {
        const WriteOp *op = &prep[i].op;
        const OrigEntry *oe = fnp_find_orig(op->rva);
        if (!oe || oe->count != op->count) {
            fnp_snprintf(err_buf, err_cap,
                         "RVA 0x%08llX không khớp bảng STATIC_ORIG/LEGACY_ORIG.",
                         (unsigned long long)op->rva);
            return false;
        }

        int err = 0;
        if (!mem->read_rva(mem->ctx, op->rva, prep[i].prev_words, op->count, &err)) {
            fnp_snprintf(err_buf, err_cap,
                         "Đọc trước khi ghi thất bại tại RVA 0x%08llX (errno=%d).",
                         (unsigned long long)op->rva, err);
            return false;
        }

        if (words_eq(prep[i].prev_words, op->words, op->count)) {
            prep[i].needs_write = false;
            continue;
        }

        if (!force_unknown && !fnp_is_known_words_for_rva(op->rva, prep[i].prev_words, op->count)) {
            fnp_snprintf(err_buf, err_cap,
                         "Từ chối ghi đè byte lạ tại RVA 0x%08llX (đang có 0x%08X, gốc kỳ vọng 0x%08X — có thể trang chưa giải mã xong hoặc sai build; dùng --force nếu cố ý).",
                         (unsigned long long)op->rva, prep[i].prev_words[0], oe->words[0]);
            return false;
        }
        prep[i].needs_write = true;
    }

    // Phase 2: apply writes with automatic reverse rollback on any failure
    size_t applied_indices[FNP_MAX_BATCH_OPS];
    size_t applied_cnt = 0;
    for (size_t i = 0; i < prep_cnt; i++) {
        if (!prep[i].needs_write) continue;
        int err = 0;
        if (!mem->write_rva(mem->ctx, prep[i].op.rva, prep[i].op.words, prep[i].op.count, &err)) {
            size_t rb_ok = 0;
            for (size_t k = applied_cnt; k > 0; k--) {
                size_t idx = applied_indices[k - 1];
                if (mem->write_rva(mem->ctx, prep[idx].op.rva, prep[idx].prev_words, prep[idx].op.count, NULL)) {
                    rb_ok++;
                }
            }
            fnp_snprintf(err_buf, err_cap,
                         "Ghi thất bại tại RVA 0x%08llX (errno=%d); đã hoàn tác %u/%u RVA trước đó.",
                         (unsigned long long)prep[i].op.rva, err,
                         (unsigned int)rb_ok, (unsigned int)applied_cnt);
            return false;
        }
        applied_indices[applied_cnt++] = i;
    }

    if (out_written) *out_written = applied_cnt;
    return true;
}

static bool append_target_ops(WriteOp *ops, size_t *cnt, const PatchTarget *targets,
                              uint8_t target_count, bool enable) {
    for (uint8_t i = 0; i < target_count; i++) {
        if (*cnt >= FNP_MAX_BATCH_OPS) return false;
        WriteOp *w = &ops[*cnt];
        w->rva = targets[i].rva;
        if (enable) {
            w->count = targets[i].count;
            fnp_memcpy(w->words, targets[i].words, (size_t)w->count * sizeof(uint32_t));
        } else {
            const OrigEntry *oe = fnp_find_orig(targets[i].rva);
            if (!oe) return false;
            w->count = oe->count;
            fnp_memcpy(w->words, oe->words, (size_t)w->count * sizeof(uint32_t));
        }
        (*cnt)++;
    }
    return true;
}

static bool append_tier_diff(WriteOp *ops, size_t *cnt, size_t tier_idx,
                             uint8_t cur_lvl, uint8_t want_lvl) {
    if (cur_lvl == want_lvl) return true;
    const TierFeature *tf = &g_tiers[tier_idx];
    if (want_lvl < 1U || want_lvl > tf->level_count) return false;

    if (want_lvl == 1U) {
        if (cur_lvl > 1U && cur_lvl <= tf->level_count) {
            const TierLevel *clv = &tf->levels[cur_lvl - 1U];
            if (clv->targets && clv->target_count > 0) {
                return append_target_ops(ops, cnt, clv->targets, clv->target_count, false);
            }
        }
        return true;
    }

    const TierLevel *wlv = &tf->levels[want_lvl - 1U];
    if (cur_lvl > 1U && cur_lvl <= tf->level_count) {
        const TierLevel *clv = &tf->levels[cur_lvl - 1U];
        if (clv->targets && clv->target_count > 0) {
            // Restore any RVA from cur_lvl not present in want_lvl (e.g. bspeed 3 -> 2 targets)
            for (uint8_t i = 0; i < clv->target_count; i++) {
                bool in_new = false;
                for (uint8_t j = 0; j < wlv->target_count; j++) {
                    if (wlv->targets[j].rva == clv->targets[i].rva) {
                        in_new = true;
                        break;
                    }
                }
                if (!in_new) {
                    if (!append_target_ops(ops, cnt, &clv->targets[i], 1U, false)) return false;
                }
            }
        }
    }

    if (wlv->targets && wlv->target_count > 0) {
        return append_target_ops(ops, cnt, wlv->targets, wlv->target_count, true);
    }
    return true;
}

bool fnp_set_toggle(MemBackend *mem, PatchState *st, size_t toggle_idx, bool enable,
                    bool force_unknown, char *err_buf, size_t err_cap) {
    if (!mem || !st || toggle_idx >= FNP_TOGGLE_COUNT) return false;
    WriteOp ops[FNP_MAX_BATCH_OPS];
    size_t cnt = 0;
    const ToggleFeature *tf = &g_toggles[toggle_idx];
    if (!append_target_ops(ops, &cnt, tf->targets, tf->target_count, enable)) {
        set_err(err_buf, err_cap, "Không thể lập danh sách ghi cho tính năng.");
        return false;
    }
    if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
        fnp_sync_state(mem, st, NULL, 0);
        return false;
    }
    st->toggles[toggle_idx] = enable;
    return true;
}

bool fnp_set_tier(MemBackend *mem, PatchState *st, size_t tier_idx, uint8_t want_level,
                  bool force_unknown, char *err_buf, size_t err_cap) {
    if (!mem || !st || tier_idx >= FNP_TIER_COUNT) return false;
    const TierFeature *tf = &g_tiers[tier_idx];
    if (want_level < 1U || want_level > tf->level_count) {
        set_err(err_buf, err_cap, "Mức chọn nằm ngoài phạm vi hợp lệ.");
        return false;
    }
    if (st->tiers[tier_idx] == want_level) return true;

    WriteOp ops[FNP_MAX_BATCH_OPS];
    size_t cnt = 0;
    if (!append_tier_diff(ops, &cnt, tier_idx, st->tiers[tier_idx], want_level)) {
        set_err(err_buf, err_cap, "Không thể lập danh sách chuyển bậc.");
        return false;
    }
    if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
        fnp_sync_state(mem, st, NULL, 0);
        return false;
    }
    st->tiers[tier_idx] = want_level;
    return true;
}

bool fnp_apply_desired_state(MemBackend *mem, PatchState *st,
                             const bool want_toggles[FNP_TOGGLE_COUNT],
                             const uint8_t want_tiers[FNP_TIER_COUNT],
                             bool force_unknown, char *err_buf, size_t err_cap) {
    if (!mem || !st) return false;

    // Step 1: enable stealth features FIRST (stealth -> stealthDeep -> stealthEscape)
    WriteOp ops[FNP_MAX_BATCH_OPS];
    size_t cnt = 0;
    bool pending_st_on[3] = { false, false, false };
    for (size_t i = 0; i < 3; i++) {
        uint8_t idx = g_stealth_on_order[i];
        bool want = want_toggles ? want_toggles[idx] : false;
        if (want && !st->toggles[idx]) {
            if (!append_target_ops(ops, &cnt, g_toggles[idx].targets, g_toggles[idx].target_count, true)) {
                set_err(err_buf, err_cap, "Lỗi lập batch stealth.");
                return false;
            }
            pending_st_on[i] = true;
        }
    }
    if (cnt > 0) {
        if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
        for (size_t i = 0; i < 3; i++) {
            if (pending_st_on[i]) st->toggles[g_stealth_on_order[i]] = true;
        }
    }

    // Step 2: apply all gameplay toggles + tier diffs
    cnt = 0;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (g_toggles[i].is_stealth) continue;
        bool want = want_toggles ? want_toggles[i] : false;
        if (st->toggles[i] != want) {
            if (!append_target_ops(ops, &cnt, g_toggles[i].targets, g_toggles[i].target_count, want)) {
                set_err(err_buf, err_cap, "Lỗi lập batch gameplay toggle.");
                return false;
            }
        }
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        uint8_t want_lvl = (want_tiers && want_tiers[i] >= 1U) ? want_tiers[i] : 1U;
        if (st->tiers[i] != want_lvl) {
            if (!append_tier_diff(ops, &cnt, i, st->tiers[i], want_lvl)) {
                set_err(err_buf, err_cap, "Lỗi lập batch tier.");
                return false;
            }
        }
    }
    if (cnt > 0) {
        if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
        for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
            if (!g_toggles[i].is_stealth) st->toggles[i] = want_toggles ? want_toggles[i] : false;
        }
        for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
            st->tiers[i] = (want_tiers && want_tiers[i] >= 1U) ? want_tiers[i] : 1U;
        }
    }

    // Step 3: disable stealth features LAST (stealthEscape -> stealthDeep -> stealth)
    cnt = 0;
    bool pending_st_off[3] = { false, false, false };
    for (size_t i = 0; i < 3; i++) {
        uint8_t idx = g_stealth_off_order[i];
        bool want = want_toggles ? want_toggles[idx] : false;
        if (!want && st->toggles[idx]) {
            if (!append_target_ops(ops, &cnt, g_toggles[idx].targets, g_toggles[idx].target_count, false)) {
                set_err(err_buf, err_cap, "Lỗi lập batch tắt stealth.");
                return false;
            }
            pending_st_off[i] = true;
        }
    }
    if (cnt > 0) {
        if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
        for (size_t i = 0; i < 3; i++) {
            if (pending_st_off[i]) st->toggles[g_stealth_off_order[i]] = false;
        }
    }
    return true;
}

bool fnp_disable_group(MemBackend *mem, PatchState *st, const MenuGroup *g,
                       bool force_unknown, size_t *out_disabled,
                       char *err_buf, size_t err_cap) {
    if (out_disabled) *out_disabled = 0;
    if (!mem || !st || !g) return false;

    WriteOp ops[FNP_MAX_BATCH_OPS];
    size_t cnt = 0;
    size_t disabled = 0;

    if (g->is_stealth) {
        for (size_t i = 0; i < 3; i++) {
            uint8_t idx = g_stealth_off_order[i];
            if (st->toggles[idx]) {
                if (!append_target_ops(ops, &cnt, g_toggles[idx].targets, g_toggles[idx].target_count, false)) {
                    set_err(err_buf, err_cap, "Lỗi lập batch tắt nhóm stealth.");
                    return false;
                }
                disabled++;
            }
        }
        if (cnt == 0) return true;
        if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
        for (size_t i = 0; i < 3; i++) st->toggles[g_stealth_off_order[i]] = false;
        if (out_disabled) *out_disabled = disabled;
        return true;
    }

    for (uint8_t i = 0; i < g->item_count; i++) {
        const MenuGroupItem *it = &g->items[i];
        if (it->kind == ITEM_TOGGLE && st->toggles[it->index]) {
            if (!append_target_ops(ops, &cnt, g_toggles[it->index].targets, g_toggles[it->index].target_count, false)) {
                return false;
            }
            disabled++;
        } else if (it->kind == ITEM_TIER && st->tiers[it->index] > 1U) {
            if (!append_tier_diff(ops, &cnt, it->index, st->tiers[it->index], 1U)) {
                return false;
            }
            disabled++;
        }
    }
    if (cnt == 0) return true;
    if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
        fnp_sync_state(mem, st, NULL, 0);
        return false;
    }
    for (uint8_t i = 0; i < g->item_count; i++) {
        const MenuGroupItem *it = &g->items[i];
        if (it->kind == ITEM_TOGGLE) st->toggles[it->index] = false;
        else st->tiers[it->index] = 1U;
    }
    if (out_disabled) *out_disabled = disabled;
    return true;
}

bool fnp_disable_gameplay_only(MemBackend *mem, PatchState *st, bool force_unknown,
                               size_t *out_disabled, char *err_buf, size_t err_cap) {
    if (out_disabled) *out_disabled = 0;
    if (!mem || !st) return false;

    WriteOp ops[FNP_MAX_BATCH_OPS];
    size_t cnt = 0;
    size_t disabled = 0;

    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (!g_toggles[i].is_stealth && st->toggles[i]) {
            if (!append_target_ops(ops, &cnt, g_toggles[i].targets, g_toggles[i].target_count, false)) {
                return false;
            }
            disabled++;
        }
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        if (st->tiers[i] > 1U) {
            if (!append_tier_diff(ops, &cnt, i, st->tiers[i], 1U)) return false;
            disabled++;
        }
    }
    if (cnt == 0) return true;
    if (!fnp_apply_write_ops(mem, ops, cnt, force_unknown, NULL, err_buf, err_cap)) {
        fnp_sync_state(mem, st, NULL, 0);
        return false;
    }
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (!g_toggles[i].is_stealth) st->toggles[i] = false;
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        st->tiers[i] = 1U;
    }
    if (out_disabled) *out_disabled = disabled;
    return true;
}

static bool collect_restore_entries(MemBackend *mem, const OrigEntry *table, size_t count,
                                    WriteOp *game_ops, size_t *game_cnt,
                                    WriteOp *stealth_ops, size_t *stealth_cnt,
                                    char *err_buf, size_t err_cap) {
    for (size_t i = 0; i < count; i++) {
        const OrigEntry *oe = &table[i];
        uint32_t cur[FNP_MAX_INS_WORDS] = {0};
        int err = 0;
        if (!mem->read_rva(mem->ctx, oe->rva, cur, oe->count, &err)) {
            fnp_snprintf(err_buf, err_cap, "Đọc bộ nhớ lỗi khi quét khôi phục tại RVA 0x%08llX (errno=%d).",
                         (unsigned long long)oe->rva, err);
            return false;
        }
        if (!words_eq(cur, oe->words, oe->count)) {
            WriteOp *dst = oe->is_stealth ? stealth_ops : game_ops;
            size_t *cnt = oe->is_stealth ? stealth_cnt : game_cnt;
            if (*cnt >= FNP_MAX_BATCH_OPS) {
                set_err(err_buf, err_cap, "Tràn bộ đệm batch khôi phục.");
                return false;
            }
            dst[*cnt].rva = oe->rva;
            dst[*cnt].count = oe->count;
            fnp_memcpy(dst[*cnt].words, oe->words, (size_t)oe->count * sizeof(uint32_t));
            (*cnt)++;
        }
    }
    return true;
}

bool fnp_restore_all(MemBackend *mem, PatchState *st, bool force_unknown,
                     size_t *out_restored_game, size_t *out_restored_stealth,
                     char *err_buf, size_t err_cap) {
    if (out_restored_game) *out_restored_game = 0;
    if (out_restored_stealth) *out_restored_stealth = 0;
    if (!mem || !st) return false;

    if (mem->recheck_alive && !mem->recheck_alive(mem->ctx)) {
        set_err(err_buf, err_cap, "Tiến trình game không còn chạy.");
        return false;
    }
    if (!fnp_verify_anchors(mem, NULL, NULL)) {
        set_err(err_buf, err_cap, "Chữ ký neo libil2cpp.so không khớp — không thể khôi phục.");
        return false;
    }

    WriteOp game_ops[FNP_MAX_BATCH_OPS];
    WriteOp stealth_ops[FNP_MAX_BATCH_OPS];
    size_t game_cnt = 0;
    size_t stealth_cnt = 0;

    if (!collect_restore_entries(mem, g_static_orig, FNP_STATIC_ORIG_COUNT,
                                 game_ops, &game_cnt, stealth_ops, &stealth_cnt, err_buf, err_cap)) {
        return false;
    }
    if (!collect_restore_entries(mem, g_legacy_orig, FNP_LEGACY_ORIG_COUNT,
                                 game_ops, &game_cnt, stealth_ops, &stealth_cnt, err_buf, err_cap)) {
        return false;
    }

    size_t w_game = 0, w_stealth = 0;
    // Gameplay & legacy gameplay FIRST
    if (game_cnt > 0) {
        if (!fnp_apply_write_ops(mem, game_ops, game_cnt, force_unknown, &w_game, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
    }
    // Stealth & legacy stealth LAST
    if (stealth_cnt > 0) {
        if (!fnp_apply_write_ops(mem, stealth_ops, stealth_cnt, force_unknown, &w_stealth, err_buf, err_cap)) {
            fnp_sync_state(mem, st, NULL, 0);
            return false;
        }
    }

    if (out_restored_game) *out_restored_game = w_game;
    if (out_restored_stealth) *out_restored_stealth = w_stealth;

    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) st->toggles[i] = false;
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) st->tiers[i] = 1U;
    st->synced = true;
    return true;
}
