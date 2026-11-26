#ifndef FNP_SYS_H
#define FNP_SYS_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Abstract open flags translated per-platform in sys_aarch64.c / sys_posix.c
#define FNP_O_RDONLY    0x00
#define FNP_O_WRONLY    0x01
#define FNP_O_RDWR      0x02
#define FNP_O_CREAT     0x10
#define FNP_O_TRUNC     0x20

// Common Linux errno values (returned as negative -errno by sys_* calls)
#define FNP_ENOENT      2
#define FNP_ESRCH       3
#define FNP_EINTR       4
#define FNP_EIO         5
#define FNP_EACCES      13
#define FNP_EFAULT      14
#define FNP_EEXIST      17
#define FNP_EINVAL      22
#define FNP_ENOSPC      28

typedef int64_t fnp_ssize_t;

// File descriptor operations (return >= 0 on success, negative -errno on failure)
int         sys_open(const char *path, int flags, unsigned int mode);
int         sys_close(int fd);
fnp_ssize_t sys_read(int fd, void *buf, size_t count);
fnp_ssize_t sys_write(int fd, const void *buf, size_t count);
fnp_ssize_t sys_pread64(int fd, void *buf, size_t count, uint64_t offset);
fnp_ssize_t sys_pwrite64(int fd, const void *buf, size_t count, uint64_t offset);

// Filesystem helpers
int sys_mkdir(const char *path, unsigned int mode);
int sys_rename(const char *oldpath, const char *newpath);
int sys_unlink(const char *path);

// Directory enumeration callback: return false to stop iteration early
typedef bool (*fnp_dir_cb)(const char *name, void *ctx);
int sys_list_dir(const char *path, fnp_dir_cb cb, void *ctx);

// Process info
uint32_t sys_getuid(void);
int      sys_getpid(void);
void     sys_exit(int code);

// Console I/O helpers built on fd 0/1/2
void sys_puts(const char *s);
void sys_eputs(const char *s);
void sys_write_fd(int fd, const char *s, size_t len);
// Reads one line from stdin (fd 0) into buf (NUL-terminated, strips \r\n).
// Returns >= 0 line length, or -1 on EOF/error.
int  sys_readline(char *buf, size_t cap);

// Entry point implemented in src/main.c
int app_main(int argc, char **argv);

#endif // FNP_SYS_H
