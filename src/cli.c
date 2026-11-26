#include "cli.h"
#include "strutil.h"
#include "sys.h"

void fnp_print_usage(const char *prog) {
    const char *p = (prog && *prog) ? prog : "fnp";
    fnp_printf(
        "External Root Patcher v%s (%s %s - /proc/<pid>/mem, không ptrace)\n"
        "Cách dùng:\n"
        "  %s [tùy chọn]                          Mở menu tương tác (bố cục 9 mục như ver4.6.1.lua)\n"
        "  %s status                              Xem PID, TracerPid, base libil2cpp, trạng thái RAM\n"
        "  %s verify                              Kiểm tra 2 neo + 87 RVA gốc + 2 RVA cũ + TracerPid\n"
        "  %s list                                Liệt kê 34 tính năng, khóa CLI và trạng thái hiện tại\n"
        "  %s preset <safe|fast|clear>            Áp dụng 1 trong 3 combo mẫu\n"
        "  %s on <key1> [key2 ...]                Bật 1 hoặc nhiều tính năng toggle\n"
        "  %s off <key1> [key2 ...]               Tắt toggle hoặc đưa tier về Gốc\n"
        "  %s tier <key> <mức|alias>              Chọn bậc cho tính năng tier (vd: tier atk 100k)\n"
        "  %s off-gameplay                        Tắt hết gameplay, giữ nguyên Ẩn dấu vết\n"
        "  %s restore                             Khôi phục toàn bộ 87+2 RVA về gốc (gameplay -> stealth)\n"
        "  %s combo list|save|apply|rename|delete Quản lý combo cá nhân\n"
        "\n"
        "Tùy chọn toàn cục:\n"
        "  --pid <pid>         Chỉ định PID thủ công thay vì tự tìm %s\n"
        "  --data-dir <dir>    Thư mục lưu combo (mặc định: %s)\n"
        "  --no-stealth        Không tự động bật stealth (28 lõi) khi bật gameplay qua CLI\n"
        "  --force             Bỏ qua cảnh báo byte lạ / cho phép tắt stealth khi gameplay đang bật\n",
        FNP_VERSION, FNP_TARGET_PKG, FNP_TARGET_BUILD,
        p, p, p, p, p, p, p, p, p, p, p,
        FNP_TARGET_PKG, FNP_DEFAULT_DATA_DIR
    );
}

static bool connect_and_sync(const CliOptions *opts, ProcMemSession *sess,
                             MemBackend *mem, PatchState *st, char *err_buf, size_t err_cap) {
    if (sess->has_pid && sess->has_base && sess->mem_fd >= 0) {
        if (fnp_session_recheck_identity(sess)) {
            *mem = fnp_backend_from_session(sess);
            if (fnp_sync_state(mem, st, err_buf, err_cap)) {
                return true;
            }
        }
        fnp_session_close(sess);
    }

    if (!fnp_session_open(sess, opts->explicit_pid)) {
        fnp_strlcpy(err_buf, sess->last_error, err_cap);
        return false;
    }
    *mem = fnp_backend_from_session(sess);
    if (!fnp_sync_state(mem, st, err_buf, err_cap)) {
        fnp_session_close(sess);
        return false;
    }
    return true;
}

static void print_active_summary(const PatchState *st) {
    bool any = false;
    for (size_t gi = 0; gi < FNP_MENU_GROUP_COUNT; gi++) {
        const MenuGroup *g = &g_menu_groups[gi];
        bool printed_hdr = false;
        for (uint8_t i = 0; i < g->item_count; i++) {
            const MenuGroupItem *it = &g->items[i];
            if (it->kind == ITEM_TOGGLE && st->toggles[it->index]) {
                if (!printed_hdr) {
                    fnp_printf("[%s]\n", g->title);
                    printed_hdr = true;
                }
                fnp_printf("  - %-14s | %s\n", g_toggles[it->index].key, g_toggles[it->index].short_label);
                any = true;
            } else if (it->kind == ITEM_TIER && st->tiers[it->index] > 1U) {
                const TierFeature *tf = &g_tiers[it->index];
                const TierLevel *lv = &tf->levels[st->tiers[it->index] - 1U];
                if (!printed_hdr) {
                    fnp_printf("[%s]\n", g->title);
                    printed_hdr = true;
                }
                fnp_printf("  - %-14s | %s: %s\n", tf->key, tf->short_label, lv->name);
                any = true;
            }
        }
    }
    if (!any) {
        fnp_printf("Chưa có tính năng nào đang bật.\n");
    }
}

static void print_status_block(const ProcMemSession *sess, const PatchState *st, const ComboStore *combos) {
    char st_detail[96];
    fnp_format_stealth_detail(st, st_detail, sizeof(st_detail));
    size_t active = fnp_state_count_active(st);
    size_t gp = fnp_state_count_active_gameplay(st);

    fnp_printf("============================================\n");
    fnp_printf("Build mục tiêu : %s (%s)\n", FNP_TARGET_PKG, FNP_TARGET_BUILD);
    fnp_printf("PID            : %d (Name: %s, Uid: %u)\n",
               sess->pid, sess->status.valid ? sess->status.name : "?",
               (unsigned int)sess->status.uid);
    fnp_printf("TracerPid      : %d %s\n",
               (int)sess->status.tracer_pid,
               (sess->status.tracer_pid == 0) ? "(SẠCH - không ptrace)" : "(CẢNH BÁO != 0!)");
    fnp_printf("libil2cpp base : 0x%016llX\n", (unsigned long long)sess->il2cpp_base);
    fnp_printf(".text (r-x)    : 0x%016llX - 0x%016llX (%u VMA)\n",
               (unsigned long long)sess->exec_start,
               (unsigned long long)sess->exec_end,
               (unsigned int)sess->text_vma_count);
    fnp_printf("Ẩn dấu vết     : %s\n", st_detail);
    fnp_printf("Đang bật       : %u/%u mục (Gameplay: %u) | Combo lưu: %u\n",
               (unsigned int)active, (unsigned int)FNP_TOTAL_FEATURES,
               (unsigned int)gp, (unsigned int)(combos ? combos->count : 0));
    fnp_printf("============================================\n");
    if (active > 0) {
        print_active_summary(st);
    }
}

