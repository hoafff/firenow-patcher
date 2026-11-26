#include "combos.h"
#include "strutil.h"
#include "sys.h"

static void sanitize_name(char *dst, const char *src, size_t cap) {
    if (!dst || cap == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t out_i = 0;
    for (size_t i = 0; src[i] != '\0' && out_i + 1 < cap; i++) {
        char c = src[i];
        if (c == '\r' || c == '\n') continue;
        dst[out_i++] = c;
    }
    dst[out_i] = '\0';
    fnp_trim_inplace(dst);
}

void fnp_combo_init(SavedCombo *c, const char *name) {
    if (!c) return;
    fnp_memset(c, 0, sizeof(*c));
    sanitize_name(c->name, name, sizeof(c->name));
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) c->tiers[i] = 1U;
}

void fnp_combo_capture(SavedCombo *c, const char *name, const PatchState *st) {
    fnp_combo_init(c, name);
    if (!c || !st) return;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        c->toggles[i] = st->toggles[i];
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        uint8_t lv = st->tiers[i];
        c->tiers[i] = (lv >= 1U && lv <= g_tiers[i].level_count) ? lv : 1U;
    }
}

size_t fnp_combo_count_items(const SavedCombo *c) {
    if (!c) return 0;
    size_t n = 0;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (c->toggles[i]) n++;
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        if (c->tiers[i] > 1U) n++;
    }
    return n;
}

void fnp_combos_init(ComboStore *store) {
    if (!store) return;
    fnp_memset(store, 0, sizeof(*store));
}

int fnp_combos_find(const ComboStore *store, const char *name) {
    if (!store || !name || !*name) return -1;
    for (size_t i = 0; i < store->count; i++) {
        if (fnp_strcmp(store->items[i].name, name) == 0) return (int)i;
    }
    return -1;
}

static void commit_combo(ComboStore *store, const SavedCombo *cur, bool has_cur) {
    if (!has_cur || cur->name[0] == '\0' || store->count >= FNP_MAX_SAVED_COMBOS) return;
    // Avoid duplicates by name
    if (fnp_combos_find(store, cur->name) >= 0) return;
    store->items[store->count++] = *cur;
}

static void parse_toggles_csv(SavedCombo *c, const char *val) {
    const char *p = val;
    while (*p != '\0') {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (*p == '\0') break;
        const char *start = p;
        while (*p != '\0' && *p != ',') p++;
        char tok[48];
        size_t len = (size_t)(p - start);
        if (len >= sizeof(tok)) len = sizeof(tok) - 1;
        fnp_memcpy(tok, start, len);
        tok[len] = '\0';
        fnp_trim_inplace(tok);
        int idx = fnp_find_toggle_by_key(tok);
        if (idx >= 0) c->toggles[idx] = true;
    }
}

static void parse_tiers_csv(SavedCombo *c, const char *val) {
    const char *p = val;
    while (*p != '\0') {
        while (*p == ' ' || *p == '\t' || *p == ',') p++;
        if (*p == '\0') break;
        const char *start = p;
        while (*p != '\0' && *p != ',') p++;
        char tok[64];
        size_t len = (size_t)(p - start);
        if (len >= sizeof(tok)) len = sizeof(tok) - 1;
        fnp_memcpy(tok, start, len);
        tok[len] = '\0';
        fnp_trim_inplace(tok);

        // Expect key:level_index
        char *colon = NULL;
        for (size_t i = 0; tok[i] != '\0'; i++) {
            if (tok[i] == ':') {
                colon = tok + i;
                break;
            }
        }
        if (!colon) continue;
        *colon = '\0';
        char *kstr = tok;
        char *vstr = colon + 1;
        fnp_trim_inplace(kstr);
        fnp_trim_inplace(vstr);

        int tidx = fnp_find_tier_by_key(kstr);
        uint64_t lvl = 0;
        if (tidx >= 0 && fnp_parse_u64_dec(vstr, &lvl) &&
            lvl >= 2 && lvl <= g_tiers[tidx].level_count) {
            c->tiers[tidx] = (uint8_t)lvl;
        }
    }
}

