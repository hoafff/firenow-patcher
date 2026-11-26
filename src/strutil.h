#ifndef FNP_STRUTIL_H
#define FNP_STRUTIL_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

size_t fnp_strlen(const char *s);
int    fnp_strcmp(const char *a, const char *b);
int    fnp_strncmp(const char *a, const char *b, size_t n);
int    fnp_strcasecmp(const char *a, const char *b);
bool   fnp_strstr_bool(const char *haystack, const char *needle);
bool   fnp_starts_with(const char *s, const char *prefix);
void   fnp_strlcpy(char *dst, const char *src, size_t dst_cap);
void   fnp_trim_inplace(char *s);

void  *fnp_memcpy(void *dst, const void *src, size_t n);
void  *fnp_memset(void *dst, int c, size_t n);
int    fnp_memcmp(const void *a, const void *b, size_t n);

bool   fnp_parse_u64_dec(const char *s, uint64_t *out);
bool   fnp_parse_u64_hex(const char *s, uint64_t *out);
bool   fnp_parse_i32_dec(const char *s, int32_t *out);

// Bounded mini-snprintf: supports %s, %c, %d, %u, %ld, %lu, %lld, %llu,
// %x, %X, %lx, %lX, %llx, %llX, %%, and optional 0-pad + width (e.g. %08X, %2d).
size_t fnp_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
size_t fnp_snprintf(char *buf, size_t cap, const char *fmt, ...);

// Console print helpers built on fnp_vsnprintf + sys_write_fd
void   fnp_printf(const char *fmt, ...);
void   fnp_eprintf(const char *fmt, ...);

#endif // FNP_STRUTIL_H
