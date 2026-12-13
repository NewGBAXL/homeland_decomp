/* AVE-TCP: unk_80074D74 (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern u8 lbl_80175F80[];
extern u8 lbl_804A9118[];
extern u8 lbl_804D8B48;
extern u8 lbl_804D8B4C;

s32 fn_800727C8();
u32 fn_800748E0();
s32 fn_8007922C(u8 *arg0, u8 arg1, u8 arg2, u8 *arg3);
s16 fn_800793B0();
s16 fn_8007C680();
u16 fn_8007C794();
u32 fn_8007C79C();
u16 fn_8007D590();
s32 fn_8007D5B0();
s8 * fn_8007D5F0();

s32 fn_80074D74(u8 *arg0, u8 *arg1, s32 arg2);
s32 fn_80074F00(u8 *arg0, u8 *arg1, s32 arg2);
s32 fn_800750C0(u8 *arg0, u8 *arg1, u32 arg2);
s16 fn_8007520C(u8 *arg0, u8 *arg1, s32 arg2);
s16 fn_800753EC(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4);
u32 fn_80075638(u8 *arg0);
void fn_80075734(u8 *arg0, s32 arg1, s16 arg2);
void fn_800757FC(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 fn_800758FC(u8 *arg0);

static inline u32 OptKind(u32 k) {
    s32 ok;
    if (k < 8U) {
        return k;
    }
    ok = 0;
    if (k >= 0x80U && k < 0x90U) {
        ok = 1;
    }
    if (ok != 0) {
        return k - 0x78;
    }
    return 0;
}
s32 fn_80074D74(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 n;
    s16 sfill0;
    u8 opt[4];

    st = FIELD(arg0, u8 **, 0x30);
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && fn_800793B0(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x1C) & (1 << OptKind(opt[0])))) {
            return -1;
        }
        n = opt[1] - 2;
        while (n-- > 0) {
            if ((fn_8007C680(&arg2, &lbl_804D8B4C, 1) != 1 ? -1 : (s16)lbl_804D8B4C) == -1) {
                return -1;
            }
        }
        *(s16 *)(st + 0x1C) &= ~(1 << OptKind(opt[0]));
    }
    return 0;
}

s32 fn_80074F00(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    u8 *st2;
    s32 left;
    u8 opt[4];
    s16 r;

    st = FIELD(arg0, u8 **, 0x30);
    st2 = st;
    left = *(s16 *)(arg1 + 2);
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    while (left > 0 && fn_800793B0(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x1C) & (1 << OptKind(opt[0])))) {
            *(s16 *)(st + 0x1C) |= 1 << OptKind(opt[0]);
        }
        r = fn_800753EC((s32)&arg2, st, st2, opt, 0);
        if (r == -1) {
            return -1;
        }
        if (r == 4) {
            *(s16 *)(st + 0x1C) &= ~(1 << OptKind(opt[0]));
        }
    }
    return 0;
}

/* The original tests buf with `bne .+8; b skip` (98.7%). Tried without effect: if (buf != 0),
   goto, do { break; } while (0); a store in the empty branch is worse. */
s32 fn_800750C0(u8 *arg0, u8 *arg1, u32 arg2) {
    u32 copy;
    u8 *st;
    s16 bad;
    u32 cur;
    u32 buf;
    s16 c;
    s16 d;

    bad = 0;
    if (arg1[1] != arg0[1]) {
        return -1;
    }
    st = FIELD(arg0, u8 **, 0x30);
    buf = copy = 0;
    buf = fn_8007C79C(0);
    if (buf == 0) {
    } else {
        fn_80075734((u8 *)&buf, (s32)(st + 0x1C), *(s16 *)(st + 0x1C));
        copy = buf;
    }
    cur = copy;
    if (*(s16 *)(arg1 + 2) != (u16)fn_8007C794(cur)) {
        bad = 1;
    } else {
        while ((c = fn_8007C680(&cur, &lbl_804D8B4C, 1) != 1 ? -1 : (s16)lbl_804D8B4C) != -1) {
            d = fn_8007C680(&arg2, &lbl_804D8B4C, 1) != 1 ? -1 : (s16)lbl_804D8B4C;
            if (d == -1 || d != c) {
                bad = 1;
                break;
            }
        }
    }
    if (bad != 0) {
        return -1;
    }
    arg0[0xB] += 1;
    return 0;
}