static void print_verify_report(const ProcMemSession *sess, const VerifyReport *rep) {
    fnp_printf("=== KIỂM TRA TOÀN VẸN BỘ NHỚ (%s %s) ===\n", FNP_TARGET_PKG, FNP_TARGET_BUILD);
    fnp_printf("PID            : %d | TracerPid: %d\n", sess->pid, (int)sess->status.tracer_pid);
    fnp_printf("libil2cpp base : 0x%016llX\n", (unsigned long long)sess->il2cpp_base);
    fnp_printf("Neo 1 (0x%08llX): %s\n", (unsigned long long)FNP_SIG1_RVA, rep->sig1_ok ? "OK" : "LỖI");
    fnp_printf("Neo 2 (0x%08llX): %s\n", (unsigned long long)FNP_SIG2_RVA, rep->sig2_ok ? "OK" : "LỖI");
    fnp_printf("Đã quét        : %u RVA (%u active + %u legacy)\n",
               (unsigned int)rep->total_checked,
               (unsigned int)FNP_STATIC_ORIG_COUNT,
               (unsigned int)FNP_LEGACY_ORIG_COUNT);
    fnp_printf("  - Khớp gốc   : %u\n", (unsigned int)rep->orig_count);
    fnp_printf("  - Đang patch : %u\n", (unsigned int)rep->patched_count);
    fnp_printf("  - Byte lạ    : %u\n", (unsigned int)rep->unknown_count);
    fnp_printf("  - Lỗi đọc    : %u\n", (unsigned int)rep->read_err_count);

    if (rep->anomaly_count > 0) {
        fnp_printf("Chi tiết bất thường (%u đầu):\n", (unsigned int)rep->anomaly_count);
        for (size_t i = 0; i < rep->anomaly_count; i++) {
            const VerifyAnomaly *a = &rep->anomalies[i];
            fnp_printf("  RVA 0x%08llX%s: gốc=0x%08X, RAM=0x%08X\n",
                       (unsigned long long)a->rva,
                       a->is_legacy ? " [legacy]" : "",
                       a->expected0, a->actual0);
        }
    }
}

static void print_feature_list(const PatchState *st) {
    for (size_t gi = 0; gi < FNP_MENU_GROUP_COUNT; gi++) {
        const MenuGroup *g = &g_menu_groups[gi];
        fnp_printf("\n[%s]\n", g->title);
        for (uint8_t i = 0; i < g->item_count; i++) {
            const MenuGroupItem *it = &g->items[i];
            if (it->kind == ITEM_TOGGLE) {
                const ToggleFeature *tf = &g_toggles[it->index];
                fnp_printf("  [%-5s] %-14s | %s\n",
                           st->toggles[it->index] ? "BẬT" : "TẮT",
                           tf->key, tf->short_label);
            } else {
                const TierFeature *tf = &g_tiers[it->index];
                uint8_t cur = st->tiers[it->index];
                const char *badge = tf->levels[cur - 1U].badge;
                fnp_printf("  [%-5s] %-14s | %s  (mức:",
                           (cur > 1U) ? badge : "Gốc", tf->key, tf->short_label);
                for (uint8_t l = 1; l < tf->level_count; l++) {
                    fnp_printf(" %u=%s", (unsigned int)(l + 1U), tf->levels[l].cli_alias);
                }
                fnp_printf(")\n");
            }
        }
    }
}

// ============================================================================
// Interactive Vietnamese menu (mirrors ver4.6.1.lua 9-line organization)
// ============================================================================

#define FNP_EXIT_OPEN_SHELL 42

static void term_clear(void) {
    fnp_printf("\033[H\033[2J");
}

static int prompt_choice_letter(const char *prompt, int min_v, int max_v, char extra_ch) {
    char line[64];
    for (;;) {
        fnp_printf("%s", prompt);
        int n = sys_readline(line, sizeof(line));
        if (n < 0) return -1;
        fnp_trim_inplace(line);
        if (line[0] == '\0') return -2;
        if (extra_ch != '\0' && line[1] == '\0' &&
            (line[0] == extra_ch || line[0] == (char)(extra_ch - 'a' + 'A'))) {
            return -3;
        }
        int32_t v = 0;
        if (fnp_parse_i32_dec(line, &v) && v >= min_v && v <= max_v) {
            return (int)v;
        }
        fnp_printf("Nhập số từ %d đến %d (hoặc 0 để quay lại).\n", min_v, max_v);
    }
}

static int prompt_choice(const char *prompt, int min_v, int max_v) {
    return prompt_choice_letter(prompt, min_v, max_v, '\0');
}

static void wait_ack(void) {
    char dummy[32];
    fnp_printf("\nNhấn 0 hoặc Enter để quay lại menu: ");
    sys_readline(dummy, sizeof(dummy));
}

static bool interactive_ensure_stealth(MemBackend *mem, PatchState *st, const char *action_desc, bool force) {
    if (st->toggles[g_stealth_on_order[0]]) return true;
    fnp_printf("\n[CẢNH BÁO] Ẩn dấu vết (28 điểm lõi) đang TẮT.\n");
    fnp_printf("Nên bật Ẩn 28đ trước khi %s.\n", action_desc);
    fnp_printf("  1. Bật Ẩn 28đ + Tiếp tục\n");
    fnp_printf("  2. Chỉ tiếp tục (không bật Ẩn)\n");
    fnp_printf("  0. Hủy\n");
    int c = prompt_choice("Chọn [1/2/0]: ", 0, 2);
    if (c != 1 && c != 2) return false;
    if (c == 1) {
        char err[256] = {0};
        if (!fnp_set_toggle(mem, st, g_stealth_on_order[0], true, force, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            return false;
        }
        fnp_printf("-> Đã bật Ẩn dấu vết (28 điểm lõi).\n");
    }
    return true;
}

static bool interactive_apply_preset(MemBackend *mem, PatchState *st,
                                     const bool raw_toggles[FNP_TOGGLE_COUNT],
                                     const uint8_t want_tiers[FNP_TIER_COUNT],
                                     const char *done_msg, bool force) {
    bool want_toggles[FNP_TOGGLE_COUNT];
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) want_toggles[i] = raw_toggles[i];

    size_t st_idx = g_stealth_on_order[0];
    if (!want_toggles[st_idx] && fnp_config_has_gameplay(want_toggles, want_tiers)) {
        fnp_printf("\n[CẢNH BÁO] Combo này không bật Ẩn dấu vết (28 điểm lõi) nhưng có bật gameplay.\n");
        if (st->toggles[st_idx]) {
            fnp_printf("  1. Giữ Ẩn 28đ + Áp dụng\n  2. Tắt Ẩn theo combo\n  0. Hủy\n");
        } else {
            fnp_printf("  1. Bật Ẩn 28đ + Áp dụng\n  2. Áp dụng không Ẩn\n  0. Hủy\n");
        }
        int c = prompt_choice("Chọn [1/2/0]: ", 0, 2);
        if (c != 1 && c != 2) return false;
        if (c == 1) want_toggles[st_idx] = true;
    }

    char err[256] = {0};
    if (!fnp_apply_desired_state(mem, st, want_toggles, want_tiers, force, err, sizeof(err))) {
        fnp_eprintf("[LỖI] %s\n", err);
        return false;
    }
    fnp_printf("-> %s\n", done_msg);
    return true;
}

