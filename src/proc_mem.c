#include "proc_mem.h"
#include "build_config.h"
#include "strutil.h"
#include "sys.h"

static bool is_hex_char(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static bool parse_hex_span(const char **p, uint64_t *out) {
    const char *s = *p;
    if (!is_hex_char(*s)) return false;
    uint64_t v = 0;
    size_t digits = 0;
    while (is_hex_char(*s)) {
        uint64_t d;
        if (*s >= '0' && *s <= '9') d = (uint64_t)(*s - '0');
        else if (*s >= 'a' && *s <= 'f') d = (uint64_t)(*s - 'a' + 10);
        else d = (uint64_t)(*s - 'A' + 10);
        if (digits >= 16) return false;
        v = (v << 4) | d;
        digits++;
        s++;
    }
    *out = v;
    *p = s;
    return true;
}

static void skip_spaces(const char **p) {
    while (**p == ' ' || **p == '\t') (*p)++;
}

static void skip_non_spaces(const char **p) {
    while (**p != '\0' && **p != ' ' && **p != '\t' && **p != '\r' && **p != '\n') (*p)++;
}

bool fnp_parse_maps_line(const char *line, VmaEntry *out) {
    if (!line || !out) return false;
    fnp_memset(out, 0, sizeof(*out));

    const char *p = line;
    uint64_t start = 0, end = 0, offset = 0;
    if (!parse_hex_span(&p, &start)) return false;
    if (*p != '-') return false;
    p++;
    if (!parse_hex_span(&p, &end)) return false;
    if (start >= end) return false;
    if (*p != ' ') return false;
    skip_spaces(&p);

    // Permissions: 4 chars, e.g. r-xp
    if (p[0] == '\0' || p[1] == '\0' || p[2] == '\0' || p[3] == '\0') return false;
    out->perm_r = (p[0] == 'r');
    out->perm_w = (p[1] == 'w');
    out->perm_x = (p[2] == 'x');
    p += 4;
    if (*p != ' ' && *p != '\t') return false;
    skip_spaces(&p);

    // File offset
    if (!parse_hex_span(&p, &offset)) return false;
    skip_spaces(&p);

    // Dev (xx:xx)
    if (*p == '\0') return false;
    skip_non_spaces(&p);
    skip_spaces(&p);

    // Inode
    if (*p == '\0') return false;
    skip_non_spaces(&p);
    skip_spaces(&p);

    // Optional path
    size_t i = 0;
    while (p[i] != '\0' && p[i] != '\r' && p[i] != '\n' && i + 1 < sizeof(out->path)) {
        out->path[i] = p[i];
        i++;
    }
    out->path[i] = '\0';
    fnp_trim_inplace(out->path);

    out->start = start;
    out->end = end;
    out->file_offset = offset;
    return true;
}

bool fnp_parse_status_text(const char *text, ProcStatusInfo *out) {
    if (!text || !out) return false;
    fnp_memset(out, 0, sizeof(*out));
    out->tracer_pid = -1;

    bool got_name = false;
    bool got_tracer = false;
    const char *p = text;
    while (*p != '\0') {
        const char *line_start = p;
        while (*p != '\0' && *p != '\n') p++;
        size_t line_len = (size_t)(p - line_start);
        if (*p == '\n') p++;

        char line[192];
        if (line_len >= sizeof(line)) line_len = sizeof(line) - 1;
        fnp_memcpy(line, line_start, line_len);
        line[line_len] = '\0';

        if (fnp_starts_with(line, "Name:")) {
            char *val = line + 5;
            fnp_trim_inplace(val);
            fnp_strlcpy(out->name, val, sizeof(out->name));
            got_name = true;
        } else if (fnp_starts_with(line, "TracerPid:")) {
            char *val = line + 10;
            fnp_trim_inplace(val);
            int32_t tp = -1;
            if (fnp_parse_i32_dec(val, &tp)) {
                out->tracer_pid = tp;
                got_tracer = true;
            }
        } else if (fnp_starts_with(line, "Uid:")) {
            char *val = line + 4;
            fnp_trim_inplace(val);
            // Parse first field (real uid)
            size_t k = 0;
            while (val[k] && val[k] != ' ' && val[k] != '\t') k++;
            val[k] = '\0';
            uint64_t u = 0;
            if (fnp_parse_u64_dec(val, &u)) {
                out->uid = (uint32_t)u;
            }
        }
    }

    out->valid = got_name && got_tracer;
    return out->valid;
}

bool fnp_vmas_cover_range(const VmaEntry *vmas, size_t count, uint64_t addr, size_t len, bool require_exec) {
    if (!vmas || count == 0 || len == 0) return false;
    if (addr > UINT64_MAX - (uint64_t)len) return false;
    uint64_t cur = addr;
    uint64_t target_end = addr + (uint64_t)len;

    // Bounded progress loop: covers contiguous multi-VMA spans if a region is split across pages.
    for (size_t iter = 0; iter < count && cur < target_end; iter++) {
        bool advanced = false;
        for (size_t i = 0; i < count; i++) {
            const VmaEntry *v = &vmas[i];
            if (!v->perm_r) continue;
            if (require_exec && !v->perm_x) continue;
            if (v->start <= cur && v->end > cur) {
                cur = v->end;
                advanced = true;
                break;
            }
        }
        if (!advanced) return false;
    }
    return cur >= target_end;
}

bool fnp_read_proc_cmdline(int pid, char *out, size_t cap) {
    if (pid <= 0 || !out || cap == 0) return false;
    char path[64];
    fnp_snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
    int fd = sys_open(path, FNP_O_RDONLY, 0);
    if (fd < 0) return false;
    fnp_ssize_t n = sys_read(fd, out, cap - 1);
    sys_close(fd);
    if (n <= 0) {
        out[0] = '\0';
        return false;
    }
    // cmdline is NUL-delimited; arg0 is the process/package name.
    out[(size_t)n] = '\0';
    return out[0] != '\0';
}

bool fnp_read_proc_status(int pid, ProcStatusInfo *out) {
    if (pid <= 0 || !out) return false;
    char path[64];
    fnp_snprintf(path, sizeof(path), "/proc/%d/status", pid);
    int fd = sys_open(path, FNP_O_RDONLY, 0);
    if (fd < 0) return false;

    char buf[4096];
    size_t total = 0;
    while (total + 1 < sizeof(buf)) {
        fnp_ssize_t n = sys_read(fd, buf + total, sizeof(buf) - 1 - total);
        if (n <= 0) break;
        total += (size_t)n;
    }
    sys_close(fd);
    buf[total] = '\0';
    return fnp_parse_status_text(buf, out);
}

typedef struct {
    const char *target_pkg;
    int         found_pid;
} PidSearchCtx;

static bool proc_dir_cb(const char *name, void *ctx_ptr) {
    PidSearchCtx *ctx = (PidSearchCtx *)ctx_ptr;
    uint64_t pid_u = 0;
    if (!fnp_parse_u64_dec(name, &pid_u) || pid_u == 0 || pid_u > 2147483647ULL) {
        return true;
    }
    char cmd[256];
    if (fnp_read_proc_cmdline((int)pid_u, cmd, sizeof(cmd))) {
        // Exact match only (avoids :GP7Service / :GP7Worker child processes)
        if (fnp_strcmp(cmd, ctx->target_pkg) == 0) {
            ctx->found_pid = (int)pid_u;
            return false;
        }
    }
    return true;
}

int fnp_find_process_pid(const char *exact_pkg_name) {
    if (!exact_pkg_name || !*exact_pkg_name) return -1;
    PidSearchCtx ctx = { exact_pkg_name, -1 };
    if (sys_list_dir("/proc", proc_dir_cb, &ctx) < 0) {
        return -1;
    }
    return ctx.found_pid;
}

typedef bool (*maps_line_cb)(const VmaEntry *vma, void *ctx);

static bool stream_proc_maps(int pid, maps_line_cb cb, void *ctx) {
    char path[64];
    fnp_snprintf(path, sizeof(path), "/proc/%d/maps", pid);
    int fd = sys_open(path, FNP_O_RDONLY, 0);
    if (fd < 0) return false;

    char rbuf[8192];
    char line[512];
    size_t line_len = 0;
    bool line_overflow = false;
    bool stop = false;

    // Bound iterations to avoid runaway reads on pathological files
    for (int chunks = 0; chunks < 4096 && !stop; chunks++) {
        fnp_ssize_t n = sys_read(fd, rbuf, sizeof(rbuf));
        if (n <= 0) break;
        for (fnp_ssize_t i = 0; i < n; i++) {
            char c = rbuf[i];
            if (c == '\n') {
                if (!line_overflow && line_len > 0) {
                    line[line_len] = '\0';
                    VmaEntry vma;
                    if (fnp_parse_maps_line(line, &vma)) {
                        if (!cb(&vma, ctx)) {
                            stop = true;
                            break;
                        }
                    }
                }
                line_len = 0;
                line_overflow = false;
            } else if (!line_overflow) {
                if (line_len + 1 < sizeof(line)) {
                    line[line_len++] = c;
                } else {
                    line_overflow = true;
                }
            }
        }
    }
    if (!stop && !line_overflow && line_len > 0) {
        line[line_len] = '\0';
        VmaEntry vma;
        if (fnp_parse_maps_line(line, &vma)) {
            cb(&vma, ctx);
        }
    }

    sys_close(fd);
    return true;
}

static bool path_matches_il2cpp_source(const char *path) {
    return fnp_strstr_bool(path, FNP_LIB_NAME) ||
           fnp_strstr_bool(path, "split_config.arm64") ||
           fnp_strstr_bool(path, "base.apk");
}

#define MAX_BASE_CANDIDATES 128U

typedef struct {
    uint64_t base;
    uint64_t exec_start;
    uint64_t exec_end;
    bool     from_exec;
} BaseCandidate;

typedef struct {
    BaseCandidate cands[MAX_BASE_CANDIDATES];
    size_t        count;
} CandidateCollector;

static void add_candidate(CandidateCollector *cc, uint64_t base, uint64_t es, uint64_t ee, bool from_exec) {
    if (base == 0 || cc->count >= MAX_BASE_CANDIDATES) return;
    for (size_t i = 0; i < cc->count; i++) {
        if (cc->cands[i].base == base) {
            if (from_exec && !cc->cands[i].from_exec) {
                cc->cands[i].from_exec = true;
                cc->cands[i].exec_start = es;
                cc->cands[i].exec_end = ee;
            }
            return;
        }
    }
    cc->cands[cc->count].base = base;
    cc->cands[cc->count].exec_start = es;
    cc->cands[cc->count].exec_end = ee;
    cc->cands[cc->count].from_exec = from_exec;
    cc->count++;
}

static bool collect_candidates_cb(const VmaEntry *vma, void *ctx_ptr) {
    CandidateCollector *cc = (CandidateCollector *)ctx_ptr;
    if (!path_matches_il2cpp_source(vma->path)) return true;

    if (vma->perm_x) {
        if (vma->start >= FNP_IL2CPP_TEXT_VA) {
            add_candidate(cc, vma->start - FNP_IL2CPP_TEXT_VA, vma->start, vma->end, true);
        }
        add_candidate(cc, vma->start, vma->start, vma->end, true);
    } else if (vma->perm_r) {
        add_candidate(cc, vma->start, 0, 0, false);
    }
    return true;
}

typedef struct {
    uint64_t        range_start;
    uint64_t        range_end;
    ProcMemSession *session;
} VmaCollector;

static bool collect_text_vmas_cb(const VmaEntry *vma, void *ctx_ptr) {
    VmaCollector *vc = (VmaCollector *)ctx_ptr;
    if (vma->end <= vc->range_start || vma->start >= vc->range_end) return true;
    if (vc->session->text_vma_count < FNP_MAX_TEXT_VMAS) {
        vc->session->text_vmas[vc->session->text_vma_count++] = *vma;
        if (vma->perm_x) {
            if (vc->session->exec_start == 0 || vma->start < vc->session->exec_start) {
                vc->session->exec_start = vma->start;
            }
            if (vma->end > vc->session->exec_end) {
                vc->session->exec_end = vma->end;
            }
        }
    }
    return true;
}

static bool read_raw_exact(int mem_fd, uint64_t addr, void *buf, size_t len, int *out_err) {
    fnp_ssize_t r = sys_pread64(mem_fd, buf, len, addr);
    if (r != (fnp_ssize_t)len) {
        if (out_err) *out_err = (r < 0) ? (int)(-r) : FNP_EIO;
        return false;
    }
    if (out_err) *out_err = 0;
    return true;
}

static bool verify_anchors_at_base(int mem_fd, uint64_t base) {
    if (base == 0 || base > UINT64_MAX - FNP_IL2CPP_TEXT_MAX_RVA) return false;
    uint32_t s1[FNP_SIG1_COUNT] = {0};
    uint32_t s2[FNP_SIG2_COUNT] = {0};
    if (!read_raw_exact(mem_fd, base + FNP_SIG1_RVA, s1, sizeof(s1), NULL)) return false;
    for (size_t i = 0; i < FNP_SIG1_COUNT; i++) {
        if (s1[i] != g_sig1_words[i]) return false;
    }
    if (!read_raw_exact(mem_fd, base + FNP_SIG2_RVA, s2, sizeof(s2), NULL)) return false;
    for (size_t i = 0; i < FNP_SIG2_COUNT; i++) {
        if (s2[i] != g_sig2_words[i]) return false;
    }
    return true;
}

void fnp_session_init(ProcMemSession *s) {
    if (!s) return;
    fnp_memset(s, 0, sizeof(*s));
    s->mem_fd = -1;
}

void fnp_session_close(ProcMemSession *s) {
    if (!s) return;
    if (s->mem_fd >= 0) {
        sys_close(s->mem_fd);
        s->mem_fd = -1;
    }
    s->has_pid = false;
    s->has_base = false;
    s->il2cpp_base = 0;
    s->text_vma_count = 0;
}

bool fnp_session_recheck_identity(ProcMemSession *s) {
    if (!s || !s->has_pid || s->mem_fd < 0) return false;
    char cmd[256];
    if (!fnp_read_proc_cmdline(s->pid, cmd, sizeof(cmd)) ||
        fnp_strcmp(cmd, FNP_TARGET_PKG) != 0) {
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "Tiến trình PID %d đã thoát hoặc không còn là %s.", s->pid, FNP_TARGET_PKG);
        return false;
    }
    fnp_read_proc_status(s->pid, &s->status);
    return true;
}