s16 fn_8007520C(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *st;
    s32 left;
    s16 res;
    s16 r;
    u8 *pkt;
    u8 *self;
    s32 cursor;
    u8 *out;
    u8 opt[2];
    u32 b;
    s32 inRange;

    self = arg0;
    pkt = arg1;
    res = 2;
    cursor = arg2;
    st = *(u8 **)(arg0 + 0x30);
    left = *(s16 *)(arg1 + 2);
    out = 0;
    *(s16 *)(st + 0x50) = 0;
    while (left > 0 && fn_800793B0(opt, &cursor) != -1) {
        if ((left -= opt[1]) < 0) {
            return -1;
        }
        r = fn_800753EC((s32)&cursor, st, st + 0x34, opt, 1);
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
        if (r != 4) {
            b = opt[0];
            if (b >= 8) {
                inRange = 0;
                if (b >= 0x80 && b < 0x90) {
                    inRange = 1;
                }
                if (inRange) {
                    b -= 0x78;
                } else {
                    b = 0;
                }
            }
            *(s16 *)(st + 0x50) |= 1 << b;
        }
        fn_800757FC(&out, st + 0x50, opt[0], opt[1], (s32)&cursor);
        if (r > 3) {
            fn_8007922C(self, (u8)res, pkt[1], out);
        }
    }
    if (res == 3) {
        if (self[6] != 0) {
            self[6]--;
        } else {
            res = 4;
            fn_8007922C(self, 4, pkt[1], out);
        }
    }
    r = res;
    if (r > 3) {
        return (s16)(r != 2);
    }
    fn_8007922C(self, (u8)res, pkt[1], out);
    return (s16)(r != 2);
}

#define IPCP_GET8(cur) (fn_8007C680((cur), &lbl_804D8B4C, 1) != 1 ? -1 : (s16)lbl_804D8B4C)
#define IPCP_GET16(cur) (fn_8007C680((cur), &lbl_804D8B48, 2) != 2 ? -1 : (u16)fn_8007D590(&lbl_804D8B48))
#define IPCP_GET32(cur) (fn_8007C680((cur), &lbl_804D8B48, 4) != 4 ? 0 : fn_8007D5B0(&lbl_804D8B48))

/* Checks one received IPCP option (2: ack, 3: nak, 4: reject). */
s16 fn_800753EC(s32 arg0, u8 *arg1, u8 *arg2, u8 *arg3, s16 arg4) {
    s16 left;
    s16 res;
    u32 b;
    s32 inRange;
    s32 a;

    res = 2;
    left = arg3[1] - 2;
    switch (arg3[0]) {
    case 2:
        *(s16 *)(arg2 + 0x30) = IPCP_GET16((u8 **)arg0);
        res = 4;
        left -= 2;
        break;
    case 1:
        *(u32 *)(arg2 + 0x20) = IPCP_GET32((u8 **)arg0);
        *(u32 *)(arg2 + 0x24) = IPCP_GET32((u8 **)arg0);
        left -= 8;
        if (arg4 == 0) {
            *(u32 *)(arg1 + 0x8) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0xC) = *(u32 *)(arg2 + 0x24);
            *(u32 *)(arg1 + 0x44) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0x48) = *(u32 *)(arg2 + 0x24);
            break;
        }
        if ((a = *(s32 *)(arg2 + 0x20)) != 0 || *(s32 *)(arg2 + 0x24) != 0) {
            *(u32 *)(arg1 + 0x3C) = a;
            *(u32 *)(arg1 + 0x40) = *(u32 *)(arg2 + 0x24);
            *(u32 *)(arg1 + 0x10) = *(u32 *)(arg2 + 0x20);
            *(u32 *)(arg1 + 0x14) = *(u32 *)(arg2 + 0x24);
        } else {
            res = 3;
            *(u32 *)(arg1 + 0x54) = *(u32 *)(arg1 + 0x3C);
            *(u32 *)(arg1 + 0x58) = *(u32 *)(arg1 + 0x40);
        }
        break;
    default:
        res = 4;
        break;
    }
    b = arg3[0];
    if (b < 8) {
    } else {
        inRange = 0;
        if (b >= 0x80 && b < 0x90) {
            inRange = 1;
        }
        if (inRange) {
            b -= 0x78;
        } else {
            b = 0;
        }
    }
    if (!(*(s16 *)arg2 & (1 << b))) {
        res = 4;
    }
    if (left < 0) {
        return -1;
    }
    if (arg4 == 0 && left > 0) {
        while (left-- > 0) {
            if (IPCP_GET8((u8 **)arg0) == -1) {
                return -1;
            }
        }
    }
    return res;
}

