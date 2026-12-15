// main.dol 0x8001B4AC-0x8001BC04: number and string formatting: decimal
// digits, full-width (Shift-JIS) numbers, bounded string copies (plain and
// Shift-JIS aware), word wrapping into lines, and a number spelled with
// full-width letters. The REL sources call these by address; names are
// guesses.
#include "game/common.h"

extern "C" {
unsigned long strlen(const char* s);
void* memcpy(void* dst, const void* src, unsigned long n);
void* memset(void* dst, int c, unsigned long n);
int sprintf(char* s, const char* format, ...);

int fn_8001B4AC(u32 n, u8* digits);
int fn_8001B514(u32 n, char* buf);
void fn_8001B56C(int n, char* out);
void fn_8001B600(int n, char* buf, int size);
void fn_8001B68C(u32 n, char* buf, int size);
void fn_8001B72C(char* dst, const char* src, int size);
void fn_8001B77C(char* dst, const char* src, int size);
int fn_8001B854(char** lines, u32 count, u32 width, const char* text);
void fn_8001BA64(char** out, long value);
}

// Ａ to Ｋ (no Ｉ), for the digits 0 to 9.
static const char* sLetters[10] = {
    "\x82\x60", "\x82\x61", "\x82\x62", "\x82\x63", "\x82\x64",
    "\x82\x65", "\x82\x66", "\x82\x67", "\x82\x69", "\x82\x6A",
};

static const char sZero[] = "\x82\x4F";  // ０
static const char sMinus[] = "\x81\x7C"; // －

// Whether c is the first byte of a two-byte Shift-JIS character.
static inline bool IsLeadByte(u16 c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE ||
           c >= 0x100;
}

#define ASSERT(cond)      \
    if (!(cond)) {        \
        while (true) {    \
        }                 \
    }

// The decimal digits (0-9, most significant first); returns their count.
extern "C" int fn_8001B4AC(u32 n, u8* digits) {
    int pos = 0;
    if (n >= 10) {
        pos = fn_8001B4AC(n / 10, digits);
    }
    digits[pos] = n % 10;
    return pos + 1;
}

extern "C" int fn_8001B514(u32 n, char* buf) {
    int len = fn_8001B4AC(n, (u8*)buf);
    buf[len] = 0;
    for (int i = 0; i < len; i++) {
        buf[i] += '0';
    }
    return len;
}

// n in full-width digits.
extern "C" void fn_8001B56C(int n, char* out) {
    u8 digits[0x20];
    if (n < 0) {
        out[0] = sMinus[0];
        out[1] = sMinus[1];
        n = -n;
        out += 2;
    }
    int len = fn_8001B4AC(n, digits);
    for (int i = 0; i < len; i++) {
        out[0] = sZero[0];
        out[1] = sZero[1] + digits[i];
        out += 2;
    }
    *out = 0;
}

// n in full-width digits, right-aligned in size bytes (padded with spaces).
extern "C" void fn_8001B600(int n, char* buf, int size) {
    buf[size] = 0;
    u32 neg = n < 0;
    if (neg) {
        n = -n;
    }
    do {
        buf[--size] = sZero[1] + n % 10;
        buf[--size] = sZero[0];
        n /= 10;
    } while (n > 0);
    if (neg) {
        buf[--size] = sMinus[1];
        buf[--size] = sMinus[0];
    }
    while (--size >= 0) {
        buf[size] = ' ';
    }
}

// n right-aligned in size bytes (padded with spaces).
extern "C" void fn_8001B68C(u32 n, char* buf, int size) {
    int len = fn_8001B4AC(n, (u8*)buf);
    ASSERT(size >= len);
    char* dst = buf + size;
    const char* src = buf + len - 1;
    *dst = 0;
    size -= len; // now the padding
    dst--;
    for (; len != 0; len--) {
        *dst-- = *src-- + '0';
    }
    for (; size != 0; size--) {
        *dst-- = ' ';
    }
}

extern "C" void fn_8001B72C(char* dst, const char* src, int size) {
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(size >= 1);
    while (--size > 0 && (*dst++ = *src++) != 0) {
    }
    *dst = 0;
}

// Copies at most size - 1 bytes without splitting a two-byte character.
extern "C" void fn_8001B77C(char* dst, const char* src, int size) {
    ASSERT(dst != 0);
    ASSERT(src != 0);
    ASSERT(size >= 1);
    while (size > 1 && *src != 0) {
        bool lead = IsLeadByte((u8)*src);
        if (lead) {
            if (size <= 2) {
                break;
            }
            ((u8*)dst)[0] = ((const u8*)src)[0];
            size -= 2;
            dst[1] = src[1];
            src += 2;
            dst += 2;
        } else {
            *dst++ = *src++;
            size--;
        }
    }
    *dst = 0;
}

// Splits text into at most count lines of fewer than width bytes (at
// newlines and where full); clears the unused lines. Returns the line count,
// or -1 if the text doesn't fit.
extern "C" int fn_8001B854(char** lines, u32 count, u32 width, const char* text) {
    bool lead;
    u32 len;
    u32 i;
    u32 n;
    u32 line;
    int start;
    lead = false;
    len = strlen(text);
    n = 0;
    start = 0;
    line = 0;
    for (i = 0; i < len; i++) {
        if (text[i] == '\n') {
            if (line >= count) {
                return -1;
            }
            memcpy(lines[line], text + start, n);
            lines[line][n] = 0;
            start = i + 1;
            lead = false;
            n = 0;
            line++;
            continue;
        }
        if (n >= width - 1) {
            if (lead) {
                n--;
            }
            if (line >= count) {
                return -1;
            }
            memcpy(lines[line], text + start, n);
            lines[line][n] = 0;
            line++;
            if (lead) {
                start = i - 1;
                n = 1;
            } else {
                start = i;
                n = 0;
            }
        }
        if (lead) {
            lead = false;
        } else {
            lead = IsLeadByte((u8)text[i]);
        }
        n++;
    }
    if (n != 0) {
        if (line >= count) {
            return -1;
        }
        if (lead) {
            return -1;
        }
        memcpy(lines[line], text + start, n);
        lines[line][n] = 0;
        line++;
    }
    for (u32 j = line; j < count; j++) {
        lines[j][0] = 0;
    }
    return line;
}

// value spelled with full-width letters (Ａ for 0 and so on).
extern "C" void fn_8001BA64(char** out, long value) {
    char num[0x28];
    char buf[0x21];
    sprintf(num, "%ld", value);
    u32 len = strlen(num);
    memset(buf, 0, sizeof(buf));
    for (u32 i = 0; i < len; i++) {
        sprintf(buf, "%s%s", buf, sLetters[num[i] - '0']);
    }
    len = strlen(buf);
    memcpy(*out, buf, len);
    (*out)[len] = 0;
}
