#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64

#include "sys.h"
#include "strutil.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int translate_open_flags(int flags) {
    int out = 0;
    int acc = flags & 0x03;
    if (acc == FNP_O_WRONLY) out |= O_WRONLY;
    else if (acc == FNP_O_RDWR) out |= O_RDWR;
    else out |= O_RDONLY;
    if (flags & FNP_O_CREAT) out |= O_CREAT;
    if (flags & FNP_O_TRUNC) out |= O_TRUNC;
    return out;
}

int sys_open(const char *path, int flags, unsigned int mode) {
    if (!path) return -FNP_EINVAL;
    int fd;
    do {
        fd = open(path, translate_open_flags(flags), (mode_t)mode);
    } while (fd < 0 && errno == EINTR);
    return (fd < 0) ? -errno : fd;
}

int sys_close(int fd) {
    if (fd < 0) return -FNP_EINVAL;
    int r = close(fd);
    return (r < 0) ? -errno : 0;
}

fnp_ssize_t sys_read(int fd, void *buf, size_t count) {
    ssize_t r;
    do {
        r = read(fd, buf, count);
    } while (r < 0 && errno == EINTR);
    return (r < 0) ? -(fnp_ssize_t)errno : (fnp_ssize_t)r;
}

fnp_ssize_t sys_write(int fd, const void *buf, size_t count) {
    ssize_t r;
    do {
        r = write(fd, buf, count);
    } while (r < 0 && errno == EINTR);
    return (r < 0) ? -(fnp_ssize_t)errno : (fnp_ssize_t)r;
}

fnp_ssize_t sys_pread64(int fd, void *buf, size_t count, uint64_t offset) {
    ssize_t r;
    do {
        r = pread(fd, buf, count, (off_t)offset);
    } while (r < 0 && errno == EINTR);
    return (r < 0) ? -(fnp_ssize_t)errno : (fnp_ssize_t)r;
}

fnp_ssize_t sys_pwrite64(int fd, const void *buf, size_t count, uint64_t offset) {
    ssize_t r;
    do {
        r = pwrite(fd, buf, count, (off_t)offset);
    } while (r < 0 && errno == EINTR);
    return (r < 0) ? -(fnp_ssize_t)errno : (fnp_ssize_t)r;
}

int sys_mkdir(const char *path, unsigned int mode) {
    if (!path) return -FNP_EINVAL;
    int r = mkdir(path, (mode_t)mode);
    return (r < 0) ? -errno : 0;
}

int sys_rename(const char *oldpath, const char *newpath) {
    if (!oldpath || !newpath) return -FNP_EINVAL;
    int r = rename(oldpath, newpath);
    return (r < 0) ? -errno : 0;
}

int sys_unlink(const char *path) {
    if (!path) return -FNP_EINVAL;
    int r = unlink(path);
    return (r < 0) ? -errno : 0;
}

int sys_list_dir(const char *path, fnp_dir_cb cb, void *ctx) {
    if (!path || !cb) return -FNP_EINVAL;
    DIR *d = opendir(path);
    if (!d) return -errno;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (!cb(de->d_name, ctx)) break;
    }
    closedir(d);
    return 0;
}

uint32_t sys_getuid(void) {
    return (uint32_t)getuid();
}

int sys_getpid(void) {
    return (int)getpid();
}

void sys_exit(int code) {
    _exit(code);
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

#ifndef FNP_NO_MAIN
int main(int argc, char **argv) {
    return app_main(argc, argv);
}
#endif
