#include "sys.h"
#include "strutil.h"

#define SYS_mkdirat     34
#define SYS_unlinkat    35
#define SYS_renameat    38
#define SYS_openat      56
#define SYS_close       57
#define SYS_getdents64  61
#define SYS_read        63
#define SYS_write       64
#define SYS_pread64     67
#define SYS_pwrite64    68
#define SYS_exit_group  94
#define SYS_getpid      172
#define SYS_getuid      174

#define AT_FDCWD            (-100)
#define LINUX_O_RDONLY      0
#define LINUX_O_WRONLY      1
#define LINUX_O_RDWR        2
#define LINUX_O_CREAT       0100
#define LINUX_O_TRUNC       01000
#define ARM64_O_DIRECTORY   040000

static inline int64_t sc6(int64_t num, int64_t a0, int64_t a1, int64_t a2,
                          int64_t a3, int64_t a4, int64_t a5) {
    register int64_t x8 __asm__("x8") = num;
    register int64_t x0 __asm__("x0") = a0;
    register int64_t x1 __asm__("x1") = a1;
    register int64_t x2 __asm__("x2") = a2;
    register int64_t x3 __asm__("x3") = a3;
    register int64_t x4 __asm__("x4") = a4;
    register int64_t x5 __asm__("x5") = a5;
    __asm__ volatile("svc #0"
                     : "+r"(x0)
                     : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
                     : "memory");
    return x0;
}

static int translate_open_flags(int flags) {
    int out = 0;
    int acc = flags & 0x03;
    if (acc == FNP_O_WRONLY) out |= LINUX_O_WRONLY;
    else if (acc == FNP_O_RDWR) out |= LINUX_O_RDWR;
    else out |= LINUX_O_RDONLY;
    if (flags & FNP_O_CREAT) out |= LINUX_O_CREAT;
    if (flags & FNP_O_TRUNC) out |= LINUX_O_TRUNC;
    return out;
}

int sys_open(const char *path, int flags, unsigned int mode) {
    if (!path) return -FNP_EINVAL;
    int64_t r;
    do {
        r = sc6(SYS_openat, AT_FDCWD, (int64_t)(uintptr_t)path,
                translate_open_flags(flags), (int64_t)mode, 0, 0);
    } while (r == -FNP_EINTR);
    return (int)r;
}

int sys_close(int fd) {
    if (fd < 0) return -FNP_EINVAL;
    return (int)sc6(SYS_close, fd, 0, 0, 0, 0, 0);
}

fnp_ssize_t sys_read(int fd, void *buf, size_t count) {
    int64_t r;
    do {
        r = sc6(SYS_read, fd, (int64_t)(uintptr_t)buf, (int64_t)count, 0, 0, 0);
    } while (r == -FNP_EINTR);
    return r;
}

fnp_ssize_t sys_write(int fd, const void *buf, size_t count) {
    int64_t r;
    do {
        r = sc6(SYS_write, fd, (int64_t)(uintptr_t)buf, (int64_t)count, 0, 0, 0);
    } while (r == -FNP_EINTR);
    return r;
}

fnp_ssize_t sys_pread64(int fd, void *buf, size_t count, uint64_t offset) {
    int64_t r;
    do {
        r = sc6(SYS_pread64, fd, (int64_t)(uintptr_t)buf, (int64_t)count,
                (int64_t)offset, 0, 0);
    } while (r == -FNP_EINTR);
    return r;
}

fnp_ssize_t sys_pwrite64(int fd, const void *buf, size_t count, uint64_t offset) {
    int64_t r;
    do {
        r = sc6(SYS_pwrite64, fd, (int64_t)(uintptr_t)buf, (int64_t)count,
                (int64_t)offset, 0, 0);
    } while (r == -FNP_EINTR);
    return r;
}

int sys_mkdir(const char *path, unsigned int mode) {
    if (!path) return -FNP_EINVAL;
    return (int)sc6(SYS_mkdirat, AT_FDCWD, (int64_t)(uintptr_t)path, (int64_t)mode, 0, 0, 0);
}

