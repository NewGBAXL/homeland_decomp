/* AVE-TCP: unk_8007B768 (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D8B50;
extern u8 lbl_800F5468[];
extern u8 lbl_800F5478[];
extern u8 lbl_804A0C90[];
extern u8 lbl_804D8B88;
extern u8 lbl_804D8B8C;

s32 fn_800722BC();
s32 fn_800722C0();
s32 fn_80073DF8();
s32 fn_80074940();
s32 fn_8007922C(u8 *arg0, u8 arg1, u8 arg2, u8 *arg3);
s16 fn_800793B0();

s32 fn_8007B768(u8 *arg0, u8 *arg1, s32 arg2);
s32 fn_8007B8C4(u8 *arg0, u8 *arg1, s32 arg2);
s32 fn_8007BA38(u8 *arg0, u8 *arg1, u32 arg2);
s16 fn_8007BBBC(u8 *arg0, u8 *arg1, s32 arg2);
s16 fn_8007BDA8(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4);
u32 fn_8007C1E0(u8 *arg0);
void fn_8007C28C(u8 **pkt, u8 *cfg, u8 type, u8 len, s32 src);
s32 fn_8007C45C(u8 *arg0, s16 arg1);
void fn_8007C51C(void);
s32 fn_8007C544(void);
s16 fn_8007C570(u8 *arg0, s32 arg1, u16 arg2);
s32 *fn_8007C5D4(s32 arg0, u16 arg1);
u8 *fn_8007C640(u8 *arg0, s16 arg1);
s16 fn_8007C680(u8 **arg0, u8 *arg1, u16 arg2);
void fn_8007C760(u8 **arg0, u16 arg1);
u16 fn_8007C794(u8 *arg0);
u8 *fn_8007C79C(u16 arg0);
void fn_8007C7E0(u8 *arg0, u8 *arg1);
void fn_8007C96C(u8 *ctx, u8 *input, u32 len);
void fn_8007CA5C(u8 *arg0);
void fn_8007CA9C(u8 *arg0, s32 arg1);
s32 fn_8007D590(u8 *p);
s32 fn_8007D5B0(u8 *p);
u8 *fn_8007D5DC(u8 *p, u16 v);
u8 *fn_8007D5F0(u8 *p, u32 v);

#pragma push
#pragma opt_lifetimes off
s32 fn_8007B768(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 k;
    s32 sfill1;
    u8 opt[2];

    k = 0;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && fn_800793B0(opt, &arg2) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        if (opt[0] <= 8 && (opt[0] < k || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            return -1;
        }
        k = opt[1] - 2;
        while (k-- > 0) {
            if ((fn_8007C680((u8 **)&arg2, &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C) == -1) {
                return -1;
            }
        }
        k = opt[0];
        if (opt[0] <= 8 && (opt[0] != 3 || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            *(s16 *)(st + 0x1C) &= ~(1 << opt[0]);
        }
    }
    return 0;
}
#pragma pop

s32 fn_8007B8C4(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    u8 *st2;
    s32 left;
    s16 last;
    s32 cursor;
    u8 opt[2];
    s32 bit;
    s16 r;

    last = 0;
    cursor = arg2;
    st = st2 = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && fn_800793B0(opt, &cursor) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        if (opt[0] <= 8) {
            if (opt[0] < last || !(*(s16 *)(st + 0x1C) & (1 << opt[0]))) {
                bit = 1 << opt[0];
                if (*(s16 *)(st + 0x1C) & bit) {
                    return -1;
                }
                *(s16 *)(st + 0x1C) |= bit;
                last = 9;
            } else {
                last = opt[0];
            }
        }
        r = fn_8007BDA8((s32)&cursor, st, st2, opt, 0);
        if (r == -1) {
            return -1;
        }
        if (r == 4 && opt[0] <= 8 && (opt[0] != 3 || !(*(s16 *)(st + 0x1C) & (1 << opt[0])))) {
            *(s16 *)(st + 0x1C) &= ~(1 << opt[0]);
        }
    }
    return 0;
}

/* Does the peer's option list (arg2) match the one we would send? */
s32 fn_8007BA38(u8 *arg0, u8 *arg1, u32 arg2) {
    u8 *mine;
    u8 *opts;
    s16 diff;
    s16 mask;
    s16 i;
    s16 a;
    s16 b;
    u8 *ids;
    u8 *built;
    u8 *st;

    diff = 0;
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    st = *(u8 **)(arg0 + 0x30);
    opts = built = 0;
    opts = fn_8007C79C(0);
    if (opts == 0) {
    } else {
        mask = *(s16 *)(st + 0x1C);
        for (i = 1, ids = lbl_800F5468 + 1; i <= 8; ids++, i++) {
            if (mask & (1 << i)) {
                fn_8007C28C(&opts, st + 0x1C, i, *ids, 0);
            }
        }
        built = opts;
    }
    mine = built;
    if (*(s16 *)(arg1 + 2) != fn_8007C794(mine)) {
        diff = 1;
    } else {
        while ((a = (fn_8007C680(&mine, &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C)) != -1) {
            b = (fn_8007C680((u8 **)&arg2, &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C);
            if (b == -1 || b != a) {
                diff = 1;
                break;
            }
        }
    }
    if (diff != 0) {
        return -1;
    }
    return 0;
}

s16 fn_8007BBBC(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 res;
    u8 *p;
    u8 *pkt;
    s16 i;
    u8 *self;
    s16 mask;
    s32 cursor;
    u8 *out;
    u8 opt[2];
    s16 r;

    i = 0;
    self = arg0;
    pkt = arg1;
    res = 2;
    cursor = arg2;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    out = 0;
    *(s16 *)(st + 0x50) = i;
    out = fn_8007C79C(1);
    if (st[0x4D] != 0) {
        *(s16 *)(st + 0x58) = i;
        *(s16 *)(st + 0x50) |= 8;
    }
    while (left > 0 && fn_800793B0(opt, &cursor) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        r = fn_8007BDA8((s32)&cursor, st, st + 0x34, opt, 1);
        if (r == -1) {
            return -1;
        }
        if (r < res) {
            continue;
        }
        if (r > res) {
            out = 0;
            res = r;
        }
        if (r != 4 && opt[0] <= 8) {
            *(s16 *)(st + 0x50) |= 1 << opt[0];
        }
        fn_8007C28C(&out, st + 0x50, opt[0], opt[1], (s32)&cursor);
    }
    mask = *(s16 *)(st + 0x38) & ~*(s16 *)(st + 0x50);
    if (res == 3) {
        if (self[6] != 0) {
            p = lbl_800F5468 + 1;
            for (i = 1; i <= 8; i++, p++) {
                if (mask & (1 << i)) {
                    fn_8007C28C(&out, st + 0x50, i, *p, 0);
                }
            }
            self[6]--;
        } else {
            res = 4;
        }
    }
    fn_8007922C(self, (u8)res, pkt[1], out);
    return (s16)(res != 2);
}

#define LCP_GET8(cur) (fn_8007C680((cur), &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C)
#define LCP_GET16(cur) (fn_8007C680((cur), &lbl_804D8B88, 2) != 2 ? -1 : (u16)fn_8007D590(&lbl_804D8B88))
#define LCP_GET32(cur) (fn_8007C680((cur), &lbl_804D8B88, 4) != 4 ? 0 : fn_8007D5B0(&lbl_804D8B88))

/* Checks one received LCP option against our settings (2: ack, 3: nak, 4: reject). */
s16 fn_8007BDA8(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4) {
    s32 magic;
    s16 left;
    s16 res;

    res = 2;
    left = arg3[1] - 2;
    switch (arg3[0]) {
    case 1:
        *(s16 *)(arg2 + 0x1E) = LCP_GET16((u8 **)arg0);
        left -= 2;
        if (*(s16 *)(arg2 + 0x1E) < 0x80) {
            *(s16 *)(arg2 + 0x1E) = 0x80;
            res = 3;
        } else if (*(s16 *)(arg2 + 0x1E) > 0x1000) {
            *(s16 *)(arg2 + 0x1E) = 0x1000;
            res = 3;
        }
        if (arg4 != 0 && (*(s16 *)(arg2 + 4) & 2) && *(s16 *)(arg2 + 0x1E) > *(s16 *)(arg2 + 6)) {
            *(s16 *)(arg2 + 0x1E) = *(s16 *)(arg2 + 6);
            res = 3;
        }
        break;
    case 2:
        *(u32 *)(arg2 + 0x20) = LCP_GET32((u8 **)arg0);
        left -= 4;
        if (lbl_804D8B50 != 0) {
            res = 4;
            break;
        }
        if ((arg4 == 0 || (*(s16 *)(arg2 + 4) & 4)) &&
            *(u32 *)(arg2 + 0x20) != (*(u32 *)(arg2 + 0x20) | *(u32 *)(arg2 + 8))) {
            *(u32 *)(arg2 + 0x20) = *(u32 *)(arg2 + 0x20) | *(u32 *)(arg2 + 8);
            res = 3;
        }
        break;
    case 3:
        *(u16 *)(arg2 + 0x24) = LCP_GET16((u8 **)arg0);
        left -= 2;
        if (*(u16 *)(arg2 + 0x24) == 0xC223) {
            *(s8 *)(arg2 + 0x30) = LCP_GET8((u8 **)arg0);
            left -= 1;
        }
        if (arg2[0x19] != 0) {
            if (*(u16 *)(arg2 + 0x24) == 0xC023 || (*(u16 *)(arg2 + 0x24) == 0xC223 && (s32)arg2[0x30] == 5)) {
                *(u16 *)(arg2 + 0xC) = *(u16 *)(arg2 + 0x24);
                arg2[0x18] = arg2[0x30];
                break;
            }
            *(u16 *)(arg2 + 0x24) = 0xC023;
            arg2[0x30] = 0;
            res = 3;
            arg3[1] = 4;
            while (left > 0) {
                left--;
                if (LCP_GET8((u8 **)arg0) == -1) {
                    return -1;
                }
            }
            break;
        }
        if (*(u16 *)(arg2 + 0x24) != *(u16 *)(arg2 + 0xC) ||
            (*(u16 *)(arg2 + 0x24) == 0xC223 && *(s8 *)(arg2 + 0x30) != *(s8 *)(arg2 + 0x18))) {
            *(u16 *)(arg2 + 0x24) = *(u16 *)(arg2 + 0xC);
            res = 3;
            arg2[0x30] = arg2[0x18];
        }
        break;
    case 5:
        *(u32 *)(arg2 + 0x28) = LCP_GET32((u8 **)arg0);
        left -= 4;
        if (*(u32 *)(arg2 + 0x28) == 0 || *(u32 *)(arg1 + 0x5C) == *(u32 *)(arg1 + 0x28)) {
            fn_80073DF8(&magic);
            res = 3;
            *(u32 *)(arg2 + 0x28) += magic;
        }
        break;
    case 7:
        if (!(*(s16 *)arg2 & 0x80)) {
            res = 4;
        }
        break;
    case 8:
        if (lbl_804D8B50 != 0) {
            res = 4;
        } else if (!(*(s16 *)arg2 & 0x100)) {
            res = 4;
        }
        break;
    case 0:
        res = 4;
        break;
    default:
        res = 4;
        break;
    }
    if (arg3[0] > 8 || !(*(s16 *)arg2 & (1 << arg3[0]))) {
        res = 4;
    }
    if (left < 0) {
        return -1;
    }
    if (arg4 == 0 && left > 0) {
        while (left-- > 0) {
            if (LCP_GET8((u8 **)arg0) == -1) {
                return -1;
            }
        }
    }
    return res;
}

/* Build our option list from the enabled option bits. */
u32 fn_8007C1E0(u8 *arg0) {
    u8 *opts;
    s16 mask;
    s16 i;
    u8 *ids;
    u8 *st;

    st = *(u8 **)(arg0 + 0x30);
    opts = 0;
    opts = fn_8007C79C(0);
    if (opts == 0) {
        return 0;
    }
    mask = *(s16 *)(st + 0x1C);
    for (i = 1, ids = lbl_800F5468 + 1; i <= 8; ids++, i++) {
        if (mask & (1 << i)) {
            fn_8007C28C(&opts, st + 0x1C, i, *ids, 0);
        }
    }
    return (u32)opts;
}

/* Append option type (len bytes) to the packet in *pkt, from the
   settings in cfg; any bytes the value does not fill come from the
   cursor src. */
void fn_8007C28C(u8 **pkt, u8 *cfg, u8 type, u8 len, s32 src) {
    u8 *m;
    u8 *p;
    u8 *lenp;
    s16 left;

    left = len - 2;
    if (*pkt == 0) {
        *pkt = fn_8007C79C(1);
        if (*pkt == 0) {
            return;
        }
    }
    m = *pkt;
    p = *(u8 **)m;
    p += *(u16 *)(m + 4);
    *p++ = type;
    lenp = p;
    *p++ = len;
    switch (type) {
    case 4:
    case 6:
    case 7:
    case 8:
        break;
    case 1:
        p = fn_8007D5DC(p, *(u16 *)(cfg + 2));
        left -= 2;
        break;
    case 2:
        p = fn_8007D5F0(p, *(u32 *)(cfg + 4));
        left -= 4;
        break;
    case 3:
        p = fn_8007D5DC(p, *(u16 *)(cfg + 8));
        left -= 2;
        if (*(u16 *)(cfg + 8) == 0xC223) {
            *lenp = 5;
            *p++ = cfg[0x14];
            if (len == 4) {
                len++;
            }
            left = 0;
        }
        if (*(u16 *)(cfg + 8) == 0xC023) {
            *lenp = 4;
            if (len == 5) {
                len--;
            }
            left = 0;
        }
        break;
    case 5:
        p = fn_8007D5F0(p, *(u32 *)(cfg + 0xC));
        left -= 4;
        break;
    }
    while (left-- > 0) {
        *p++ = fn_8007C680((u8 **)src, &lbl_804D8B8C, 1) != 1 ? -1 : (s16)lbl_804D8B8C;
    }
    *(u16 *)(m + 4) += len;
}

s32 fn_8007C45C(u8 *o, s16 kind) {
    if (kind == 0) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC023;
    } else if (kind == 1) {
        *(s16 *)(o + 4) &= ~8;
        o[0x19] = 0;
    } else if (kind == 2) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC223;
        o[0x18] = 5;
        o[0x19] = 0;
    } else if (kind == 4) {
        *(s16 *)(o + 4) |= 8;
        *(u16 *)(o + 0xC) = 0xC223;
        o[0x18] = 5;
        o[0x19] = 1;
    } else {
        return 1;
    }
    return 0;
}

