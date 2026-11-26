#ifndef FNP_PROC_MEM_H
#define FNP_PROC_MEM_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define FNP_MAX_TEXT_VMAS 128U

typedef struct {
    uint64_t start;
    uint64_t end;
    uint64_t file_offset;
    bool     perm_r;
    bool     perm_w;
    bool     perm_x;
    char     path[256];
} VmaEntry;

typedef struct {
    bool     valid;
    int32_t  tracer_pid;
    uint32_t uid;
    char     name[64];
} ProcStatusInfo;

typedef struct {
    bool           has_pid;
    int            pid;
    int            mem_fd;      // -1 when closed
    bool           has_base;
    uint64_t       il2cpp_base;
    uint64_t       exec_start;
    uint64_t       exec_end;
    size_t         text_vma_count;
    VmaEntry       text_vmas[FNP_MAX_TEXT_VMAS];
    ProcStatusInfo status;
    char           last_error[256];
} ProcMemSession;

// Pure parsers (unit-testable without /proc)
bool fnp_parse_maps_line(const char *line, VmaEntry *out);
bool fnp_parse_status_text(const char *text, ProcStatusInfo *out);
bool fnp_vmas_cover_range(const VmaEntry *vmas, size_t count, uint64_t addr, size_t len, bool require_exec);

// Live /proc helpers (never uses ptrace)
bool fnp_read_proc_cmdline(int pid, char *out, size_t cap);
bool fnp_read_proc_status(int pid, ProcStatusInfo *out);
int  fnp_find_process_pid(const char *exact_pkg_name);

// Session lifecycle (always pair fnp_session_open with fnp_session_close)
void fnp_session_init(ProcMemSession *s);
bool fnp_session_open(ProcMemSession *s, int explicit_pid);
void fnp_session_close(ProcMemSession *s);
bool fnp_session_recheck_identity(ProcMemSession *s);

// Checked memory I/O on libil2cpp.so .text range (partial I/O = failure)
bool fnp_session_read_rva(ProcMemSession *s, uint64_t rva, uint32_t *out_words, size_t word_count, int *out_err);
bool fnp_session_write_rva(ProcMemSession *s, uint64_t rva, const uint32_t *words, size_t word_count, int *out_err);

#endif // FNP_PROC_MEM_H