int sys_rename(const char *oldpath, const char *newpath) {
    if (!oldpath || !newpath) return -FNP_EINVAL;
    return (int)sc6(SYS_renameat, AT_FDCWD, (int64_t)(uintptr_t)oldpath,
                    AT_FDCWD, (int64_t)(uintptr_t)newpath, 0, 0);
}

int sys_unlink(const char *path) {
    if (!path) return -FNP_EINVAL;
    return (int)sc6(SYS_unlinkat, AT_FDCWD, (int64_t)(uintptr_t)path, 0, 0, 0, 0);
}

typedef struct {
    uint64_t d_ino;
    int64_t  d_off;
    uint16_t d_reclen;
    uint8_t  d_type;
    char     d_name[];
} linux_dirent64;

int sys_list_dir(const char *path, fnp_dir_cb cb, void *ctx) {
    if (!path || !cb) return -FNP_EINVAL;
    int64_t fd = sc6(SYS_openat, AT_FDCWD, (int64_t)(uintptr_t)path,
                     LINUX_O_RDONLY | ARM64_O_DIRECTORY, 0, 0, 0);
    if (fd < 0) return (int)fd;

    __attribute__((aligned(8))) uint8_t buf[4096];
    int status = 0;
    for (;;) {
        int64_t nread = sc6(SYS_getdents64, fd, (int64_t)(uintptr_t)buf, sizeof(buf), 0, 0, 0);
        if (nread < 0) {
            if (nread == -FNP_EINTR) continue;
            status = (int)nread;
            break;
        }
        if (nread == 0) break;

        int64_t pos = 0;
        bool stop = false;
        while (pos + (int64_t)offsetof(linux_dirent64, d_name) < nread) {
            const linux_dirent64 *de = (const linux_dirent64 *)(buf + pos);
            if (de->d_reclen < offsetof(linux_dirent64, d_name) + 1 ||
                pos + (int64_t)de->d_reclen > nread) {
                status = -FNP_EIO;
                stop = true;
                break;
            }
            if (!cb(de->d_name, ctx)) {
                stop = true;
                break;
            }
            pos += de->d_reclen;
        }
        if (stop) break;
    }

    sys_close((int)fd);
    return status;
}

uint32_t sys_getuid(void) {
    return (uint32_t)sc6(SYS_getuid, 0, 0, 0, 0, 0, 0);
}

int sys_getpid(void) {
    return (int)sc6(SYS_getpid, 0, 0, 0, 0, 0, 0);
}

void sys_exit(int code) {
    sc6(SYS_exit_group, code, 0, 0, 0, 0, 0);
    for (;;) {}
}

void sys_write_fd(int fd, const char *s, size_t len) {
    size_t off = 0;
    while (off < len) {
        fnp_ssize_t w = sys_write(fd, s + off, len - off);
        if (w <= 0) break;
        off += (size_t)w;
    }
}

void sys_puts(const char *s) {
    if (!s) return;
    sys_write_fd(1, s, fnp_strlen(s));
}

void sys_eputs(const char *s) {
    if (!s) return;
    sys_write_fd(2, s, fnp_strlen(s));
}

int sys_readline(char *buf, size_t cap) {
    if (!buf || cap == 0) return -1;
    size_t len = 0;
    bool got_any = false;
    for (;;) {
        char c = 0;
        fnp_ssize_t r = sys_read(0, &c, 1);
        if (r < 0) return -1;
        if (r == 0) {
            if (!got_any) return -1;
            break;
        }
        got_any = true;
        if (c == '\n') break;
        if (c == '\r') continue;
        if (len + 1 < cap) {
            buf[len++] = c;
        }
    }
    buf[len] = '\0';
    return (int)len;
}

__attribute__((used)) void fnp_entry_c(uint64_t *sp) {
    int argc = (int)sp[0];
    char **argv = (char **)(sp + 1);
    int rc = app_main(argc, argv);
    sys_exit(rc);
}

__attribute__((naked, used)) void _start(void) {
    __asm__ volatile(
        "mov x0, sp\n"
        "and sp, x0, #-16\n"
        "bl fnp_entry_c\n"
    );
}
