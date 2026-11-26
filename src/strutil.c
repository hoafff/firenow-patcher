#include "strutil.h"
#include "sys.h"

size_t fnp_strlen(const char *s) {
    if (!s) return 0;
    size_t n = 0;
    while (s[n] != '\0') n++;
    return n;
}

int fnp_strcmp(const char *a, const char *b) {
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

int fnp_strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned char ca = (unsigned char)a[i];
        unsigned char cb = (unsigned char)b[i];
        if (ca != cb) return (int)ca - (int)cb;
        if (ca == '\0') return 0;
    }
    return 0;
}

static unsigned char to_lower_ascii(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return (unsigned char)(c - 'A' + 'a');
    return c;
}

int fnp_strcasecmp(const char *a, const char *b) {
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (*a && to_lower_ascii((unsigned char)*a) == to_lower_ascii((unsigned char)*b)) {
        a++;
        b++;
    }
    return (int)to_lower_ascii((unsigned char)*a) - (int)to_lower_ascii((unsigned char)*b);
}

bool fnp_strstr_bool(const char *haystack, const char *needle) {
    if (!haystack || !needle) return false;
    if (*needle == '\0') return true;
    size_t nlen = fnp_strlen(needle);
    for (size_t i = 0; haystack[i] != '\0'; i++) {
        if (haystack[i] == needle[0] && fnp_strncmp(haystack + i, needle, nlen) == 0) {
            return true;
        }
    }
    return false;
}

bool fnp_starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return false;
    while (*prefix) {
        if (*s != *prefix) return false;
        s++;
        prefix++;
    }
    return true;
}