bool fnp_session_open(ProcMemSession *s, int explicit_pid) {
    if (!s) return false;
    fnp_session_close(s);
    fnp_session_init(s);

    int pid = (explicit_pid > 0) ? explicit_pid : fnp_find_process_pid(FNP_TARGET_PKG);
    if (pid <= 0) {
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "Chưa tìm thấy tiến trình %s đang chạy. Hãy mở game trước rồi thử lại.",
                     FNP_TARGET_PKG);
        return false;
    }

    char cmd[256];
    if (!fnp_read_proc_cmdline(pid, cmd, sizeof(cmd)) ||
        fnp_strcmp(cmd, FNP_TARGET_PKG) != 0) {
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "PID %d không khớp gói mục tiêu %s (thấy: '%s').",
                     pid, FNP_TARGET_PKG, cmd[0] ? cmd : "N/A");
        return false;
    }

    fnp_read_proc_status(pid, &s->status);

    char mem_path[64];
    fnp_snprintf(mem_path, sizeof(mem_path), "/proc/%d/mem", pid);
    int fd = sys_open(mem_path, FNP_O_RDWR, 0);
    if (fd < 0) {
        int err = -fd;
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "Không mở được %s (errno=%d%s). Hãy chạy với quyền root (su -c).",
                     mem_path, err,
                     (err == FNP_EACCES) ? " EACCES" : (err == FNP_ENOENT ? " ENOENT" : ""));
        return false;
    }

    s->has_pid = true;
    s->pid = pid;
    s->mem_fd = fd;

    // Re-check process identity after opening /proc/<pid>/mem to prevent PID reuse race
    if (!fnp_session_recheck_identity(s)) {
        fnp_session_close(s);
        return false;
    }

    CandidateCollector cc;
    fnp_memset(&cc, 0, sizeof(cc));
    if (!stream_proc_maps(pid, collect_candidates_cb, &cc) || cc.count == 0) {
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "Không đọc được vùng nhớ %s trong /proc/%d/maps (game chưa nạp xong libil2cpp.so?).",
                     FNP_LIB_NAME, pid);
        fnp_session_close(s);
        return false;
    }

    // Pass 1: try executable-derived candidates first (skips full-file r--p decoy mmaps)
    // Pass 2: fallback to other candidates only if Pass 1 didn't match, still requiring exec VMA
    uint64_t matched_base = 0;
    for (int pass = 0; pass < 2 && matched_base == 0; pass++) {
        bool want_exec = (pass == 0);
        for (size_t i = 0; i < cc.count; i++) {
            if (cc.cands[i].from_exec != want_exec) continue;
            uint64_t cand = cc.cands[i].base;
            if (!verify_anchors_at_base(fd, cand)) continue;

            // Collect VMAs overlapping [cand + TEXT_MIN_RVA, cand + TEXT_MAX_RVA]
            s->text_vma_count = 0;
            s->exec_start = 0;
            s->exec_end = 0;
            VmaCollector vc = {
                cand + FNP_IL2CPP_TEXT_MIN_RVA,
                cand + FNP_IL2CPP_TEXT_MAX_RVA,
                s
            };
            stream_proc_maps(pid, collect_text_vmas_cb, &vc);

            // Confirm BOTH anchor addresses actually sit inside executable VMAs
            if (fnp_vmas_cover_range(s->text_vmas, s->text_vma_count,
                                     cand + FNP_SIG1_RVA, FNP_SIG1_COUNT * 4U, true) &&
                fnp_vmas_cover_range(s->text_vmas, s->text_vma_count,
                                     cand + FNP_SIG2_RVA, FNP_SIG2_COUNT * 4U, true)) {
                matched_base = cand;
                break;
            }
        }
    }

    if (matched_base == 0) {
        fnp_snprintf(s->last_error, sizeof(s->last_error),
                     "Không tìm thấy %s khớp 2 chữ ký neo build %s trong PID %d (sai build hoặc game chưa giải mã xong).",
                     FNP_LIB_NAME, FNP_TARGET_BUILD, pid);
        fnp_session_close(s);
        return false;
    }

    s->has_base = true;
    s->il2cpp_base = matched_base;
    return true;
}