static void interactive_menu_group(const CliOptions *opts, ProcMemSession *sess,
                                   MemBackend *mem, PatchState *st, const MenuGroup *g) {
    char banner[256] = {0};
    for (;;) {
        char err[256] = {0};
        if (!connect_and_sync(opts, sess, mem, st, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            return;
        }
        char tag[32];
        fnp_format_stealth_tag(st, tag, sizeof(tag));
        size_t active = fnp_state_count_group_active(st, g);

        term_clear();
        if (banner[0] != '\0') {
            fnp_printf("%s\n", banner);
            banner[0] = '\0';
        }
        fnp_printf("--- %s (%u/%u) | %s ---\n", g->title, (unsigned int)active,
                   (unsigned int)g->item_count, tag);
        for (uint8_t i = 0; i < g->item_count; i++) {
            const MenuGroupItem *it = &g->items[i];
            if (it->kind == ITEM_TOGGLE) {
                const ToggleFeature *tf = &g_toggles[it->index];
                fnp_printf("  %2u. [%s] %s\n", (unsigned int)(i + 1U),
                           st->toggles[it->index] ? "BẬT" : "TẮT", tf->short_label);
            } else {
                const TierFeature *tf = &g_tiers[it->index];
                uint8_t lv = st->tiers[it->index];
                if (lv <= 1U) {
                    fnp_printf("  %2u. [Gốc] %s\n", (unsigned int)(i + 1U), tf->short_label);
                } else {
                    fnp_printf("  %2u. [BẬT: %s] %s\n", (unsigned int)(i + 1U),
                               tf->levels[lv - 1U].badge, tf->short_label);
                }
            }
        }
        int max_opt = (int)g->item_count;
        int opt_off_all = -1;
        if (active > 0) {
            opt_off_all = ++max_opt;
            fnp_printf("  %2d. Tắt hết nhóm này (%u mục) [hoặc x]\n", opt_off_all, (unsigned int)active);
        }
        fnp_printf("   0. Quay lại\n");

        int c = prompt_choice_letter("Chọn: ", 0, max_opt, (opt_off_all > 0) ? 'x' : '\0');
        if (c == -1 || c == 0) return;
        if (c == -2) continue;

        if (opt_off_all > 0 && (c == opt_off_all || c == -3)) {
            if (g->is_stealth && st->toggles[g_stealth_on_order[0]]) {
                size_t gp = fnp_state_count_active_gameplay(st);
                if (gp > 0) {
                    fnp_printf("Vẫn còn %u mục gameplay đang BẬT. Vẫn tắt nhóm Ẩn? (1=Có / 0=Hủy): ",
                               (unsigned int)gp);
                    if (prompt_choice("", 0, 1) != 1) continue;
                }
            }
            size_t dis = 0;
            if (fnp_disable_group(mem, st, g, opts->force, &dis, err, sizeof(err))) {
                fnp_snprintf(banner, sizeof(banner), "-> Đã tắt %u mục trong nhóm %s.", (unsigned int)dis, g->title);
            } else {
                fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
            }
            continue;
        }

        const MenuGroupItem *it = &g->items[c - 1];
        if (it->kind == ITEM_TOGGLE) {
            const ToggleFeature *tf = &g_toggles[it->index];
            bool next_val = !st->toggles[it->index];
            if (it->index == g_stealth_on_order[0] && !next_val) {
                size_t gp = fnp_state_count_active_gameplay(st);
                if (gp > 0) {
                    fnp_printf("Vẫn còn %u mục gameplay đang BẬT. Vẫn tắt Ẩn 28đ? (1=Có / 0=Giữ): ",
                               (unsigned int)gp);
                    if (prompt_choice("", 0, 1) != 1) continue;
                }
            } else if (next_val && !tf->is_stealth) {
                if (!interactive_ensure_stealth(mem, st, tf->short_label, opts->force)) continue;
            }
            if (fnp_set_toggle(mem, st, it->index, next_val, opts->force, err, sizeof(err))) {
                fnp_snprintf(banner, sizeof(banner), "-> %s: %s", tf->short_label, next_val ? "BẬT" : "TẮT");
            } else {
                fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
            }
        } else {
            const TierFeature *tf = &g_tiers[it->index];
            term_clear();
            fnp_printf("-- %s --\n", tf->label);
            for (uint8_t d = 0; d < tf->level_count; d++) {
                uint8_t real_lvl = tf->display_order[d];
                const char *mark = (real_lvl == st->tiers[it->index]) ? "-> " : "   ";
                fnp_printf("  %u. %s%s\n", (unsigned int)(d + 1U), mark, tf->levels[real_lvl - 1U].name);
            }
            fnp_printf("  0. Quay lại\n");
            int sc = prompt_choice("Chọn mức: ", 0, (int)tf->level_count);
            if (sc <= 0) continue;
            uint8_t real_lvl = tf->display_order[sc - 1];
            if (real_lvl == st->tiers[it->index]) continue;
            if (real_lvl > 1U) {
                if (!interactive_ensure_stealth(mem, st, tf->short_label, opts->force)) continue;
            }
            if (fnp_set_tier(mem, st, it->index, real_lvl, opts->force, err, sizeof(err))) {
                fnp_snprintf(banner, sizeof(banner), "-> %s: %s", tf->short_label, tf->levels[real_lvl - 1U].name);
            } else {
                fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
            }
        }
    }
}

static void interactive_manage_combos(const CliOptions *opts, const PatchState *st, ComboStore *combos) {
    while (combos->count > 0) {
        fnp_printf("\n-- Quản lý combo cá nhân (%u) --\n", (unsigned int)combos->count);
        for (size_t i = 0; i < combos->count; i++) {
            fnp_printf("  %2u. %s (%u mục)\n", (unsigned int)(i + 1),
                       combos->items[i].name, (unsigned int)fnp_combo_count_items(&combos->items[i]));
        }
        fnp_printf("   0. Quay lại\n");
        int pick = prompt_choice("Chọn combo: ", 0, (int)combos->count);
        if (pick <= 0) return;

        size_t idx = (size_t)(pick - 1);
        fnp_printf("\nQuản lý: %s\n", combos->items[idx].name);
        fnp_printf("  1. Ghi đè bằng trạng thái hiện tại\n");
        fnp_printf("  2. Đổi tên\n");
        fnp_printf("  3. Xóa combo này\n");
        fnp_printf("  0. Quay lại\n");
        int act = prompt_choice("Chọn: ", 0, 3);
        char err[256] = {0};

        if (act == 1) {
            SavedCombo prev = combos->items[idx];
            fnp_combo_capture(&combos->items[idx], prev.name, st);
            if (fnp_combos_save(combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                fnp_printf("-> Đã ghi đè combo: %s\n", prev.name);
            } else {
                combos->items[idx] = prev;
                fnp_eprintf("[LỖI] %s\n", err);
            }
        } else if (act == 2) {
            char name_buf[FNP_COMBO_NAME_CAP];
            fnp_printf("Nhập tên mới: ");
            if (sys_readline(name_buf, sizeof(name_buf)) > 0) {
                fnp_trim_inplace(name_buf);
                if (name_buf[0] == '\0') {
                    fnp_printf("Tên không được để trống.\n");
                } else {
                    int dup = fnp_combos_find(combos, name_buf);
                    if (dup >= 0 && (size_t)dup != idx) {
                        fnp_printf("Đã có combo trùng tên: %s\n", name_buf);
                    } else {
                        char old_name[FNP_COMBO_NAME_CAP];
                        fnp_strlcpy(old_name, combos->items[idx].name, sizeof(old_name));
                        fnp_strlcpy(combos->items[idx].name, name_buf, sizeof(combos->items[idx].name));
                        if (fnp_combos_save(combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                            fnp_printf("-> Đã đổi tên thành: %s\n", name_buf);
                        } else {
                            fnp_strlcpy(combos->items[idx].name, old_name, sizeof(combos->items[idx].name));
                            fnp_eprintf("[LỖI] %s\n", err);
                        }
                    }
                }
            }
        } else if (act == 3) {
            SavedCombo removed = combos->items[idx];
            for (size_t j = idx; j + 1 < combos->count; j++) {
                combos->items[j] = combos->items[j + 1];
            }
            combos->count--;
            if (fnp_combos_save(combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                fnp_printf("-> Đã xóa combo: %s\n", removed.name);
            } else {
                for (size_t j = combos->count; j > idx; j--) {
                    combos->items[j] = combos->items[j - 1];
                }
                combos->items[idx] = removed;
                combos->count++;
                fnp_eprintf("[LỖI] %s\n", err);
            }
        }
    }
}

static void interactive_menu_combos(const CliOptions *opts, ProcMemSession *sess,
                                    MemBackend *mem, PatchState *st, ComboStore *combos) {
    char banner[256] = {0};
    for (;;) {
        char err[256] = {0};
        if (!connect_and_sync(opts, sess, mem, st, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            return;
        }
        term_clear();
        if (banner[0] != '\0') {
            fnp_printf("%s\n", banner);
            banner[0] = '\0';
        }
        fnp_printf("--- Combo nhanh & Cá nhân (%u đã lưu) ---\n", (unsigned int)combos->count);
        int opt = 0;
        for (size_t i = 0; i < FNP_BUILTIN_PRESET_CNT; i++) {
            const PresetDef *p = &g_builtin_presets[i];
            bool cur = fnp_state_matches(st, p->toggles, p->tiers);
            opt++;
            fnp_printf("  %2d. %s%s\n", opt, cur ? "[Đang dùng] " : "[Mẫu] ", p->label);
        }
        for (size_t i = 0; i < combos->count; i++) {
            const SavedCombo *c = &combos->items[i];
            bool cur = fnp_state_matches(st, c->toggles, c->tiers);
            opt++;
            fnp_printf("  %2d. %s%s (%u mục)\n", opt, cur ? "[Đang dùng] " : "[Lưu] ",
                       c->name, (unsigned int)fnp_combo_count_items(c));
        }
        int opt_save = ++opt;
        fnp_printf("  %2d. + Lưu trạng thái hiện tại thành Combo\n", opt_save);
        int opt_manage = -1;
        if (combos->count > 0) {
            opt_manage = ++opt;
            fnp_printf("  %2d. Quản lý combo cá nhân (Ghi đè / Đổi tên / Xóa)\n", opt_manage);
        }
        fnp_printf("   0. Quay lại\n");

        int c = prompt_choice("Chọn: ", 0, opt);
        if (c == -1 || c == 0) return;
        if (c == -2) continue;

        if (c <= (int)FNP_BUILTIN_PRESET_CNT) {
            const PresetDef *p = &g_builtin_presets[c - 1];
            if (interactive_apply_preset(mem, st, p->toggles, p->tiers, p->summary, opts->force)) {
                fnp_snprintf(banner, sizeof(banner), "-> %s", p->summary);
            }
        } else if (c <= (int)(FNP_BUILTIN_PRESET_CNT + combos->count)) {
            const SavedCombo *sc = &combos->items[c - 1 - (int)FNP_BUILTIN_PRESET_CNT];
            char msg[128];
            fnp_snprintf(msg, sizeof(msg), "Đã áp dụng combo: %s", sc->name);
            if (interactive_apply_preset(mem, st, sc->toggles, sc->tiers, msg, opts->force)) {
                fnp_snprintf(banner, sizeof(banner), "-> %s", msg);
            }
        } else if (c == opt_save) {
            char name_buf[FNP_COMBO_NAME_CAP];
            fnp_printf("Đặt tên combo (chạm nút KB để mở bàn phím chữ, đang bật %u mục): ",
                       (unsigned int)fnp_state_count_active(st));
            if (sys_readline(name_buf, sizeof(name_buf)) > 0) {
                fnp_trim_inplace(name_buf);
                if (name_buf[0] == '\0') {
                    fnp_strlcpy(banner, "Tên combo không được để trống.", sizeof(banner));
                    continue;
                }
                int dup = fnp_combos_find(combos, name_buf);
                if (dup >= 0) {
                    SavedCombo prev = combos->items[dup];
                    fnp_combo_capture(&combos->items[dup], name_buf, st);
                    if (fnp_combos_save(combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                        fnp_snprintf(banner, sizeof(banner), "-> Đã ghi đè combo: %s", name_buf);
                    } else {
                        combos->items[dup] = prev;
                        fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
                    }
                } else if (combos->count >= FNP_MAX_SAVED_COMBOS) {
                    fnp_snprintf(banner, sizeof(banner), "Đã đạt giới hạn %u combo.", (unsigned int)FNP_MAX_SAVED_COMBOS);
                } else {
                    fnp_combo_capture(&combos->items[combos->count], name_buf, st);
                    combos->count++;
                    if (fnp_combos_save(combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                        fnp_snprintf(banner, sizeof(banner), "-> Đã lưu combo: %s", name_buf);
                    } else {
                        combos->count--;
                        fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
                    }
                }
            }
        } else if (opt_manage > 0 && c == opt_manage) {
            interactive_manage_combos(opts, st, combos);
        }
    }
}

static void interactive_menu_active_restore(const CliOptions *opts, ProcMemSession *sess,
                                            MemBackend *mem, PatchState *st) {
    char banner[256] = {0};
    for (;;) {
        char err[256] = {0};
        if (!connect_and_sync(opts, sess, mem, st, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            return;
        }
        char tag[32];
        fnp_format_stealth_tag(st, tag, sizeof(tag));
        size_t active = fnp_state_count_active(st);
        size_t gp = fnp_state_count_active_gameplay(st);

        term_clear();
        if (banner[0] != '\0') {
            fnp_printf("%s\n", banner);
            banner[0] = '\0';
        }
        fnp_printf("--- Đang bật & Khôi phục | %u mục | %s ---\n", (unsigned int)active, tag);
        fnp_printf("  1. Xem chi tiết danh sách đang bật (%u mục)\n", (unsigned int)active);
        fnp_printf("  2. Tắt hết Gameplay - Giữ Ẩn dấu vết (%u mục)\n", (unsigned int)gp);
        fnp_printf("  3. Khôi phục mặc định toàn bảng (87+2 RVA)\n");
        fnp_printf("  0. Quay lại\n");

        int c = prompt_choice("Chọn: ", 0, 3);
        if (c == -1 || c == 0) return;
        if (c == -2) continue;

        if (c == 1) {
            term_clear();
            print_active_summary(st);
            wait_ack();
        } else if (c == 2) {
            size_t dis = 0;
            if (fnp_disable_gameplay_only(mem, st, opts->force, &dis, err, sizeof(err))) {
                fnp_snprintf(banner, sizeof(banner), "-> Đã tắt %u mục gameplay (giữ nguyên Ẩn dấu vết).", (unsigned int)dis);
            } else {
                fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
            }
        } else if (c == 3) {
            size_t rg = 0, rs = 0;
            if (fnp_restore_all(mem, st, opts->force, &rg, &rs, err, sizeof(err))) {
                fnp_snprintf(banner, sizeof(banner), "-> Đã khôi phục sạch (%u RVA gameplay + %u RVA stealth).",
                             (unsigned int)rg, (unsigned int)rs);
            } else {
                fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
            }
        }
    }
}

int fnp_run_interactive(const CliOptions *opts) {
    ProcMemSession sess;
    fnp_session_init(&sess);
    MemBackend mem;
    PatchState st;
    fnp_state_init(&st);
    ComboStore combos;
    fnp_combos_load(&combos, opts->combo_path);

    char err[256] = {0};
    if (!connect_and_sync(opts, &sess, &mem, &st, err, sizeof(err))) {
        fnp_eprintf("[LỖI] %s\n", err);
        return 1;
    }

    char banner[256] = {0};
    for (;;) {
        if (!connect_and_sync(opts, &sess, &mem, &st, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            fnp_session_close(&sess);
            return 1;
        }
        char tag[32], brk[32];
        fnp_format_stealth_tag(&st, tag, sizeof(tag));
        fnp_format_stealth_bracket(&st, brk, sizeof(brk));
        size_t active = fnp_state_count_active(&st);

        term_clear();
        if (banner[0] != '\0') {
            fnp_printf("%s\n", banner);
            banner[0] = '\0';
        }
        fnp_printf("============================================\n");
        fnp_printf("Patcher v%s | PID %d | TracerPid %d\n",
                   FNP_VERSION, sess.pid, (int)sess.status.tracer_pid);
        fnp_printf("Build %s | Bật %u/%u | %s\n",
                   FNP_TARGET_BUILD, (unsigned int)active, (unsigned int)FNP_TOTAL_FEATURES, tag);
        fnp_printf("============================================\n");
        fnp_printf(" 1. Combo nhanh & Cá nhân (%u lưu)\n", (unsigned int)combos.count);
        fnp_printf(" 2. %s [%s]\n", g_menu_groups[0].title, brk);
        for (size_t gi = 1; gi < FNP_MENU_GROUP_COUNT; gi++) {
            const MenuGroup *g = &g_menu_groups[gi];
            fnp_printf(" %u. %s (%u/%u)\n", (unsigned int)(gi + 2U), g->title,
                       (unsigned int)fnp_state_count_group_active(&st, g),
                       (unsigned int)g->item_count);
        }
        fnp_printf(" 7. Đang bật & Khôi phục (%u mục)\n", (unsigned int)active);
        fnp_printf(" 8. Kiểm tra kết nối & Verify 89 RVA\n");
        fnp_printf(" 9. Thoát (GIỮ patch - không chạy nền)\n");
        fnp_printf(" 0. Khôi phục sạch về gốc & Thoát\n");

        int c = prompt_choice_letter("Chọn [0-9 | s=Shell]: ", 0, 9, 's');
        if (c == -3) {
            fnp_session_close(&sess);
            return FNP_EXIT_OPEN_SHELL;
        }
        if (c == -1 || c == 9) {
            fnp_printf("Đã đóng menu (giữ nguyên %u mục đang bật; tiến trình patcher thoát hẳn).\n",
                       (unsigned int)fnp_state_count_active(&st));
            fnp_session_close(&sess);
            return 0;
        }
        if (c == -2) continue;

        if (c == 0) {
            size_t rg = 0, rs = 0;
            if (fnp_restore_all(&mem, &st, opts->force, &rg, &rs, err, sizeof(err))) {
                fnp_printf("Đã khôi phục sạch (%u RVA gameplay + %u RVA stealth) và thoát.\n",
                           (unsigned int)rg, (unsigned int)rs);
                fnp_session_close(&sess);
                return 0;
            }
            fnp_snprintf(banner, sizeof(banner), "[LỖI] %s", err);
        } else if (c == 1) {
            interactive_menu_combos(opts, &sess, &mem, &st, &combos);
        } else if (c >= 2 && c <= 6) {
            interactive_menu_group(opts, &sess, &mem, &st, &g_menu_groups[c - 2]);
        } else if (c == 7) {
            interactive_menu_active_restore(opts, &sess, &mem, &st);
        } else if (c == 8) {
            term_clear();
            print_status_block(&sess, &st, &combos);
            VerifyReport rep;
            fnp_verify_all(&mem, &rep);
            print_verify_report(&sess, &rep);
            wait_ack();
        }
    }
}

// ============================================================================
// One-shot CLI execution (applies & exits immediately -> zero background proc)
// ============================================================================

static void emit_state_kv_live(const ProcMemSession *sess, const PatchState *st, const ComboStore *combos) {
    fnp_printf("ok=1\n");
    fnp_printf("pid=%d\n", sess->pid);
    fnp_printf("tracer=%d\n", (int)sess->status.tracer_pid);
    fnp_printf("base=0x%016llX\n", (unsigned long long)sess->il2cpp_base);
    fnp_printf("active=%u\n", (unsigned int)fnp_state_count_active(st));
    fnp_printf("gameplay=%u\n", (unsigned int)fnp_state_count_active_gameplay(st));
    for (size_t i = 0; i < FNP_BUILTIN_PRESET_CNT; i++) {
        const PresetDef *p = &g_builtin_presets[i];
        fnp_printf("p.%s=%d\n", p->cli_name, fnp_state_matches(st, p->toggles, p->tiers) ? 1 : 0);
    }
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        fnp_printf("t.%s=%d\n", g_toggles[i].key, st->toggles[i] ? 1 : 0);
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        fnp_printf("r.%s=%u\n", g_tiers[i].key, (unsigned int)st->tiers[i]);
    }
    for (size_t i = 0; i < combos->count; i++) {
        const SavedCombo *c = &combos->items[i];
        fnp_printf("c.%u=%s|%u|%d\n", (unsigned int)i, c->name,
                   (unsigned int)fnp_combo_count_items(c),
                   fnp_state_matches(st, c->toggles, c->tiers) ? 1 : 0);
    }
}

static void emit_state_kv_err(const char *err_msg, const ComboStore *combos) {
    fnp_printf("ok=0\n");
    fnp_printf("err=%s\n", err_msg ? err_msg : "");
    for (size_t i = 0; i < combos->count; i++) {
        const SavedCombo *c = &combos->items[i];
        fnp_printf("c.%u=%s|%u|0\n", (unsigned int)i, c->name,
                   (unsigned int)fnp_combo_count_items(c));
    }
}

static void emit_state_kv_connect(const CliOptions *opts, const ComboStore *combos) {
    ProcMemSession sess;
    fnp_session_init(&sess);
    MemBackend mem;
    PatchState st;
    fnp_state_init(&st);
    char err[256] = {0};
    if (connect_and_sync(opts, &sess, &mem, &st, err, sizeof(err))) {
        emit_state_kv_live(&sess, &st, combos);
        fnp_session_close(&sess);
    } else {
        emit_state_kv_err(err, combos);
    }
}

static bool cli_auto_enable_stealth_if_needed(const CliOptions *opts, MemBackend *mem, PatchState *st,
                                              char *err, size_t err_cap) {
    if (opts->no_stealth || st->toggles[g_stealth_on_order[0]]) return true;
    fnp_printf("[Tự động] Bật Ẩn dấu vết (28 điểm lõi) trước khi bật gameplay...\n");
    return fnp_set_toggle(mem, st, g_stealth_on_order[0], true, opts->force, err, err_cap);
}

int fnp_run_command(const CliOptions *opts, int argc, char **argv) {
    const char *cmd = argv[0];
    if (fnp_strcasecmp(cmd, "help") == 0 || fnp_strcmp(cmd, "-h") == 0 || fnp_strcmp(cmd, "--help") == 0) {
        fnp_print_usage("fnp");
        return 0;
    }

    ComboStore combos;
    fnp_combos_load(&combos, opts->combo_path);

    // Offline combo management commands that do not require the game running
    if (fnp_strcasecmp(cmd, "combo") == 0) {
        if (argc < 2) {
            fnp_eprintf("Cách dùng: combo list | save <tên> | apply <tên> | rename <cũ> <mới> | delete <tên>\n");
            return 2;
        }
        const char *sub = argv[1];
        char err[256] = {0};
        if (fnp_strcasecmp(sub, "list") == 0) {
            if (combos.count == 0) {
                fnp_printf("Chưa có combo cá nhân nào trong %s.\n", opts->combo_path);
                return 0;
            }
            for (size_t i = 0; i < combos.count; i++) {
                fnp_printf("  %2u. %s (%u mục)\n", (unsigned int)(i + 1),
                           combos.items[i].name, (unsigned int)fnp_combo_count_items(&combos.items[i]));
            }
            return 0;
        }
        if (fnp_strcasecmp(sub, "delete") == 0) {
            int drc = 0;
            if (argc < 3) { fnp_eprintf("Thiếu tên combo cần xóa.\n"); drc = 2; }
            else {
                int idx = fnp_combos_find(&combos, argv[2]);
                if (idx < 0) { fnp_eprintf("Không tìm thấy combo '%s'.\n", argv[2]); drc = 1; }
                else {
                    for (size_t j = (size_t)idx; j + 1 < combos.count; j++) combos.items[j] = combos.items[j + 1];
                    combos.count--;
                    if (!fnp_combos_save(&combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        drc = 1;
                    } else {
                        fnp_printf("Đã xóa combo '%s'.\n", argv[2]);
                    }
                }
            }
            if (opts->emit_kv) {
                fnp_printf("---FNP_KV---\n");
                emit_state_kv_connect(opts, &combos);
            }
            return drc;
        }
        if (fnp_strcasecmp(sub, "rename") == 0) {
            int rrc = 0;
            if (argc < 4) { fnp_eprintf("Cách dùng: combo rename <tên_cũ> <tên_mới>\n"); rrc = 2; }
            else {
                int idx = fnp_combos_find(&combos, argv[2]);
                if (idx < 0) { fnp_eprintf("Không tìm thấy combo '%s'.\n", argv[2]); rrc = 1; }
                else if (fnp_combos_find(&combos, argv[3]) >= 0) {
                    fnp_eprintf("Combo '%s' đã tồn tại.\n", argv[3]);
                    rrc = 1;
                } else {
                    fnp_strlcpy(combos.items[idx].name, argv[3], sizeof(combos.items[idx].name));
                    if (!fnp_combos_save(&combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        rrc = 1;
                    } else {
                        fnp_printf("Đã đổi tên '%s' -> '%s'.\n", argv[2], argv[3]);
                    }
                }
            }
            if (opts->emit_kv) {
                fnp_printf("---FNP_KV---\n");
                emit_state_kv_connect(opts, &combos);
            }
            return rrc;
        }
    }

    // Machine-readable state dump for external UI frontends (always exits 0, reports ok=0/1)
    if (fnp_strcasecmp(cmd, "state-kv") == 0) {
        emit_state_kv_connect(opts, &combos);
        return 0;
    }

    // All remaining commands attach to live com.dxx.firenow process via /proc/<pid>/mem
    ProcMemSession sess;
    fnp_session_init(&sess);
    MemBackend mem;
    PatchState st;
    fnp_state_init(&st);
    char err[256] = {0};

    if (!connect_and_sync(opts, &sess, &mem, &st, err, sizeof(err))) {
        fnp_eprintf("[LỖI] %s\n", err);
        if (opts->emit_kv) {
            fnp_printf("---FNP_KV---\n");
            emit_state_kv_err(err, &combos);
        }
        return 1;
    }

    int rc = 0;

    if (fnp_strcasecmp(cmd, "status") == 0) {
        print_status_block(&sess, &st, &combos);
    } else if (fnp_strcasecmp(cmd, "verify") == 0) {
        VerifyReport rep;
        bool ok = fnp_verify_all(&mem, &rep);
        print_verify_report(&sess, &rep);
        rc = (ok && sess.status.tracer_pid == 0) ? 0 : 1;
    } else if (fnp_strcasecmp(cmd, "list") == 0) {
        print_feature_list(&st);
    } else if (fnp_strcasecmp(cmd, "preset") == 0) {
        if (argc < 2) {
            fnp_eprintf("Cách dùng: preset <safe|fast|clear>\n");
            rc = 2;
        } else {
            int pi = fnp_find_preset_by_name(argv[1]);
            if (pi < 0) {
                fnp_eprintf("Preset không hợp lệ '%s' (chọn: safe, fast, clear).\n", argv[1]);
                rc = 2;
            } else {
                const PresetDef *p = &g_builtin_presets[pi];
                if (!fnp_apply_desired_state(&mem, &st, p->toggles, p->tiers, opts->force, err, sizeof(err))) {
                    fnp_eprintf("[LỖI] %s\n", err);
                    rc = 1;
                } else {
                    fnp_printf("OK: %s\n", p->summary);
                }
            }
        }
    } else if (fnp_strcasecmp(cmd, "on") == 0) {
        if (argc < 2) {
            fnp_eprintf("Cách dùng: on <key1> [key2 ...]\n");
            rc = 2;
        } else {
            bool needs_stealth = false;
            int idxs[32];
            int nkeys = 0;
            for (int i = 1; i < argc && nkeys < 32; i++) {
                int ti = fnp_find_toggle_by_key(argv[i]);
                if (ti < 0) {
                    fnp_eprintf("Không tìm thấy toggle key '%s' (xem danh sách bằng lệnh 'list').\n", argv[i]);
                    rc = 2;
                    break;
                }
                idxs[nkeys++] = ti;
                if (!g_toggles[ti].is_stealth) needs_stealth = true;
            }
            if (rc == 0) {
                if (needs_stealth && !cli_auto_enable_stealth_if_needed(opts, &mem, &st, err, sizeof(err))) {
                    fnp_eprintf("[LỖI] %s\n", err);
                    rc = 1;
                }
                for (int i = 0; i < nkeys && rc == 0; i++) {
                    int ti = idxs[i];
                    if (!fnp_set_toggle(&mem, &st, (size_t)ti, true, opts->force, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s: %s\n", g_toggles[ti].key, err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: %s = BẬT (%s)\n", g_toggles[ti].key, g_toggles[ti].short_label);
                    }
                }
            }
        }
    } else if (fnp_strcasecmp(cmd, "off") == 0) {
        if (argc < 2) {
            fnp_eprintf("Cách dùng: off <key1> [key2 ...]\n");
            rc = 2;
        } else {
            for (int i = 1; i < argc && rc == 0; i++) {
                int ti = fnp_find_toggle_by_key(argv[i]);
                if (ti >= 0) {
                    if ((size_t)ti == g_stealth_on_order[0] && !opts->force &&
                        fnp_state_count_active_gameplay(&st) > 0) {
                        fnp_eprintf("[TỪ CHỐI] Còn %u mục gameplay đang BẬT. Hãy chạy 'off-gameplay' trước hoặc thêm --force.\n",
                                    (unsigned int)fnp_state_count_active_gameplay(&st));
                        rc = 1;
                        break;
                    }
                    if (!fnp_set_toggle(&mem, &st, (size_t)ti, false, opts->force, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s: %s\n", g_toggles[ti].key, err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: %s = TẮT\n", g_toggles[ti].key);
                    }
                } else {
                    int ri = fnp_find_tier_by_key(argv[i]);
                    if (ri < 0) {
                        fnp_eprintf("Không tìm thấy key '%s'.\n", argv[i]);
                        rc = 2;
                    } else if (!fnp_set_tier(&mem, &st, (size_t)ri, 1U, opts->force, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s: %s\n", g_tiers[ri].key, err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: %s = Gốc (TẮT)\n", g_tiers[ri].key);
                    }
                }
            }
        }
    } else if (fnp_strcasecmp(cmd, "tier") == 0) {
        if (argc < 3) {
            fnp_eprintf("Cách dùng: tier <key> <mức_hoặc_alias>\n");
            rc = 2;
        } else {
            int ri = fnp_find_tier_by_key(argv[1]);
            if (ri < 0) {
                fnp_eprintf("Không tìm thấy tier key '%s'.\n", argv[1]);
                rc = 2;
            } else {
                const TierFeature *tf = &g_tiers[ri];
                int lvl = fnp_parse_tier_level(tf, argv[2]);
                if (lvl <= 0) {
                    fnp_eprintf("Mức '%s' không hợp lệ cho %s (hợp lệ: off", argv[2], tf->key);
                    for (uint8_t l = 1; l < tf->level_count; l++) {
                        fnp_eprintf(", %u/%s", (unsigned int)(l + 1U), tf->levels[l].cli_alias);
                    }
                    fnp_eprintf(").\n");
                    rc = 2;
                } else {
                    if (lvl > 1 && !cli_auto_enable_stealth_if_needed(opts, &mem, &st, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        rc = 1;
                    } else if (!fnp_set_tier(&mem, &st, (size_t)ri, (uint8_t)lvl, opts->force, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: %s = %s\n", tf->key, tf->levels[lvl - 1].name);
                    }
                }
            }
        }
    } else if (fnp_strcasecmp(cmd, "off-group") == 0) {
        if (argc < 2) {
            fnp_eprintf("Cách dùng: off-group <stealth|combat|weapon|survival|farm>\n");
            rc = 2;
        } else {
            const MenuGroup *found = NULL;
            for (size_t gi = 0; gi < FNP_MENU_GROUP_COUNT; gi++) {
                if (fnp_strcasecmp(g_menu_groups[gi].id, argv[1]) == 0) {
                    found = &g_menu_groups[gi];
                    break;
                }
            }
            if (!found) {
                fnp_eprintf("Không tìm thấy nhóm '%s'.\n", argv[1]);
                rc = 2;
            } else if (found->is_stealth && !opts->force &&
                       fnp_state_count_active_gameplay(&st) > 0) {
                fnp_eprintf("[TỪ CHỐI] Còn %u mục gameplay đang BẬT. Tắt gameplay trước hoặc thêm --force.\n",
                            (unsigned int)fnp_state_count_active_gameplay(&st));
                rc = 1;
            } else {
                size_t dis = 0;
                if (!fnp_disable_group(&mem, &st, found, opts->force, &dis, err, sizeof(err))) {
                    fnp_eprintf("[LỖI] %s\n", err);
                    rc = 1;
                } else {
                    fnp_printf("OK: Đã tắt %u mục trong nhóm %s.\n", (unsigned int)dis, found->title);
                }
            }
        }
    } else if (fnp_strcasecmp(cmd, "off-gameplay") == 0) {
        size_t dis = 0;
        if (!fnp_disable_gameplay_only(&mem, &st, opts->force, &dis, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            rc = 1;
        } else {
            fnp_printf("OK: Đã tắt %u mục gameplay (giữ nguyên Ẩn dấu vết).\n", (unsigned int)dis);
        }
    } else if (fnp_strcasecmp(cmd, "restore") == 0) {
        size_t rg = 0, rs = 0;
        if (!fnp_restore_all(&mem, &st, opts->force, &rg, &rs, err, sizeof(err))) {
            fnp_eprintf("[LỖI] %s\n", err);
            rc = 1;
        } else {
            fnp_printf("OK: Đã khôi phục sạch (%u RVA gameplay + %u RVA stealth).\n",
                       (unsigned int)rg, (unsigned int)rs);
        }
    } else if (fnp_strcasecmp(cmd, "combo") == 0) {
        const char *sub = argv[1];
        if (fnp_strcasecmp(sub, "save") == 0) {
            if (argc < 3) { fnp_eprintf("Thiếu tên combo cần lưu.\n"); rc = 2; }
            else {
                int dup = fnp_combos_find(&combos, argv[2]);
                if (dup >= 0) {
                    fnp_combo_capture(&combos.items[dup], argv[2], &st);
                } else if (combos.count >= FNP_MAX_SAVED_COMBOS) {
                    fnp_eprintf("Đã đạt giới hạn %u combo.\n", (unsigned int)FNP_MAX_SAVED_COMBOS);
                    rc = 1;
                } else {
                    fnp_combo_capture(&combos.items[combos.count++], argv[2], &st);
                }
                if (rc == 0) {
                    if (!fnp_combos_save(&combos, opts->data_dir, opts->combo_path, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: Đã lưu combo '%s' (%u mục).\n",
                                   argv[2], (unsigned int)fnp_state_count_active(&st));
                    }
                }
            }
        } else if (fnp_strcasecmp(sub, "apply") == 0) {
            if (argc < 3) { fnp_eprintf("Thiếu tên combo cần áp dụng.\n"); rc = 2; }
            else {
                int idx = fnp_combos_find(&combos, argv[2]);
                if (idx < 0) {
                    fnp_eprintf("Không tìm thấy combo '%s'.\n", argv[2]);
                    rc = 1;
                } else {
                    bool want_toggles[FNP_TOGGLE_COUNT];
                    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
                        want_toggles[i] = combos.items[idx].toggles[i];
                    }
                    if (!opts->no_stealth && !want_toggles[g_stealth_on_order[0]] &&
                        fnp_config_has_gameplay(want_toggles, combos.items[idx].tiers)) {
                        fnp_printf("[Tự động] Combo có gameplay nhưng tắt Ẩn 28đ -> tự động bật Ẩn 28đ (thêm --no-stealth nếu muốn bỏ qua).\n");
                        want_toggles[g_stealth_on_order[0]] = true;
                    }
                    if (!fnp_apply_desired_state(&mem, &st, want_toggles, combos.items[idx].tiers,
                                                 opts->force, err, sizeof(err))) {
                        fnp_eprintf("[LỖI] %s\n", err);
                        rc = 1;
                    } else {
                        fnp_printf("OK: Đã áp dụng combo '%s'.\n", combos.items[idx].name);
                    }
                }
            }
        } else {
            fnp_eprintf("Lệnh combo không hợp lệ '%s'.\n", sub);
            rc = 2;
        }
    } else {
        fnp_eprintf("Lệnh không hợp lệ '%s'. Chạy 'help' để xem hướng dẫn.\n", cmd);
        rc = 2;
    }

    if (opts->emit_kv) {
        fnp_printf("---FNP_KV---\n");
        if (fnp_session_recheck_identity(&sess) && fnp_sync_state(&mem, &st, NULL, 0)) {
            emit_state_kv_live(&sess, &st, &combos);
        } else {
            emit_state_kv_err("Không đồng bộ lại được sau khi thực thi.", &combos);
        }
    }

    fnp_session_close(&sess);
    return rc;
}