static inline s32 OptCode(s32 k) {
    if (k < 8) {
        return k;
    }
    if (k < 0x20) {
        return k + 0x78;
    }
    return 0;
}

static inline void OptAddAll(u32 *buf, s32 maskp, s16 mask) {
    s16 i;
    s32 m;
    u8 *len;

    if (*buf == 0) {
        *buf = fn_8007C79C(0);
        if (*buf == 0) {
            return;
        }
    }
    len = lbl_80175F80 + 1;
    m = mask;
    for (i = 1; i < 0x20; i++, len++) {
        if (m & (1 << i)) {
            fn_800757FC((u8 **)buf, (u8 *)maskp, OptCode(i), *len, 0);
        }
    }
}

u32 fn_80075638(u8 *arg0) {
    u32 buf;
    u8 *st;

    st = FIELD(arg0, u8 **, 0x30);
    buf = 0;
    buf = fn_8007C79C(0);
    if (buf == 0) {
        return 0;
    }
    OptAddAll(&buf, (s32)(st + 0x1C), *(s16 *)(st + 0x1C));
    return buf;
}

void fn_80075734(u8 *arg0, s32 arg1, s16 arg2) {
    OptAddAll((u32 *)arg0, arg1, arg2);
}

void fn_800757FC(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4) {
    u8 *p;
    u8 *blk;
    s16 n;

    n = arg3 - 2;
    if (*arg0 != 0) {
        blk = *arg0;
    } else {
        blk = (u8 *)fn_8007C79C(0);
        if (blk == 0) {
            return;
        }
        *arg0 = blk;
    }
    p = *(u8 **)blk + *(u16 *)(blk + 4);
    p[0] = arg2;
    p[1] = arg3;
    p += 2;
    switch (arg2) {
    case 2:
        break;
    case 1:
        p = (u8 *)fn_8007D5F0(p, *(u32 *)(arg1 + 4));
        p = (u8 *)fn_8007D5F0(p, *(u32 *)(arg1 + 8));
        n -= 8;
        break;
    }
    while (n-- > 0) {
        *p++ = fn_8007C680(arg4, &lbl_804D8B4C, 1) != 1 ? -1 : (s16)lbl_804D8B4C;
    }
    *(u16 *)(blk + 4) += arg3;
}

s32 fn_800758FC(u8 *arg0) {
    u32 m;
    u32 n;
    u8 *q;
    u8 *buf;

    buf = *(u8 **)(lbl_804A9118 + 0x28);
    if (*(u8 **)(arg0 + 0x14) == 0) {
        return 1;
    }
    n = fn_800748E0(*(u8 **)(arg0 + 0x14));
    if (*(s16 *)(arg0 + 0x8A) == 1 && *(u8 **)(arg0 + 0x94) != 0) {
        m = fn_800748E0(*(u8 **)(arg0 + 0x94));
        if (m + n > 0x3B) {
            return 1;
        }
        fn_80074960(buf, *(u8 **)(arg0 + 0x94), m);
        q = buf + m;
        fn_80074960(q, *(u8 **)(arg0 + 0x14), n);
        q[n] = 0;
    } else {
        if (n > 0x3B) {
            return 1;
        }
        fn_80074960(buf, *(u8 **)(arg0 + 0x14), n);
        buf[n] = 0;
    }
    if (fn_800727C8(*(u8 **)(lbl_804A9118 + 0x28), *(s16 *)(arg0 + 0x88)) < 0) {
        return 1;
    }
    return 0;
}