static bool validate_rva_span(ProcMemSession *s, uint64_t rva, size_t word_count, uint64_t *out_addr) {
    if (!s || !s->has_pid || !s->has_base || s->mem_fd < 0) return false;
    if (word_count == 0 || word_count > FNP_MAX_INS_WORDS) return false;
    if ((rva & 3ULL) != 0) return false;

    uint64_t byte_len = (uint64_t)word_count * 4ULL;
    if (rva < FNP_IL2CPP_TEXT_MIN_RVA || rva > FNP_IL2CPP_TEXT_MAX_RVA ||
        byte_len > FNP_IL2CPP_TEXT_MAX_RVA - rva) {
        return false;
    }
    if (s->il2cpp_base > UINT64_MAX - rva - byte_len) return false;

    uint64_t addr = s->il2cpp_base + rva;
    if (!fnp_vmas_cover_range(s->text_vmas, s->text_vma_count, addr, (size_t)byte_len, true)) {
        return false;
    }
    *out_addr = addr;
    return true;
}

bool fnp_session_read_rva(ProcMemSession *s, uint64_t rva, uint32_t *out_words, size_t word_count, int *out_err) {
    uint64_t addr = 0;
    if (!out_words || !validate_rva_span(s, rva, word_count, &addr)) {
        if (out_err) *out_err = FNP_EINVAL;
        return false;
    }
    return read_raw_exact(s->mem_fd, addr, out_words, word_count * 4U, out_err);
}

bool fnp_session_write_rva(ProcMemSession *s, uint64_t rva, const uint32_t *words, size_t word_count, int *out_err) {
    uint64_t addr = 0;
    if (!words || !validate_rva_span(s, rva, word_count, &addr)) {
        if (out_err) *out_err = FNP_EINVAL;
        return false;
    }
    size_t byte_len = word_count * 4U;
    fnp_ssize_t w = sys_pwrite64(s->mem_fd, words, byte_len, addr);
    if (w != (fnp_ssize_t)byte_len) {
        if (out_err) *out_err = (w < 0) ? (int)(-w) : FNP_EIO;
        return false;
    }
    // Immediate readback verification
    uint32_t verify[FNP_MAX_INS_WORDS] = {0};
    if (!read_raw_exact(s->mem_fd, addr, verify, byte_len, out_err)) {
        return false;
    }
    if (fnp_memcmp(verify, words, byte_len) != 0) {
        if (out_err) *out_err = FNP_EIO;
        return false;
    }
    if (out_err) *out_err = 0;
    return true;
}