void fnp_combos_parse_text(ComboStore *store, const char *text) {
    if (!store) return;
    fnp_combos_init(store);
    if (!text) return;

    SavedCombo cur;
    bool has_cur = false;
    fnp_combo_init(&cur, "");

    const char *p = text;
    while (*p != '\0') {
        const char *lstart = p;
        while (*p != '\0' && *p != '\n') p++;
        size_t llen = (size_t)(p - lstart);
        if (*p == '\n') p++;

        char line[512];
        if (llen >= sizeof(line)) llen = sizeof(line) - 1;
        fnp_memcpy(line, lstart, llen);
        line[llen] = '\0';
        fnp_trim_inplace(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        if (fnp_strcmp(line, "[combo]") == 0) {
            commit_combo(store, &cur, has_cur);
            fnp_combo_init(&cur, "");
            has_cur = true;
            continue;
        }
        if (!has_cur) continue;

        if (fnp_starts_with(line, "name=")) {
            sanitize_name(cur.name, line + 5, sizeof(cur.name));
        } else if (fnp_starts_with(line, "toggles=")) {
            parse_toggles_csv(&cur, line + 8);
        } else if (fnp_starts_with(line, "tiers=")) {
            parse_tiers_csv(&cur, line + 6);
        }
    }
    commit_combo(store, &cur, has_cur);
}

size_t fnp_combos_serialize(const ComboStore *store, char *out, size_t cap) {
    if (!store || !out || cap == 0) return 0;
    size_t pos = 0;
    pos += fnp_snprintf(out + pos, cap - pos, "# firenow_patcher saved combos (v%s)\n", FNP_VERSION);

    for (size_t i = 0; i < store->count && pos < cap; i++) {
        const SavedCombo *c = &store->items[i];
        pos += fnp_snprintf(out + pos, cap - pos, "\n[combo]\nname=%s\ntoggles=", c->name);
        bool first = true;
        for (size_t t = 0; t < FNP_TOGGLE_COUNT && pos < cap; t++) {
            if (c->toggles[t]) {
                pos += fnp_snprintf(out + pos, cap - pos, "%s%s", first ? "" : ",", g_toggles[t].key);
                first = false;
            }
        }
        if (pos < cap) pos += fnp_snprintf(out + pos, cap - pos, "\ntiers=");
        first = true;
        for (size_t r = 0; r < FNP_TIER_COUNT && pos < cap; r++) {
            if (c->tiers[r] > 1U) {
                pos += fnp_snprintf(out + pos, cap - pos, "%s%s:%u",
                                    first ? "" : ",", g_tiers[r].key, (unsigned int)c->tiers[r]);
                first = false;
            }
        }
        if (pos < cap) pos += fnp_snprintf(out + pos, cap - pos, "\n");
    }

    if (pos >= cap) {
        out[cap - 1] = '\0';
        return cap - 1;
    }
    out[pos] = '\0';
    return pos;
}

bool fnp_combos_load(ComboStore *store, const char *path) {
    if (!store || !path) return false;
    fnp_combos_init(store);
    int fd = sys_open(path, FNP_O_RDONLY, 0);
    if (fd < 0) return false;

    char buf[16384];
    size_t total = 0;
    while (total + 1 < sizeof(buf)) {
        fnp_ssize_t n = sys_read(fd, buf + total, sizeof(buf) - 1 - total);
        if (n <= 0) break;
        total += (size_t)n;
    }
    sys_close(fd);
    buf[total] = '\0';
    fnp_combos_parse_text(store, buf);
    return true;
}

bool fnp_combos_save(const ComboStore *store, const char *dir_path, const char *file_path,
                     char *err_buf, size_t err_cap) {
    if (!store || !file_path) return false;
    if (dir_path && *dir_path) {
        int mr = sys_mkdir(dir_path, 0700);
        if (mr < 0 && mr != -FNP_EEXIST) {
            fnp_snprintf(err_buf, err_cap, "Không tạo được thư mục %s (errno=%d).", dir_path, -mr);
            return false;
        }
    }

    char buf[16384];
    size_t len = fnp_combos_serialize(store, buf, sizeof(buf));
    if (len + 1 >= sizeof(buf)) {
        fnp_snprintf(err_buf, err_cap, "Dữ liệu combo vượt bộ đệm lưu.");
        return false;
    }

    char tmp_path[300];
    fnp_snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", file_path);
    int fd = sys_open(tmp_path, FNP_O_WRONLY | FNP_O_CREAT | FNP_O_TRUNC, 0600);
    if (fd < 0) {
        fnp_snprintf(err_buf, err_cap, "Không mở được file tạm %s (errno=%d).", tmp_path, -fd);
        return false;
    }

    size_t off = 0;
    bool write_ok = true;
    while (off < len) {
        fnp_ssize_t w = sys_write(fd, buf + off, len - off);
        if (w <= 0) {
            write_ok = false;
            break;
        }
        off += (size_t)w;
    }
    sys_close(fd);

    if (!write_ok) {
        sys_unlink(tmp_path);
        fnp_snprintf(err_buf, err_cap, "Ghi file combo thất bại.");
        return false;
    }

    int rr = sys_rename(tmp_path, file_path);
    if (rr < 0) {
        sys_unlink(tmp_path);
        fnp_snprintf(err_buf, err_cap, "Không đổi tên được file combo (%s -> %s, errno=%d).",
                     tmp_path, file_path, -rr);
        return false;
    }
    return true;
}