void fnp_strlcpy(char *dst, const char *src, size_t dst_cap) {
    if (!dst || dst_cap == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (i + 1 < dst_cap && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

void fnp_trim_inplace(char *s) {
    if (!s) return;
    size_t start = 0;
    while (s[start] && is_space(s[start])) start++;
    size_t len = fnp_strlen(s + start);
    while (len > 0 && is_space(s[start + len - 1])) len--;
    if (start > 0) {
        for (size_t i = 0; i < len; i++) {
            s[i] = s[start + i];
        }
    }
    s[len] = '\0';
}

void *fnp_memcpy(void *dst, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *fnp_memset(void *dst, int c, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    unsigned char v = (unsigned char)c;
    for (size_t i = 0; i < n; i++) d[i] = v;
    return dst;
}

int fnp_memcmp(const void *a, const void *b, size_t n) {
    const unsigned char *pa = (const unsigned char *)a;
    const unsigned char *pb = (const unsigned char *)b;
    for (size_t i = 0; i < n; i++) {
        if (pa[i] != pb[i]) return (int)pa[i] - (int)pb[i];
    }
    return 0;
}

#ifdef FNP_FREESTANDING
void *memcpy(void *dst, const void *src, size_t n) {
    return fnp_memcpy(dst, src, n);
}

void *memset(void *dst, int c, size_t n) {
    return fnp_memset(dst, c, n);
}

void *memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    if (d == s || n == 0) return dst;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t n) {
    return fnp_memcmp(a, b, n);
}
#endif

bool fnp_parse_u64_dec(const char *s, uint64_t *out) {
    if (!s || !*s || !out) return false;
    uint64_t val = 0;
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        uint64_t d = (uint64_t)(s[i] - '0');
        if (val > (UINT64_MAX - d) / 10ULL) return false;
        val = val * 10ULL + d;
    }
    *out = val;
    return true;
}

bool fnp_parse_u64_hex(const char *s, uint64_t *out) {
    if (!s || !*s || !out) return false;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    if (!*s) return false;
    uint64_t val = 0;
    size_t digits = 0;
    for (; *s != '\0'; s++) {
        uint64_t d = 0;
        if (*s >= '0' && *s <= '9') d = (uint64_t)(*s - '0');
        else if (*s >= 'a' && *s <= 'f') d = (uint64_t)(*s - 'a' + 10);
        else if (*s >= 'A' && *s <= 'F') d = (uint64_t)(*s - 'A' + 10);
        else return false;
        if (digits >= 16) return false;
        val = (val << 4) | d;
        digits++;
    }
    *out = val;
    return true;
}

bool fnp_parse_i32_dec(const char *s, int32_t *out) {
    if (!s || !*s || !out) return false;
    bool neg = false;
    if (*s == '-') {
        neg = true;
        s++;
    } else if (*s == '+') {
        s++;
    }
    uint64_t u = 0;
    if (!fnp_parse_u64_dec(s, &u)) return false;
    if (neg) {
        if (u > 2147483648ULL) return false;
        *out = (u == 2147483648ULL) ? INT32_MIN : -(int32_t)u;
    } else {
        if (u > 2147483647ULL) return false;
        *out = (int32_t)u;
    }
    return true;
}

typedef struct {
    char  *buf;
    size_t cap;
    size_t pos;
} OutBuf;

static void out_ch(OutBuf *o, char c) {
    if (o->pos + 1 < o->cap) {
        o->buf[o->pos] = c;
    }
    o->pos++;
}

static void out_str_padded(OutBuf *o, const char *s, int width, bool left_align, char pad) {
    size_t len = fnp_strlen(s);
    int pad_n = (width > (int)len) ? (width - (int)len) : 0;
    if (!left_align) {
        for (int i = 0; i < pad_n; i++) out_ch(o, pad);
    }
    for (size_t i = 0; i < len; i++) out_ch(o, s[i]);
    if (left_align) {
        for (int i = 0; i < pad_n; i++) out_ch(o, ' ');
    }
}

static void out_u64(OutBuf *o, uint64_t v, unsigned int base, bool upper, bool neg,
                    int width, bool left_align, bool zero_pad) {
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    char tmp[32];
    int n = 0;
    if (v == 0) {
        tmp[n++] = '0';
    } else {
        while (v > 0) {
            tmp[n++] = digits[v % base];
            v /= base;
        }
    }
    int total = n + (neg ? 1 : 0);
    int pad_n = (width > total) ? (width - total) : 0;

    if (!left_align && !zero_pad) {
        for (int i = 0; i < pad_n; i++) out_ch(o, ' ');
    }
    if (neg) out_ch(o, '-');
    if (!left_align && zero_pad) {
        for (int i = 0; i < pad_n; i++) out_ch(o, '0');
    }
    for (int i = n - 1; i >= 0; i--) out_ch(o, tmp[i]);
    if (left_align) {
        for (int i = 0; i < pad_n; i++) out_ch(o, ' ');
    }
}

size_t fnp_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap) {
    OutBuf o = { buf, cap, 0 };
    if (!buf || cap == 0 || !fmt) return 0;

    for (size_t i = 0; fmt[i] != '\0'; i++) {
        if (fmt[i] != '%') {
            out_ch(&o, fmt[i]);
            continue;
        }
        i++;
        if (fmt[i] == '\0') break;
        if (fmt[i] == '%') {
            out_ch(&o, '%');
            continue;
        }

        bool left_align = false;
        bool zero_pad = false;
        while (fmt[i] == '-' || fmt[i] == '0') {
            if (fmt[i] == '-') left_align = true;
            if (fmt[i] == '0') zero_pad = true;
            i++;
        }
        int width = 0;
        while (fmt[i] >= '0' && fmt[i] <= '9') {
            width = width * 10 + (fmt[i] - '0');
            i++;
        }

        int long_cnt = 0;
        while (fmt[i] == 'l') {
            long_cnt++;
            i++;
        }
        if (fmt[i] == 'z') {
            long_cnt = 2;
            i++;
        }

        char spec = fmt[i];
        if (spec == '\0') break;

        if (spec == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            out_str_padded(&o, s, width, left_align, ' ');
        } else if (spec == 'c') {
            char c = (char)va_arg(ap, int);
            char tmp[2] = { c, '\0' };
            out_str_padded(&o, tmp, width, left_align, ' ');
        } else if (spec == 'd' || spec == 'i') {
            int64_t sv;
            if (long_cnt >= 2) sv = va_arg(ap, long long);
            else if (long_cnt == 1) sv = va_arg(ap, long);
            else sv = va_arg(ap, int);
            bool neg = sv < 0;
            uint64_t uv = neg ? (uint64_t)(-(sv + 1)) + 1ULL : (uint64_t)sv;
            out_u64(&o, uv, 10, false, neg, width, left_align, zero_pad);
        } else if (spec == 'u' || spec == 'x' || spec == 'X') {
            uint64_t uv;
            if (long_cnt >= 2) uv = va_arg(ap, unsigned long long);
            else if (long_cnt == 1) uv = va_arg(ap, unsigned long);
            else uv = va_arg(ap, unsigned int);
            unsigned int base = (spec == 'u') ? 10U : 16U;
            out_u64(&o, uv, base, spec == 'X', false, width, left_align, zero_pad);
        } else {
            out_ch(&o, '%');
            out_ch(&o, spec);
        }
    }

    size_t term = (o.pos < o.cap) ? o.pos : (o.cap - 1);
    o.buf[term] = '\0';
    return o.pos;
}

size_t fnp_snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    size_t n = fnp_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}

void fnp_printf(const char *fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    size_t n = fnp_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    size_t to_write = (n < sizeof(buf)) ? n : (sizeof(buf) - 1);
    sys_write_fd(1, buf, to_write);
}

void fnp_eprintf(const char *fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    size_t n = fnp_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    size_t to_write = (n < sizeof(buf)) ? n : (sizeof(buf) - 1);
    sys_write_fd(2, buf, to_write);
}