void fn_8007C51C(void) {
    fn_800722BC(lbl_804A0C90);
}

s32 fn_8007C544(void) {
    fn_800722C0(lbl_804A0C90);
    return 0;
}

s16 fn_8007C570(u8 *arg0, s32 arg1, u16 arg2) {
    s16 n;

    if (arg1 == 0) {
        return 0;
    }
    n = FIELD(arg0, u16 *, 4) < arg2 ? FIELD(arg0, u16 *, 4) : arg2;
    fn_80074960((void*)(arg1), (const void*)(FIELD(arg0, s32 *, 0)), (u32) n);
    return n;
}

#pragma push
#pragma opt_propagation off
s32 *fn_8007C5D4(s32 arg0, u16 arg1) {
    s32 *temp_r31;
    s32 *head;

    head = FIELD(lbl_804A0C90, s32 **, 0xC);
    *head = (s32) ((u8 *) head + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
    temp_r31 = head;
    fn_80074960((void *) FIELD(temp_r31, s32 *, 0), (const void *) arg0, arg1);
    FIELD(temp_r31, u16 *, 4) = arg1;
    return temp_r31;
}
#pragma pop

u8 *fn_8007C640(u8 *arg0, s16 arg1) {
    if (arg0 != NULL) {
        if (*(s32 *)arg0 - (s32)(arg0 + 8) >= arg1) {
            *(s32 *)arg0 -= arg1;
            *(u16 *)(arg0 + 4) += arg1;
            return arg0;
        }
    }
    return NULL;
}

typedef struct BufPiece {
    u8 *mData;
    u16 mLen;
} BufPiece;

/* Reads len bytes from a list of pieces into dst (NULL: skip them); returns the count. */
s16 fn_8007C680(u8 **arg0, u8 *arg1, u16 arg2) {
    BufPiece **list = (BufPiece **)arg0;
    u16 n;
    BufPiece *p;
    s16 total = 0;

    if (list == NULL) {
        return 0;
    }
    while (arg2 != 0 && (p = *list) != NULL) {
        n = (arg2 < p->mLen) ? arg2 : p->mLen;
        if (arg1 != NULL) {
            if ((s16)n == 1) {
                *arg1 = *p->mData;
            } else if ((s16)n > 1) {
                fn_80074960(arg1, p->mData, (s16)n);
            }
            arg1 += (s16)n;
        }
        total += n;
        p->mData += (s16)n;
        arg2 -= n;
        p->mLen -= n;
        if (p->mLen == 0) {
            arg2 = 0;
        }
    }
    return total;
}

typedef struct C760Buf { u8 *mData; u16 mLen; } C760Buf;

void fn_8007C760(u8 **arg0, u16 arg1) {
    C760Buf *temp_r5;

    if (arg0 != NULL) {
        temp_r5 = (C760Buf *) *arg0;
        if (temp_r5 != NULL) {
            if ((arg1 != 0) && (temp_r5->mLen >= arg1)) {
                temp_r5->mLen = arg1;
            }
        }
    }
}

u16 fn_8007C794(u8 *arg0) {
    return FIELD(arg0, u16 *, 4);
}

u8 *fn_8007C79C(u16 arg0) {
    u8 *temp_r5;

    temp_r5 = (u8 *) (FIELD(lbl_804A0C90, s32 *, 4) + (arg0 * FIELD(lbl_804A0C90, s16 *, 0xA) * 4));
    FIELD(temp_r5, s32 *, 0) = (s32) (temp_r5 + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
    FIELD(temp_r5, s16 *, 4) = 0;
    return temp_r5;
}

/* MD5: pads to 56 bytes mod 64, adds the bit count, and writes the
 * 16-byte digest (little-endian words), then clears the context. */
void fn_8007C7E0(u8 *digest, u8 *ctx) {
    u8 bits[8];
    u32 index;
    u32 pad;

    bits[0] = FIELD(ctx, u32 *, 0x10);
    bits[1] = FIELD(ctx, u32 *, 0x10) >> 8;
    bits[2] = FIELD(ctx, u32 *, 0x10) >> 16;
    bits[3] = FIELD(ctx, u32 *, 0x10) >> 24;
    bits[4] = FIELD(ctx, u32 *, 0x14);
    bits[5] = FIELD(ctx, u32 *, 0x14) >> 8;
    bits[6] = FIELD(ctx, u32 *, 0x14) >> 16;
    bits[7] = FIELD(ctx, u32 *, 0x14) >> 24;
    index = (FIELD(ctx, u32 *, 0x10) >> 3) & 0x3F;
    pad = index < 0x38 ? 0x38 - index : 0x78 - index;
    fn_8007C96C(ctx, (u8 *)lbl_800F5478, pad);
    fn_8007C96C(ctx, bits, 8);
    digest[0] = FIELD(ctx, u32 *, 0);
    digest[1] = FIELD(ctx, u32 *, 0) >> 8;
    digest[2] = FIELD(ctx, u32 *, 0) >> 16;
    digest[3] = FIELD(ctx, u32 *, 0) >> 24;
    digest[4] = FIELD(ctx, u32 *, 4);
    digest[5] = FIELD(ctx, u32 *, 4) >> 8;
    digest[6] = FIELD(ctx, u32 *, 4) >> 16;
    digest[7] = FIELD(ctx, u32 *, 4) >> 24;
    digest[8] = FIELD(ctx, u32 *, 8);
    digest[9] = FIELD(ctx, u32 *, 8) >> 8;
    digest[10] = FIELD(ctx, u32 *, 8) >> 16;
    digest[11] = FIELD(ctx, u32 *, 8) >> 24;
    digest[12] = FIELD(ctx, u32 *, 0xC);
    digest[13] = FIELD(ctx, u32 *, 0xC) >> 8;
    digest[14] = FIELD(ctx, u32 *, 0xC) >> 16;
    digest[15] = FIELD(ctx, u32 *, 0xC) >> 24;
    fn_80074940(ctx, 0, 0x58);
}

/* MD5: adds len bytes of input (the count at 0x10 in bits, the block
 * buffer at 0x18). */
void fn_8007C96C(u8 *ctx, u8 *input, u32 len) {
    u32 i;
    u32 index;
    u32 part;

    index = (FIELD(ctx, u32 *, 0x10) >> 3) & 0x3F;
    if ((FIELD(ctx, u32 *, 0x10) += len << 3) < len << 3) {
        FIELD(ctx, u32 *, 0x14)++;
    }
    FIELD(ctx, u32 *, 0x14) += len >> 29;
    part = 0x40 - index;
    if (len >= part) {
        fn_80074960(ctx + 0x18 + index, input, part);
        fn_8007CA9C(ctx, (s32)(ctx + 0x18));
        for (i = part; i + 0x3F < len; i += 0x40) {
            fn_8007CA9C(ctx, (s32)(input + i));
        }
        index = 0;
    } else {
        i = 0;
    }
    fn_80074960(ctx + 0x18 + index, input + i, len - i);
}

void fn_8007CA5C(u8 *arg0) {
    FIELD(arg0, s32 *, 0x14) = 0;
    FIELD(arg0, s32 *, 0x10) = 0;
    FIELD(arg0, s32 *, 0) = 0x67452301;
    FIELD(arg0, s32 *, 4) = 0xEFCDAB89;
    FIELD(arg0, s32 *, 8) = 0x98BADCFE;
    FIELD(arg0, s32 *, 0xC) = 0x10325476;
}

/* MD5 (RFC 1321), for CHAP: the round functions and steps. */
#define MD5_F(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | (~z)))
#define MD5_ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#define MD5_FF(a, b, c, d, x, s, ac) { (a) += MD5_F((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_GG(a, b, c, d, x, s, ac) { (a) += MD5_G((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_HH(a, b, c, d, x, s, ac) { (a) += MD5_H((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }
#define MD5_II(a, b, c, d, x, s, ac) { (a) += MD5_I((b), (c), (d)) + (x) + (u32)(ac); (a) = MD5_ROL((a), (s)); (a) += (b); }

/* MD5Transform: one 64-byte block into the state. */
void fn_8007CA9C(u8 *arg0, s32 arg1) {
    u32 *state = (u32 *)arg0;
    u8 *block = (u8 *)arg1;
    u32 a = state[0], b = state[1], c = state[2], d = state[3], x[16];
    u32 i, j;

    for (i = 0, j = 0; j < 64; i++, j += 4) {
        x[i] = ((u32)block[j]) | (((u32)block[j + 1]) << 8) | (((u32)block[j + 2]) << 16) | (((u32)block[j + 3]) << 24);
    }

    MD5_FF(a, b, c, d, x[0], 7, 0xd76aa478);
    MD5_FF(d, a, b, c, x[1], 12, 0xe8c7b756);
    MD5_FF(c, d, a, b, x[2], 17, 0x242070db);
    MD5_FF(b, c, d, a, x[3], 22, 0xc1bdceee);
    MD5_FF(a, b, c, d, x[4], 7, 0xf57c0faf);
    MD5_FF(d, a, b, c, x[5], 12, 0x4787c62a);
    MD5_FF(c, d, a, b, x[6], 17, 0xa8304613);
    MD5_FF(b, c, d, a, x[7], 22, 0xfd469501);
    MD5_FF(a, b, c, d, x[8], 7, 0x698098d8);
    MD5_FF(d, a, b, c, x[9], 12, 0x8b44f7af);
    MD5_FF(c, d, a, b, x[10], 17, 0xffff5bb1);
    MD5_FF(b, c, d, a, x[11], 22, 0x895cd7be);
    MD5_FF(a, b, c, d, x[12], 7, 0x6b901122);
    MD5_FF(d, a, b, c, x[13], 12, 0xfd987193);
    MD5_FF(c, d, a, b, x[14], 17, 0xa679438e);
    MD5_FF(b, c, d, a, x[15], 22, 0x49b40821);

    MD5_GG(a, b, c, d, x[1], 5, 0xf61e2562);
    MD5_GG(d, a, b, c, x[6], 9, 0xc040b340);
    MD5_GG(c, d, a, b, x[11], 14, 0x265e5a51);
    MD5_GG(b, c, d, a, x[0], 20, 0xe9b6c7aa);
    MD5_GG(a, b, c, d, x[5], 5, 0xd62f105d);
    MD5_GG(d, a, b, c, x[10], 9, 0x2441453);
    MD5_GG(c, d, a, b, x[15], 14, 0xd8a1e681);
    MD5_GG(b, c, d, a, x[4], 20, 0xe7d3fbc8);
    MD5_GG(a, b, c, d, x[9], 5, 0x21e1cde6);
    MD5_GG(d, a, b, c, x[14], 9, 0xc33707d6);
    MD5_GG(c, d, a, b, x[3], 14, 0xf4d50d87);
    MD5_GG(b, c, d, a, x[8], 20, 0x455a14ed);
    MD5_GG(a, b, c, d, x[13], 5, 0xa9e3e905);
    MD5_GG(d, a, b, c, x[2], 9, 0xfcefa3f8);
    MD5_GG(c, d, a, b, x[7], 14, 0x676f02d9);
    MD5_GG(b, c, d, a, x[12], 20, 0x8d2a4c8a);

    MD5_HH(a, b, c, d, x[5], 4, 0xfffa3942);
    MD5_HH(d, a, b, c, x[8], 11, 0x8771f681);
    MD5_HH(c, d, a, b, x[11], 16, 0x6d9d6122);
    MD5_HH(b, c, d, a, x[14], 23, 0xfde5380c);
    MD5_HH(a, b, c, d, x[1], 4, 0xa4beea44);
    MD5_HH(d, a, b, c, x[4], 11, 0x4bdecfa9);
    MD5_HH(c, d, a, b, x[7], 16, 0xf6bb4b60);
    MD5_HH(b, c, d, a, x[10], 23, 0xbebfbc70);
    MD5_HH(a, b, c, d, x[13], 4, 0x289b7ec6);
    MD5_HH(d, a, b, c, x[0], 11, 0xeaa127fa);
    MD5_HH(c, d, a, b, x[3], 16, 0xd4ef3085);
    MD5_HH(b, c, d, a, x[6], 23, 0x4881d05);
    MD5_HH(a, b, c, d, x[9], 4, 0xd9d4d039);
    MD5_HH(d, a, b, c, x[12], 11, 0xe6db99e5);
    MD5_HH(c, d, a, b, x[15], 16, 0x1fa27cf8);
    MD5_HH(b, c, d, a, x[2], 23, 0xc4ac5665);

    MD5_II(a, b, c, d, x[0], 6, 0xf4292244);
    MD5_II(d, a, b, c, x[7], 10, 0x432aff97);
    MD5_II(c, d, a, b, x[14], 15, 0xab9423a7);
    MD5_II(b, c, d, a, x[5], 21, 0xfc93a039);
    MD5_II(a, b, c, d, x[12], 6, 0x655b59c3);
    MD5_II(d, a, b, c, x[3], 10, 0x8f0ccc92);
    MD5_II(c, d, a, b, x[10], 15, 0xffeff47d);
    MD5_II(b, c, d, a, x[1], 21, 0x85845dd1);
    MD5_II(a, b, c, d, x[8], 6, 0x6fa87e4f);
    MD5_II(d, a, b, c, x[15], 10, 0xfe2ce6e0);
    MD5_II(c, d, a, b, x[6], 15, 0xa3014314);
    MD5_II(b, c, d, a, x[13], 21, 0x4e0811a1);
    MD5_II(a, b, c, d, x[4], 6, 0xf7537e82);
    MD5_II(d, a, b, c, x[11], 10, 0xbd3af235);
    MD5_II(c, d, a, b, x[2], 15, 0x2ad7d2bb);
    MD5_II(b, c, d, a, x[9], 21, 0xeb86d391);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    fn_80074940(x, 0, sizeof(x));
}

/* Big-endian 16-bit read (each byte shifted into place one at a time). */
s32 fn_8007D590(u8 *p) {
    u16 v = *p++;
    v <<= 8;
    return v | *p;
}

/* Big-endian 32-bit read. */
s32 fn_8007D5B0(u8 *p) {
    u32 v = *p++;
    v <<= 8;
    v |= *p++;
    v <<= 8;
    v |= *p++;
    v <<= 8;
    return v | *p;
}

u8 *fn_8007D5DC(u8 *p, u16 v) {
    *p++ = v >> 8;
    *p++ = v;
    return p;
}

u8 *fn_8007D5F0(u8 *p, u32 v) {
    *p++ = v >> 24;
    *p++ = v >> 16;
    *p++ = v >> 8;
    *p++ = v;
    return p;
}
