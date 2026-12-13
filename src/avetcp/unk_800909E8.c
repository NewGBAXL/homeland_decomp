/* AVE-TCP: unk_800909E8 (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern u8 lbl_804A2330[];

s32 fn_800733C0();
s32 fn_800733C4();
s32 fn_80074920();
s32 fn_80074940();
void * fn_80081840();
s32 fn_800818FC();
s32 fn_80081BF8();
void * fn_80081C44();
s16 fn_8008C058();
s16 fn_8008C4F0();
s32 fn_8008CAB4();
void * fn_8008E714();
s16 fn_8008EB5C();
s16 fn_8008ECAC();
s16 fn_8008EDE4();
s16 fn_8008EF50();
s16 fn_8008F0BC();
s16 fn_8008F228();
s16 fn_8008F3BC();
s16 fn_8008F540();
s16 fn_8008F9B4();
s16 fn_8008FA84();
s32 fn_8008FC14();
s32 fn_8008FC78();
s32 fn_8008FCCC();
s16 fn_8008FD20();
s16 fn_8008FEA0();
s16 fn_8008FEBC();
s32 fn_80094C80(void (*task)(void));
s32 fn_80094D08();

void fn_800909E8(void);
s32 fn_80090A34(void);
void fn_80090BE4(void);
s16 fn_80090C08(u8 *arg0, s32 arg1, s32 arg2, s16 arg3);
s16 fn_80090F04(s32 arg0, s32 arg1);
s32 fn_80090FB8(s32 arg0);
void fn_80091058(void);
void fn_800911A0(void);
s16 fn_80091404(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3);
s16 fn_80091574(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5);
s16 fn_800916C4(u8 *arg0, s32 arg1, u8 *arg2, s32 arg3);
s16 fn_800917D0(u8 *p, s32 len, u8 **opt, s16 *optlen);
s32 fn_80091890(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u8 *arg4, s32 arg5);
s16 fn_80091D60(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s16 fn_80091E54(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s16 fn_80091F24(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s16 fn_800920B8(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s16 fn_80092190(s32 arg0, s32 len, u8 *src, s32 ifn);
s16 fn_80092390(); /* K&R */
s16 fn_8009269C(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s16 fn_80092764(u8 *p, s32 len, u8 *addr, s32 arg3);
s16 fn_800928A0(u8 *arg0, u8 *target, s32 flags, u8 *hdr, s32 ifno);
s16 fn_80092C18(u8 *arg0);
s16 fn_80092D5C(u8 *arg0);
s16 fn_80092EA4(u8 *arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
s32 fn_80093054(u8 *arg0, u8 *arg1, s32 arg2);
u8 *fn_800931D8(); /* K&R: callers pass the interface unconverted */
u8 *fn_800933D8(s32 arg0, s32 arg1, s16 arg2);
u8 *fn_8009356C(s32 arg0);
s32 fn_80093630(s32 arg0, u8 *arg1, s16 arg2);
u8 *fn_800937E0(void);
void fn_800938A8(u8 *arg0);

void fn_800909E8(void) {
    u8 *st = lbl_804A2330;

    fn_80094C80(fn_80090BE4);
    fn_800733C0(st);
    FIELD(st, s16 *, 2) = 0;
    FIELD(st, s16 *, 4) = 0;
}

/* A packet waiting for its neighbour's link address. */
typedef struct Pending {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u8 mHdr[0x28];
    /* 0x30 */ s16 mTotal;
    /* 0x32 */ u8 unk32[2];
    /* 0x34 */ u8 *mData;
} Pending;

/* A neighbour cache entry (0x48 bytes, tagged "NCE"). */
typedef struct Nce {
    /* 0x00 */ u8 mTag[3];
    /* 0x03 */ u8 mUsed;
    /* 0x04 */ s16 mProbe; /* 0..4: the probe state */
    /* 0x06 */ s16 m06;
    /* 0x08 */ s16 mIf;
    /* 0x0A */ s16 mTimer;
    /* 0x0C */ u8 mFlags; /* 0x80: report when dropped */
    /* 0x0D */ u8 unk0D[3];
    /* 0x10 */ u8 *mPending;
    /* 0x14 */ s16 mTries;
    /* 0x16 */ u8 mAddr[16];
    /* 0x26 */ s16 m26;
    /* 0x28 */ u8 mLink[0x20]; /* the link-layer address */
} Nce;

/* A destination entry (0x24 bytes, tagged "DLE"). */
typedef struct Dle {
    /* 0x00 */ u8 mTag[3];
    /* 0x03 */ u8 mUsed;
    /* 0x04 */ s16 mIf;
    /* 0x06 */ s16 m06;
    /* 0x08 */ s16 mTimer;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ u32 mReachable;
    /* 0x10 */ u32 mRetrans;
    /* 0x14 */ u8 mAddr[16];
} Dle;

/* Sets up the three tables (tagged "PEN", "DLE", "NCE") and starts the
 * one-second ager. */
s32 fn_80090A34(void) {
    u8 *both[2];
    u8 *one[2];
    s16 i;
    s32 buf;
    u8 *e;
    Nce *n;
    u8 *found;
    u8 *tab = lbl_804A2330;
    s16 step;

    fn_80074940(tab, 0, 0x30);
    fn_800733C4(tab);
    fn_800938A8(tab);
    step = FIELD(tab, s16 *, 0x14);
    for (i = FIELD(tab, s16 *, 0), e = FIELD(tab, u8 **, 8), buf = FIELD(tab, s32 *, 0x18);
         i > 0; i--, e += 0x38) {
        e[0] = 'P';
        e[1] = 'E';
        e[2] = 'N';
        FIELD(e, s32 *, 0x34) = buf;
        buf += step;
        e[3] = 0;
    }
    for (i = FIELD(tab, s16 *, 4), e = FIELD(tab, u8 **, 0x10); i > 0; i--, e += 0x24) {
        e[0] = 'D';
        e[1] = 'L';
        e[2] = 'E';
        e[3] = 0;
        FIELD(e, s16 *, 6) = 0;
    }
    for (i = FIELD(tab, s16 *, 2), n = FIELD(tab, Nce **, 0xC); i > 0; i--, n++) {
        n->mTag[0] = 'N';
        n->mTag[1] = 'C';
        n->mTag[2] = 'E';
        n->mFlags = 0;
        n->mPending = NULL;
        if (n->mPending != NULL) {
            n->mPending[3] = 0;
            n->mPending = NULL;
        }
        if (n->mFlags & 0x80) {
            found = (u8 *)fn_8009356C((s32)n->mAddr);
            if (found == NULL) {
                one[0] = n->mAddr;
                fn_8008CAB4(n->mIf, 6, one);
            } else {
                both[1] = found + 0x14;
                both[0] = n->mAddr;
                fn_8008CAB4(n->mIf, 7, both);
            }
        }
        n->mUsed = 0;
        n->m26 = 0;
    }
    fn_80094D08(0x3E8, 1, fn_80090BE4);
    return 0;
}

void fn_80090BE4(void) {
    fn_800911A0();
    fn_80091058();
}

/* Drops a neighbour entry's pending packet and reports the address. */
static inline void NdDrop(u8 *e) {
    u8 *q;
    u8 *r;
    u8 *one[1];
    u8 *two[2];

    if ((q = *(u8 **)(e + 0x10)) != 0) {
        q[3] = 0;
        *(u8 **)(e + 0x10) = 0;
    }
    if (e[0xC] & 0x80) {
        if ((r = fn_8009356C((s32)(e + 0x16))) == 0) {
            one[0] = e + 0x16;
            fn_8008CAB4(*(s16 *)(e + 8), 6, one);
        } else {
            two[0] = e + 0x16;
            two[1] = r + 0x14;
            fn_8008CAB4(*(s16 *)(e + 8), 7, two);
        }
    }
}

/* Sends a packet to an IPv6 neighbour, resolving its link address first. */
s16 fn_80090C08(u8 *arg0, s32 arg1, s32 arg2, s16 arg3) {
    s32 unused0; /* frame filler */
    u8 *g;
    u8 *e;
    u32 n;
    u8 *q;
    u8 *p;
    s32 v;
    s16 len;
    u8 cur[8];

    g = lbl_804A2330;
    if (fn_8008FEA0(arg1) != 0) {
        return -2;
    }
    if ((e = fn_800933D8(arg1, 0, 0)) == 0) {
        return -0x10E;
    }
    switch (*(s16 *)(e + 6)) {
    case 2:
        switch (*(s16 *)(e + 4)) {
        case 2:
            *(s16 *)(e + 8) = arg3;
            *(s16 *)(e + 4) = 3;
            *(s16 *)(e + 0xA) = *(s16 *)(g + 0x2C);
        case 1:
        case 3:
        case 4:
            return fn_8008C058(arg0, arg2, arg3, e + 0x28);
        case 0:
            break;
        }
        break;
    case 0:
    case 1:
    case 3:
        NdDrop(e);
        v = 0;
        e[3] = v;
        *(s16 *)(e + 0x26) = v;
        e[3] = 1;
        *(s16 *)(e + 8) = arg3;
        fn_80074960(e + 0x16, (void *)arg1, 0x10);
        *(s16 *)(e + 4) = v;
        break;
    default:
        return -0x10E;
    }
    if (*(u8 **)(e + 0x10) == 0) {
        *(u8 **)(e + 0x10) = fn_800937E0();
    }
    q = *(u8 **)(e + 0x10);
    n = *(u32 *)(arg0 + 4);
    v = *(s32 *)(q + 0x34);
    *(s16 *)(q + 0x30) = 0;
    p = arg0 + n * 0xC;
    while (n != 0) {
        len = *(s16 *)p;
        *(s16 *)(q + 0x30) += len;
        if (*(s16 *)(q + 0x30) > *(s16 *)(g + 0x14)) {
            v = -0x10E;
            goto done;
        }
        fn_800818FC(cur, v);
        fn_8008190C((BufCursor *)cur, (BufCursor *)(arg0 + (n - 1) * 0xC + 0x10), len);
        v += len;
        p -= 0xC;
        n--;
    }
    v = 0;
done:
    if ((s16)v < 0) {
        NdDrop(e);
        e[3] = 0;
        *(s16 *)(e + 0x26) = 0;
        return v;
    }
    fn_80074960(*(u8 **)(e + 0x10) + 8, (void *)arg2, 0x28);
    *(s16 *)(e + 0xA) = *(s16 *)(g + 0x2A);
    *(s16 *)(*(u8 **)(e + 0x10) + 4) = *(s16 *)(e + 0xA);
    *(s16 *)(e + 0x14) = 0;
    return fn_80092C18(e);
}

s16 fn_80090F04(s32 arg0, s32 arg1) {
    u8 sp20[0x18];
    u8 sp10[0x10];
    s16 temp_r31;
    u8 *temp_r3;

    if (fn_8008F228() != 0) {
        return -0x10E;
    }
    temp_r3 = fn_80081C44();
    if (temp_r3 == NULL) {
        return -0x10E;
    }
    FIELD(temp_r3, s32 *, 4) = 0;
    FIELD(temp_r3, s32 *, 8) = 0;
    fn_80074940(sp10, 0, 0x10);
    fn_8008FC14(sp20, arg0);
    temp_r31 = fn_80092EA4((u8 *)(temp_r3), (s32)(arg0), (u8 *)((u8*)&sp10), (s32)(arg1), (s32)(0));
    fn_80081BF8(temp_r3);
    return temp_r31;
}

s32 fn_80090FB8(s32 arg0) {
    u8 pad[0x18]; /* unused (the original's frame has it) */
    s32 sp1C;
    u8 spC[0x10];
    s32 temp_r31;
    u8 *temp_r3;

    temp_r3 = fn_80081C44();
    if (temp_r3 == NULL) {
        return -0x10E;
    }
    FIELD(temp_r3, s32 *, 4) = 0;
    FIELD(temp_r3, s32 *, 8) = 0;
    fn_8008FC78(&sp1C, 2);
    if (fn_8008FA84(spC, arg0) < 0) {
        fn_80074940(spC, 0, 0x10);
    }
    temp_r31 = fn_80093054((u8 *)(temp_r3), spC, (s32)(arg0));
    fn_80081BF8(temp_r3);
    return temp_r31;
}

/* Ages the timed entries: the last one still counting and the last one
 * that ran out (whose matching entry loses bit 7) are reported. */
void fn_80091058(void) {
    u8 *one[1];
    u8 *both[2];
    s16 i;
    Dle *e;
    Dle *live = NULL;
    Dle *expired = NULL;
    Nce *m;
    u8 *tab = lbl_804A2330;

    for (i = FIELD(tab, s16 *, 4), e = FIELD(tab, Dle **, 0x10); i > 0; i--, e++) {
        if (e->mUsed == 1) {
            if (e->mTimer > 1) {
                e->mTimer--;
                live = e;
            } else {
                e->mUsed = 0;
                expired = e;
                e->m06 = 0;
            }
        }
    }
    if (expired != NULL) {
        for (i = FIELD(tab, s16 *, 2), m = FIELD(tab, Nce **, 0xC); i > 0; i--, m++) {
            if (m->mUsed == 1 && fn_80074920(m->mAddr, expired->mAddr, 0x10) == 0) {
                goto found;
            }
        }
        m = NULL;
found:
        if (m != NULL) {
            m->mFlags &= ~0x80;
        }
        if (live != NULL) {
            both[0] = expired->mAddr;
            both[1] = live->mAddr;
            fn_8008CAB4(live->mIf, 7, both);
            return;
        }
        one[0] = expired->mAddr;
        fn_8008CAB4(expired->mIf, 6, one);
    }
}

/* Runs the neighbour entries' timers: a probe is resent until its tries
 * run out, then the entry is dropped (and its address reported). */
void fn_800911A0(void) {
    u8 *both[2];
    u8 *one[2];
    u8 *both2[2];
    u8 *one2[2];
    s16 i;
    Nce *e;
    u8 *found;
    u8 *tab = lbl_804A2330;

    for (i = FIELD(tab, s16 *, 2), e = FIELD(tab, Nce **, 0xC); i > 0; i--, e++) {
        if (e->mUsed == 1) {
            if (e->mTimer > 1) {
                e->mTimer--;
                if (e->mPending != NULL) {
                    FIELD(e->mPending, s16 *, 4)--;
                }
            } else {
                switch (e->mProbe) {
                case 0:
                    if (++e->mTries < FIELD(tab, s16 *, 0x1C)) {
                        fn_80092C18((u8 *)e);
                        e->mTimer = FIELD(tab, s16 *, 0x28);
                    } else {
                        if (e->mPending != NULL) {
                            e->mPending[3] = 0;
                            e->mPending = NULL;
                        }
                        if (e->mFlags & 0x80) {
                            found = (u8 *)fn_8009356C((s32)e->mAddr);
                            if (found == NULL) {
                                one[0] = e->mAddr;
                                fn_8008CAB4(e->mIf, 6, one);
                            } else {
                                both[1] = found + 0x14;
                                both[0] = e->mAddr;
                                fn_8008CAB4(e->mIf, 7, both);
                            }
                        }
                        e->mUsed = 0;
                        e->m26 = 0;
                    }
                    break;
                case 1:
                    e->mProbe = 2;
                    e->mTimer = FIELD(tab, s16 *, 0x24);
                    break;
                case 2:
                    e->mTimer = 0;
                    break;
                case 3:
                    fn_80092D5C((u8 *)e);
                    e->mProbe = 4;
                    e->mTimer = FIELD(tab, s16 *, 0x28);
                    e->mTries = 0;
                    break;
                case 4:
                    if (++e->mTries < FIELD(tab, s16 *, 0x1E)) {
                        fn_80092D5C((u8 *)e);
                        e->mTimer = FIELD(tab, s16 *, 0x28);
                    } else {
                        if (e->mPending != NULL) {
                            e->mPending[3] = 0;
                            e->mPending = NULL;
                        }
                        if (e->mFlags & 0x80) {
                            found = (u8 *)fn_8009356C((s32)e->mAddr);
                            if (found == NULL) {
                                one2[0] = e->mAddr;
                                fn_8008CAB4(e->mIf, 6, one2);
                            } else {
                                both2[1] = found + 0x14;
                                both2[0] = e->mAddr;
                                fn_8008CAB4(e->mIf, 7, both2);
                            }
                        }
                        e->mUsed = 0;
                        e->m26 = 0;
                    }
                    break;
                }
            }
        }
    }
}

s16 fn_80091404(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3) {
    u8 *e;
    u8 *src;
    u8 *tgt;
    u32 len;
    u8 *cur;
    s16 r;
    u32 sub[2];
    u8 srcbuf[0x10];
    u8 tgtbuf[0x10];
    u32 hdr[2];
    u8 opts[0x38];
    s16 optlen;
    struct {
        u8 *mSrc;
        s16 mLen;
        u8 *mLink;
        u8 *mTgt;
    } ev;

    cur = arg0 + 0x18;
    optlen = 0x38;
    len = *(s16 *)(arg0 + 0x18);
    if (len < 0x28U) {
        return -1;
    }
    if (fn_8008FD20(arg1) == 0) {
        return -1;
    }
    fn_800818FC(sub, hdr);
    fn_8008190C((BufCursor *)sub, (BufCursor *)(cur + 4), 0x28);
    src = srcbuf;
    if (fn_8008FEA0(src) != 0) {
        return -1;
    }
    tgt = tgtbuf;
    if (fn_8008FD20(tgt) == 0 && fn_80074920(tgt, src, 0x10) != 0) {
        return -1;
    }
    e = fn_8008E714(src, arg1);
    if (e == NULL || fn_80074920(e + 0x18, arg1, 0x10) != 0) {
        return -1;
    }
    len -= 0x28;
    if (len >= 8U) {
        fn_800817EC((BufCursor *)(cur + 4), 0x28);
        r = fn_80091574((s32)cur, len, (s32)hdr, (s32)opts, (u8 *)&optlen, arg3);
        if (r < 0) {
            return r;
        }
    }
    ev.mSrc = src;
    ev.mLen = *(s16 *)(e + 0x28);
    ev.mLink = e + 0x18;
    ev.mTgt = tgt;
    fn_8008CAB4(arg3, 0xA, &ev);
    return 0;
}

s16 fn_80091574(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5) {
    u8 *opt;
    s16 len;
    u8 *e;
    u32 sub[2];

    while (arg1 >= 8) {
        opt = fn_80081840(arg0 + 4);
        if (opt[1] == 0) {
            return -0x10E;
        }
        len = opt[1] * 8;
        if ((arg1 -= len) < 0) {
            return -0x10E;
        }
        switch ((s32)opt[0]) {
        default:
        case 3:
        case 5:
        case 1:
            fn_800817EC((BufCursor *)(arg0 + 4), len);
            break;
        case 4:
            *(s16 *)arg4 = *(s16 *)arg4 < len ? *(s16 *)arg4 : len;
            fn_800818FC(sub, arg3);
            fn_8008190C((BufCursor *)sub, (BufCursor *)(arg0 + 4), *(s16 *)arg4);
            fn_800817EC((BufCursor *)(arg0 + 4), len);
            break;
        case 2:
            e = fn_800931D8(arg2 + 8, (u32)(opt + 2), len - 2, arg5);
            if (e != NULL && fn_80074920(arg2 + 8, arg2 + 0x18, 0x10) != 0) {
                e[0xC] |= 0x80;
            }
            fn_800817EC((BufCursor *)(arg0 + 4), len);
            break;
        }
    }
    return 0;
}

s16 fn_800916C4(u8 *arg0, s32 arg1, u8 *arg2, s32 arg3) {
    s16 optlen;
    BufCursor cur;
    u8 hdr[0x18];
    u8 *opt;
    u8 *p;
    s32 len;
    s16 r;

    p = arg0 + 0x18;
    opt = 0;
    optlen = 0;
    len = *(s16 *)(arg0 + 0x18);
    if ((u32)len < 0x18U) {
        return -1;
    }
    fn_800818FC(&cur, hdr);
    fn_8008190C(&cur, (BufCursor *)(p + 4), 0x18);
    if (fn_8008FEA0(hdr + 8) != 0) {
        return -1;
    }
    len -= 0x18;
    if ((u32)len >= 8U) {
        fn_800817EC((BufCursor *)(p + 4), 0x18);
        r = fn_800917D0(p, len, &opt, &optlen);
        if (r < 0) {
            return r;
        }
    }
    if (fn_8008FEA0(arg2) != 0 && ((hdr[4] & 0x40) || optlen == 0)) {
        return -1;
    }
    return fn_80091890(hdr, opt, optlen, arg1, arg2, arg3);
}

s16 fn_800917D0(u8 *p, s32 len, u8 **opt, s16 *optlen) {
    u8 *o;
    s16 n;

    while (len >= 8) {
        o = fn_80081840((BufCursor *)(p + 4));
        if (o[1] == 0) {
            return -0x10E;
        }
        n = o[1] * 8;
        len -= n;
        if (len < 0) {
            return -0x10E;
        }
        if ((s32)o[0] != 2) {
            fn_800817EC((BufCursor *)(p + 4), n);
        } else {
            *opt = o + 2;
            *optlen = n - 2;
            fn_800817EC((BufCursor *)(p + 4), n);
        }
    }
    return 0;
}

s32 fn_80091890(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3, u8 *arg4, s32 arg5) {
    u8 *sp34;
    u8 *both[2];
    s16 temp_r0;
    s16 var_r0;
    s16 var_r0_2;
    s16 var_r0_3;
    s16 var_r21;
    s16 var_r24;
    s32 temp_r5;
    s32 var_r22;
    u8 *temp_r3;
    u8 *var_r22_2;
    u8 *var_r23;
    Nce *var_r30;

    if (fn_8008F0BC(arg0 + 8, arg5) != 0) {
        sp34 = arg0 + 8;
        fn_8008CAB4(arg5, 1, &sp34);
        return 0;
    }
    if (fn_8008EF50(arg0 + 8, arg5) != 0) {
        return 0;
    }
    var_r24 = FIELD(lbl_804A2330, s16 *, 2);
    var_r30 = FIELD(lbl_804A2330, Nce **, 0xC);
loop_9:
    if (var_r24 <= 0) {
        var_r30 = NULL;
    } else if ((var_r30->mUsed == 1) && (fn_80074920(var_r30->mAddr, arg0 + 8, 0x10) == 0)) {

    } else {
        var_r24 -= 1;
        var_r30++;
        goto loop_9;
    }
    if (var_r30 == NULL) {
        return 0;
    }
    if (((var_r30->mFlags ^ FIELD(arg0, u8 *, 4)) & 0x80) && ((arg2 == 0) || (arg1 == NULL) || ((var_r30->m26 == arg2) && (fn_80074920(var_r30->mLink, arg1) == 0)) || (FIELD(arg0, u8 *, 4) & 0x20))) {
        if (FIELD(arg0, u8 *, 4) & 0x80) {
            var_r30->mFlags |= 0x80;
            sp34 = arg0 + 8;
            fn_8008CAB4(arg5, 8, &sp34);
        } else {
            var_r23 = NULL;
            var_r30->mFlags |= 0xFF7F;
            var_r21 = FIELD(lbl_804A2330, s16 *, 4);
            var_r22_2 = FIELD(lbl_804A2330, u8 **, 0x10);
loop_27:
            if (var_r21 > 0) {
                if ((u8) FIELD(var_r22_2, u8 *, 3) == 1) {
                    if (fn_80074920(var_r22_2 + 0x14, arg0 + 8, 0x10) == 0) {
                        FIELD(var_r22_2, u8 *, 3) = 0U;
                        FIELD(var_r22_2, s16 *, 6) = 0;
                    } else {
                        var_r23 = var_r22_2;
                    }
                }
                var_r21 -= 1;
                var_r22_2 += 0x24;
                goto loop_27;
            }
            if (var_r23 == NULL) {
                sp34 = arg0 + 8;
                fn_8008CAB4(arg5, 9, &sp34);
            } else {
                both[1] = var_r23 + 0x14;
                both[0] = arg0 + 8;
                fn_8008CAB4(arg5, 7, both);
            }
        }
    }
    temp_r0 = var_r30->mProbe;
    if (temp_r0 != 1) {
        if (temp_r0 < 1) {
            if (temp_r0 < 0) {
                goto block_72;
            }
            if ((arg2 != 0) && (arg1 != NULL)) {
                var_r0 = arg2;
                if ((u32) var_r0 > 0x20U) {
                    var_r0 = 0x20;
                }
                var_r30->m26 = var_r0;
                fn_80074960(var_r30->mLink, arg1, var_r30->m26);
                if (FIELD(arg0, u8 *, 4) & 0x40) {
                    var_r30->mProbe = 1;
                    var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x26);
                } else {
                    var_r30->mProbe = 2;
                    var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x24);
                }
                var_r30->mFlags = (u8) FIELD(arg0, u8 *, 4);
                if (var_r30->mPending != NULL) {
                    temp_r3 = fn_80081C44();
                    if (temp_r3 == NULL) {
                        var_r22 = -0x10E;
                    } else {
                        FIELD(temp_r3, s32 *, 4) = 0;
                        FIELD(temp_r3, s32 *, 8) = (s32) ((Pending *)var_r30->mPending)->mTotal;
                        FIELD((temp_r3 + (FIELD(temp_r3, s32 *, 4) * 0xC)), s16 *, 0xC) = (s16) ((Pending *)var_r30->mPending)->mTotal;
                        temp_r5 = FIELD(temp_r3, s32 *, 4) * 0xC;
                        fn_800818FC(temp_r3 + (temp_r5 + 0x10), ((Pending *)var_r30->mPending)->mData, temp_r5);
                        FIELD(temp_r3, s32 *, 4) += 1;
                        var_r22 = fn_8008C058(temp_r3, var_r30->mPending + 8, var_r30->mIf, var_r30->mLink);
                        fn_80081BF8(temp_r3);
                    }
                    var_r30->mPending[3] = 0;
                    var_r30->mPending = NULL;
                    return var_r22;
                }
                goto block_72;
            }
            goto block_72;
        }
        if (temp_r0 < 5) {
            if ((arg2 != 0) && (arg1 != NULL) && ((var_r30->m26 != arg2) || (fn_80074920(var_r30->mLink, arg1) != 0))) {
                if (FIELD(arg0, u8 *, 4) & 0x20) {
                    var_r0_2 = arg2;
                    if ((u32) var_r0_2 > 0x20U) {
                        var_r0_2 = 0x20;
                    }
                    var_r30->m26 = var_r0_2;
                    fn_80074960(var_r30->mLink, arg1, var_r30->m26);
                    if (FIELD(arg0, u8 *, 4) & 0x40) {
                        var_r30->mProbe = 1;
                        var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x26);
                    } else {
                        var_r30->mProbe = 2;
                        var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x24);
                    }
                    var_r30->mFlags = (u8) FIELD(arg0, u8 *, 4);
                }
            } else if (FIELD(arg0, u8 *, 4) & 0x40) {
                var_r30->mProbe = 1;
                var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x26);
                var_r30->mFlags = (u8) FIELD(arg0, u8 *, 4);
            }
        }
        goto block_72;
    }
    if ((arg2 != 0) && (arg1 != NULL) && ((var_r30->m26 != arg2) || (fn_80074920(var_r30->mLink, arg1) != 0))) {
        if (FIELD(arg0, u8 *, 4) & 0x20) {
            var_r0_3 = arg2;
            if ((u32) var_r0_3 > 0x20U) {
                var_r0_3 = 0x20;
            }
            var_r30->m26 = var_r0_3;
            fn_80074960(var_r30->mLink, arg1, var_r30->m26);
            var_r30->mFlags = (u8) FIELD(arg0, u8 *, 4);
            if (FIELD(arg0, u8 *, 4) & 0x40) {
                var_r30->mProbe = 1;
                var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x26);
            } else {
                goto block_58;
            }
        } else {
block_58:
            var_r30->mProbe = 2;
            var_r30->mTimer = (s16) FIELD(lbl_804A2330, s16 *, 0x24);
        }
    }
block_72:
    return 0;
}

s16 fn_80091D60(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 sp30[1];
    u32 sp20[4];
    u32 sp18[2];
    s16 temp_r31;
    s16 temp_r3;
    u8 * temp_r30;
    u32 temp_r31_2;

    temp_r30 = arg0 + 0x18;
    temp_r31 = FIELD(arg0, s16 *, 0x18);
    if ((u32) temp_r31 < 0x18U) {
        return -1;
    }
    if ((fn_8008FEBC(arg1) != 0) && (fn_8008F3BC(arg2, arg3) == 0)) {
        return -1;
    }
    fn_800818FC(&sp30, &sp18);
    fn_8008190C((BufCursor*)((u8*)&sp30), (BufCursor*)(temp_r30 + 4), (u32)(0x18));
    if (fn_8008FEA0(&sp20) != 0) {
        return -1;
    }
    temp_r31_2 = temp_r31 - 0x18;
    if (temp_r31_2 >= 8U) {
        fn_800817EC((BufCursor*)(temp_r30 + 4), (u32)(0x18));
        temp_r3 = fn_80091E54((s32)(temp_r30), (s32)(temp_r31_2), (s32)(arg1), (s32)(arg3));
        if (temp_r3 < 0) {
            return temp_r3;
        }
    }
    return fn_80091F24((s32)((u8*)&sp18), (s32)(arg1), (s32)(arg2), (s32)(arg3));
}

s16 fn_80091E54(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    u8 *opt;
    s16 len;

    while (arg1 >= 8) {
        opt = fn_80081840(arg0 + 4);
        if (opt[1] == 0) {
            return -0x10E;
        }
        len = opt[1] * 8;
        if ((arg1 -= len) < 0) {
            return -0x10E;
        }
        if ((s32)opt[0] != 1) {
            fn_800817EC((BufCursor *)(arg0 + 4), len);
            continue;
        }
        if (fn_8008FEBC(arg2) != 0) {
            return -0x10E;
        }
        {
            extern u8 *fn_800931D8(u32, u32, s16, s16);
            fn_800931D8(arg2, (u32)(opt + 2), (s16)(len - 2), arg3);
        }
        fn_800817EC((BufCursor *)(arg0 + 4), len);
    }
    return 0;
}

/* A neighbour solicitation's addresses and its link-address option. */
typedef struct NsInfo {
    /* 0x00 */ u8 mDst[16];
    /* 0x10 */ u8 mSrc[16];
    /* 0x20 */ u8 unk20[8];
    /* 0x28 */ u8 mOptType;
    /* 0x29 */ u8 mOptLen; /* in 8-byte units */
    /* 0x2A */ u8 mOptData[0x20];
} NsInfo;

s16 fn_80091F24(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    NsInfo info;
    u8 *one[2];
    IoList *buf;
    s32 flags;
    s16 len;
    s16 ret;

    flags = 0;
    if (fn_8008F0BC(arg0 + 8, arg3) != 0) {
        one[0] = (u8 *)(arg0 + 8);
        fn_8008CAB4(arg3, 1, one);
        return 0;
    }
    if (fn_8008EF50(arg0 + 8, arg3) == 0) {
        return 0;
    }
    fn_80074960(info.mDst, (const void *)(arg0 + 8), 0x10);
    buf = (IoList *)fn_80081C44();
    if (buf == NULL) {
        return -0x10E;
    }
    buf->mCount = 0;
    buf->unk8 = 0;
    if (fn_8008FEBC(arg1) != 0) {
        fn_8008FCCC(info.mSrc, 2);
    } else {
        fn_80074960(info.mSrc, (const void *)arg1, 0x10);
    }
    if (fn_8008FEA0(arg2) != 0) {
        len = fn_8008F9B4(info.mOptData, 0x20, arg3);
        if (len > 0) {
            s16 n = len + 2;
            info.mOptType = 2;
            info.mOptLen = n >> 3;
            buf->unk8 += n;
            buf->mVecs[buf->mCount].mLen = n;
            fn_800818FC(&buf->mVecs[buf->mCount].mCur, &info.mOptType, n);
            flags |= 0x20;
            buf->mCount++;
        }
    }
    ret = fn_800928A0((u8 *)buf, (u8 *)(arg0 + 8), flags, info.mDst, arg3);
    fn_80081BF8((u8 *)buf);
    return ret;
}

s16 fn_800920B8(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 sp28[2];
    u32 sp18[4];
    s16 temp_r31;
    s16 temp_r3;
    u8 * temp_r30;
    u32 temp_r31_2;

    temp_r30 = arg0 + 0x18;
    temp_r31 = FIELD(arg0, s16 *, 0x18);
    if ((u32) temp_r31 < 0x10U) {
        return -1;
    }
    if (fn_8008FD20(arg1) == 0) {
        return -1;
    }
    fn_800818FC(&sp28, &sp18);
    fn_8008190C((BufCursor*)((u8*)&sp28), (BufCursor*)(temp_r30 + 4), (u32)(0x10));
    temp_r31_2 = temp_r31 - 0x10;
    if (temp_r31_2 >= 8U) {
        fn_800817EC((BufCursor*)(temp_r30 + 4), (u32)(0x10));
        temp_r3 = fn_80092190((s32)(temp_r30), (s32)(temp_r31_2), (u8 *)(arg1), arg3);
        if (temp_r3 < 0) {
            return temp_r3;
        }
    }
    return fn_80092390((u8 *)sp18, (s32)(arg1), arg3);
}

/* Runs a router advertisement's options: the source link-layer address,
 * the prefixes and the MTU; without a link-layer address, the router's
 * neighbour entry is marked as one too. */
s16 fn_80092190(s32 arg0, s32 len, u8 *src, s32 ifn) {
    BufCursor c;
    u8 pre[0x20];
    struct {
        u8 *mAddr;
        u16 mLen;
        u32 mValid;
        u32 mPref;
    } pi;
    u8 mtu[8];
    struct {
        u8 *mSrc;
        u32 mMtu;
    } mi;
    u8 *pkt = (u8 *)arg0;
    s16 olen;
    u8 *o;
    u8 *lla;
    s16 n;
    u8 *e;

    lla = 0;
    while (len >= 8) {
        o = fn_80081840(pkt + 4);
        if (o[1] == 0) {
            return -0x10E;
        }
        olen = o[1] << 3;
        if ((len -= olen) < 0) {
            return -0x10E;
        }
        switch (o[0]) {
        default:
            fn_800817EC((BufCursor *)(pkt + 4), olen);
            break;
        case 1:
            lla = o + 2;
            fn_800931D8((u32)src, (u32)lla, olen - 2, ifn)[0xC] |= 0x80;
            fn_800817EC((BufCursor *)(pkt + 4), olen);
            break;
        case 3:
            if (olen == sizeof(pre)) {
                fn_800818FC(&c, pre);
                fn_8008190C(&c, (BufCursor *)(pkt + 4), 0x20);
                pi.mAddr = pre + 0x10;
                pi.mLen = pre[2];
                pi.mValid = *(u32 *)(pre + 8);
                pi.mPref = *(u32 *)(pre + 4);
                fn_8008CAB4(ifn, 2, &pi);
            }
            fn_800817EC((BufCursor *)(pkt + 4), olen);
            break;
        case 5:
            if (olen == sizeof(mtu)) {
                fn_800818FC(&c, mtu);
                fn_8008190C(&c, (BufCursor *)(pkt + 4), 8);
                mi.mSrc = src;
                mi.mMtu = *(u32 *)(mtu + 4);
                fn_8008CAB4(ifn, 4, &mi);
            }
            fn_800817EC((BufCursor *)(pkt + 4), olen);
            break;
        }
    }
    if (lla == 0) {
        n = *(s16 *)(lbl_804A2330 + 2);
        e = *(u8 **)(lbl_804A2330 + 0xC);
        while (n > 0) {
            if (e[3] == 1 && fn_80074920(e + 0x16, src, 0x10) == 0) {
                goto found;
            }
            n--;
            e += 0x48;
        }
        e = 0;
    found:
        if (e != 0) {
            e[0xC] |= 0x80;
        }
    }
    return 0;
}

/* A router advertisement from src (K&R: the caller passes the address as
 * an int): updates or drops the default router entry and reports it. */
s16 fn_80092390(arg0, arg1, arg2)
    u8 *arg0;
    s32 arg1;
    s32 arg2;
{
    u8 *one[1];
    u8 *both[2];
    struct {
        u8 *mAddr;
        u8 mValue;
    } note;
    s16 i;
    Dle *d;
    Dle *other;
    Nce *n;
    u8 *tab = lbl_804A2330;

    for (i = FIELD(tab, s16 *, 4), d = FIELD(tab, Dle **, 0x10); i > 0; i--, d++) {
        if (d->mUsed == 1 && fn_80074920(d->mAddr, arg1, 0x10) == 0) {
            goto have;
        }
    }
    d = NULL;
have:
    if (d == NULL) {
        if (FIELD(arg0, u16 *, 6) != 0) {
            fn_80093630(arg1, arg0, arg2);
            one[0] = (u8 *)arg1;
            fn_8008CAB4(arg2, 5, one);
        } else {
            for (i = FIELD(tab, s16 *, 2), n = FIELD(tab, Nce **, 0xC); i > 0; i--, n++) {
                if (n->mUsed == 1 && fn_80074920(n->mAddr, arg1, 0x10) == 0) {
                    goto have_n;
                }
            }
            n = NULL;
        have_n:
            if (n != NULL) {
                n->mFlags &= ~0x80;
            }
            one[0] = (u8 *)arg1;
            fn_8008CAB4(arg2, 6, one);
        }
    } else if (FIELD(arg0, u16 *, 6) != 0) {
        one[0] = (u8 *)arg1;
        fn_8008CAB4(arg2, 5, one);
        d->mIf = arg2;
        d->mTimer = FIELD(arg0, u16 *, 6);
        if (FIELD(arg0, u32 *, 8) != 0) {
            d->mReachable = FIELD(arg0, u32 *, 8);
            FIELD(tab, s16 *, 0x26) = d->mReachable / 1000;
        }
        if (FIELD(arg0, u32 *, 0xC) != 0) {
            d->mRetrans = FIELD(arg0, u32 *, 0xC);
            FIELD(tab, s16 *, 0x28) = d->mRetrans / 1000;
            FIELD(tab, s16 *, 0x2A) = d->mRetrans / 1000 + 1;
        }
    } else {
        for (i = FIELD(tab, s16 *, 2), n = FIELD(tab, Nce **, 0xC); i > 0; i--, n++) {
            if (n->mUsed == 1 && fn_80074920(n->mAddr, arg1, 0x10) == 0) {
                goto have_n2;
            }
        }
        n = NULL;
    have_n2:
        if (n != NULL) {
            n->mFlags &= ~0x80;
        }
        other = NULL;
        for (i = FIELD(tab, s16 *, 4), d = FIELD(tab, Dle **, 0x10); i > 0; i--, d++) {
            if (d->mUsed == 1) {
                if (fn_80074920(d->mAddr, arg1, 0x10) == 0) {
                    d->mUsed = 0;
                    d->m06 = 0;
                } else {
                    other = d;
                }
            }
        }
        if (other == NULL) {
            one[0] = (u8 *)arg1;
            fn_8008CAB4(arg2, 6, one);
        } else {
            both[1] = other->mAddr;
            both[0] = (u8 *)arg1;
            fn_8008CAB4(arg2, 7, both);
        }
    }
    if (arg0[4] != 0) {
        note.mAddr = (u8 *)arg1;
        note.mValue = arg0[4];
        fn_8008CAB4(arg2, 3, &note);
    }
    return 0;
}

s16 fn_8009269C(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 sp28[2];
    u32 sp20[2];
    s32 sp18[2];
    s16 temp_r31;
    s16 temp_r3;
    u8 * temp_r30;
    u32 temp_r31_2;

    temp_r30 = arg0 + 0x18;
    temp_r31 = FIELD(arg0, s16 *, 0x18);
    if ((u32) temp_r31 < 8U) {
        return -1;
    }
    fn_800818FC(&sp28, &sp20);
    fn_8008190C((BufCursor*)((u8*)&sp28), (BufCursor*)(temp_r30 + 4), (u32)(8));
    temp_r31_2 = temp_r31 - 8;
    if (temp_r31_2 >= 8U) {
        fn_800817EC((BufCursor*)(temp_r30 + 4), (u32)(8));
        temp_r3 = fn_80092764((u8 *)(temp_r30), (s32)(temp_r31_2), (u8 *)(arg1), (s32)(arg3));
        if (temp_r3 < 0) {
            return temp_r3;
        }
    }
    sp18[0] = arg1;
    fn_8008CAB4(arg3, 0xC, sp18);
    return 0;
}

/* The neighbour entry for addr (0: none). */
static inline u8 *Nd6FindByAddr(u8 *addr) {
    s16 n;
    u8 *o;

    n = *(s16 *)(lbl_804A2330 + 2);
    o = *(u8 **)(lbl_804A2330 + 0xC);
    for (; n > 0; n--, o += 0x48) {
        if (o[3] == 1 && fn_80074920(o + 0x16, addr, 0x10) == 0) {
            return o;
        }
    }
    return 0;
}

s16 fn_80092764(u8 *p, s32 len, u8 *addr, s32 arg3) {
    s16 n;
    u8 *found;
    u8 *o;

    found = NULL;
    while (len >= 8) {
        o = fn_80081840((BufCursor *)(p + 4));
        if (o[1] == 0) {
            return -0x10E;
        }
        n = o[1] * 8;
        if ((len -= n) < 0) {
            return -0x10E;
        }
        if ((s32)o[0] != 1) {
            fn_800817EC((BufCursor *)(p + 4), n);
        } else {
            if (fn_8008FEBC(addr) == 0) {
                found = o + 2;
                fn_800931D8((u32)addr, (u32)found, n - 2, arg3);
            }
            fn_800817EC((BufCursor *)(p + 4), n);
        }
    }
    if (found != NULL) {
        o = Nd6FindByAddr(addr);
        if (o != NULL) {
            o[0xC] &= ~0x80;
        }
    }
    return 0;
}

/* A neighbour advertisement (ICMPv6 type 0x88): its fixed part. */
typedef struct NaMsg {
    /* 0x00 */ u8 mType;
    /* 0x01 */ u8 mCode;
    /* 0x02 */ s16 mSum;
    /* 0x04 */ u8 mFlags; /* 0x40: solicited */
    /* 0x05 */ u8 mRsv[3];
    /* 0x08 */ u8 mTarget[16];
} NaMsg;

/* Sends a neighbour advertisement for target to the destination in hdr
 * (an IPv6 header); a unicast one waits in the destination's neighbour
 * entry until its link address is known. */
s16 fn_800928A0(u8 *arg0, u8 *target, s32 flags, u8 *hdr, s32 ifno) {
    IoList *list = (IoList *)arg0;
    NaMsg na;
    BufCursor cur;
    u8 *both[2];
    u8 *one[2];
    u8 *tab;
    u8 *hop;
    Nce *e;
    Pending *pend;
    u8 *data;
    IoVec *v;
    u32 i;
    s16 n;
    s16 ret;
    u8 *found;

    if (fn_8008FEA0(target) != 0) {
        return -0x10E;
    }
    if (fn_8008FEBC(hdr) != 0) {
        ret = fn_8008FA84(hdr, ifno);
        if (ret < 0) {
            return ret;
        }
    } else if (fn_8008EDE4(hdr, ifno) == 0) {
        return -0x10E;
    }
    FIELD(hdr, s16 *, 0x24) = 0;
    FIELD(hdr, s32 *, 0x20) = 0;
    hdr[0x27] = 0x3A;
    hdr[0x26] = 0xFF;
    list->unk8 += 0x18;
    list->mVecs[list->mCount].mLen = 0x18;
    fn_800818FC(&list->mVecs[list->mCount].mCur, &na, 0x18);
    list->mCount++;
    na.mType = 0x88;
    na.mCode = 0;
    na.mFlags = flags;
    fn_80074940(na.mRsv, 0, 3);
    fn_80074960(na.mTarget, target, 0x10);
    if (fn_8008FEA0(hdr + 0x10) != 0 || fn_8008EB5C(ifno) == 0) {
        na.mFlags |= 0xFFBF; /* (sic: clearing the solicited bit was meant) */
        na.mSum = 0;
        na.mSum = fn_8008C4F0(hdr, hdr + 0x10, hdr[0x27], arg0, 1);
        hop = NULL;
    } else {
        e = (Nce *)fn_800933D8((s32)(hdr + 0x10), 0, 0);
        if (e == NULL) {
            return -0x10E;
        }
        na.mFlags |= 0x40;
        na.mSum = 0;
        na.mSum = fn_8008C4F0(hdr, hdr + 0x10, hdr[0x27], arg0, 1);
        switch (e->m06) {
        case 2:
            hop = (u8 *)e + 0x28;
            break;
        case 0:
        case 1:
        default:
            e->mIf = ifno;
            e->mProbe = 0;
            e->mTimer = FIELD(lbl_804A2330, s16 *, 0x2A);
            e->mTries = 0;
            fn_80074960(e->mAddr, hdr + 0x10, 0x10);
            if (e->mPending == NULL) {
                e->mPending = fn_800937E0();
            }
            pend = (Pending *)e->mPending;
            tab = lbl_804A2330;
            i = list->mCount;
            data = pend->mData;
            pend->mTotal = 0;
            for (v = (IoVec *)(arg0 + i * 0xC); i != 0; i--, v--) {
                n = v->mLen;
                pend->mTotal += n;
                if (pend->mTotal > FIELD(tab, s16 *, 0x14)) {
                    ret = -0x10E;
                    goto copied;
                }
                fn_800818FC(&cur, data);
                fn_8008190C(&cur, &list->mVecs[i - 1].mCur, n);
                data += n;
            }
            ret = 0;
        copied:
            if (ret < 0) {
                if (e->mPending != NULL) {
                    e->mPending[3] = 0;
                    e->mPending = NULL;
                }
                if (e->mFlags & 0x80) {
                    found = (u8 *)fn_8009356C((s32)e->mAddr);
                    if (found == NULL) {
                        one[0] = e->mAddr;
                        fn_8008CAB4(e->mIf, 6, one);
                    } else {
                        both[1] = found + 0x14;
                        both[0] = e->mAddr;
                        fn_8008CAB4(e->mIf, 7, both);
                    }
                }
                e->mUsed = 0;
                e->m26 = 0;
                return ret;
            }
            fn_80074960(e->mPending + 8, hdr, 0x28);
            return fn_80092C18((u8 *)e);
        }
    }
    return fn_8008C058(arg0, hdr, ifno, hop);
}

/* A neighbour cache entry (0x48 bytes; only the fields used here). */
typedef struct Nd6Neigh {
    /* 0x00 */ u8 unk0[3];
    /* 0x03 */ u8 mUsed;
    /* 0x04 */ s16 mState;
    /* 0x06 */ s16 mHow;
    /* 0x08 */ s16 mIf;
    /* 0x0A */ s16 mTime;
    /* 0x0C */ u8 mFlags; /* 0x80: a router */
    /* 0x0D */ u8 unkD[3];
    /* 0x10 */ u8 *mPending;
    /* 0x14 */ u8 unk14[2];
    /* 0x16 */ u8 mAddr[0x10];
    /* 0x26 */ s16 mLinkLen;
    /* 0x28 */ u8 mLink[0x20];
} Nd6Neigh;

s16 fn_80092C18(u8 *arg0) {
    s16 ret;
    Nd6Neigh *e;
    u8 *r;
    u8 *q;
    s32 pad[3];
    u8 dst[0x10];
    u8 src[0x10];
    u8 *two[2];
    s16 sfill0;
    u8 *one[1];

    e = (Nd6Neigh *)arg0;
    q = fn_80081C44();
    if (q == NULL) {
        if (e->mPending != NULL) {
            e->mPending[3] = 0;
            e->mPending = NULL;
        }
        if (e->mFlags & 0x80) {
            r = fn_8009356C((s32)e->mAddr);
            if (r == NULL) {
                one[0] = e->mAddr;
                fn_8008CAB4(e->mIf, 6, one);
            } else {
                two[1] = r + 0x14;
                two[0] = e->mAddr;
                fn_8008CAB4(e->mIf, 7, two);
            }
        }
        e->mUsed = 0;
        e->mLinkLen = 0;
        return -0x10E;
    }
    *(s32 *)(q + 4) = 0;
    *(s32 *)(q + 8) = 0;
    if (e->mPending != NULL && fn_8008ECAC(e->mPending + 8, e->mIf) != 0) {
        fn_80074960(src, e->mPending + 8, 0x10);
    } else {
        fn_8008FA84(src, e->mIf);
    }
    fn_8008FC14(dst, e->mAddr);
    ret = fn_80092EA4(q, (s32)e->mAddr, src, e->mIf, 0);
    fn_80081BF8(q);
    return ret;
}

s16 fn_80092D5C(u8 *arg0) {
    s16 ret;
    Nd6Neigh *e;
    u8 *r;
    u8 *q;
    s32 pad[3];
    u8 dst[0x10];
    u8 src[0x10];
    u8 *two[2];
    s16 sfill0;
    u8 *one[1];

    e = (Nd6Neigh *)arg0;
    q = fn_80081C44();
    if (q == NULL) {
        if (e->mPending != NULL) {
            e->mPending[3] = 0;
            e->mPending = NULL;
        }
        if (e->mFlags & 0x80) {
            r = fn_8009356C((s32)e->mAddr);
            if (r == NULL) {
                one[0] = e->mAddr;
                fn_8008CAB4(e->mIf, 6, one);
            } else {
                two[1] = r + 0x14;
                two[0] = e->mAddr;
                fn_8008CAB4(e->mIf, 7, two);
            }
        }
        e->mUsed = 0;
        e->mLinkLen = 0;
        return -0x10E;
    }
    *(s32 *)(q + 4) = 0;
    *(s32 *)(q + 8) = 0;
    if (e->mPending != NULL && fn_8008ECAC(e->mPending + 8, e->mIf) != 0) {
        fn_80074960(src, e->mPending + 8, 0x10);
    } else {
        fn_8008FA84(src, e->mIf);
    }
    fn_80074960(dst, e->mAddr, 0x10);
    ret = fn_80092EA4(q, (s32)e->mAddr, src, e->mIf, (s32)e->mLink);
    fn_80081BF8(q);
    return ret;
}

s16 fn_80092EA4(u8 *arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4) {
    s32 link;
    s32 ifx;
    u8 *src;
    s32 tgt;
    IoList *q;
    struct {
        u8 mType;
        u8 mCode;
        s16 mSum;
        s32 mRsv;
        u8 mTarget[0x10];
    } ns;
    struct {
        u8 mType;
        u8 mLen;
        u8 mLla[0x22];
    } opt;
    s16 n;
    s16 len;
    s32 fn_800818FC(void *dst, void *src, s16 len);

    q = (IoList *)arg0;
    tgt = arg1;
    src = arg2;
    ifx = arg3;
    link = arg4;
    if (fn_8008FEA0(tgt) != 0) {
        return -0x10E;
    }
    if (fn_8008FEA0(src + 0x10) != 0) {
        link = 0;
    }
    if (fn_8008FEBC(src) == 0) {
        n = fn_8008F540(src, ifx);
        if (n < 0) {
            return n;
        }
        n = fn_8008F9B4(opt.mLla, 0x20, ifx);
        if (n > 0) {
            len = n + 2;
            opt.mType = 1;
            opt.mLen = len >> 3;
            q->unk8 += len;
            q->mVecs[q->mCount].mLen = len;
            fn_800818FC(&q->mVecs[q->mCount].mCur, &opt, len);
            q->mCount++;
        }
    }
    *(s16 *)(src + 0x24) = 0;
    *(s32 *)(src + 0x20) = 0;
    src[0x27] = 0x3A;
    src[0x26] = 0xFF;
    q->unk8 += 0x18;
    q->mVecs[q->mCount].mLen = 0x18;
    fn_800818FC(&q->mVecs[q->mCount].mCur, &ns, 0x18);
    q->mCount++;
    ns.mType = 0x87;
    ns.mCode = 0;
    ns.mRsv = 0;
    fn_80074960(ns.mTarget, (void *)tgt, 0x10);
    ns.mSum = 0;
    ns.mSum = fn_8008C4F0(src, src + 0x10, src[0x27], q, 1);
    return fn_8008C058(q, src, ifx, link);
}

s32 fn_80093054(u8 *arg0, u8 *arg1, s32 arg2) {
    u8 *src;
    IoList *q;
    s32 ifx;
    struct {
        u8 mType;
        u8 mCode;
        s16 mSum;
        s32 mRsv;
    } rs;
    struct {
        u8 mType;
        u8 mLen;
        u8 mLla[0x22];
    } opt;
    s16 n;
    s16 len;
    s32 fn_800818FC(void *dst, void *src, s16 len);

    q = (IoList *)arg0;
    src = arg1;
    ifx = arg2;
    if (fn_8008FEA0(src + 0x10) == 0) {
        return -0x10E;
    }
    if (fn_8008FEBC(src) == 0) {
        n = fn_8008F9B4(opt.mLla, 0x20, ifx);
        if (n > 0) {
            len = n + 2;
            opt.mType = 1;
            opt.mLen = len >> 3;
            q->unk8 += len;
            q->mVecs[q->mCount].mLen = len;
            fn_800818FC(&q->mVecs[q->mCount].mCur, &opt, len);
            q->mCount++;
        }
    }
    *(s16 *)(src + 0x24) = 0;
    *(s32 *)(src + 0x20) = 0;
    src[0x27] = 0x3A;
    src[0x26] = 0xFF;
    q->unk8 += 8;
    q->mVecs[q->mCount].mLen = 8;
    fn_800818FC(&q->mVecs[q->mCount].mCur, &rs, 8);
    q->mCount++;
    rs.mType = 0x85;
    rs.mCode = 0;
    rs.mRsv = 0;
    rs.mSum = 0;
    rs.mSum = fn_8008C4F0(src, src + 0x10, src[0x27], q, 1);
    return fn_8008C058(q, src, ifx, 0);
}

/* A queued-packet list (fn_80081C44). */
typedef struct Nd6Queue {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 mCount;
    /* 0x08 */ s32 mLen;
    /* 0x0C */ struct {
        /* 0x0 */ s16 mLen;
        /* 0x2 */ u8 unk2[2];
        /* 0x4 */ u8 mData[8];
    } mEnt[1];
} Nd6Queue;

/* Sends the packet held for neighbour e now that its address is known. */
static inline void Nd6FlushQueued(u8 *e) {
    Nd6Queue *q;

    if ((q = fn_80081C44()) == NULL) {
        return;
    }
    q->mCount = 0;
    q->mLen = *(s16 *)(*(u8 **)(e + 0x10) + 0x30);
    q->mEnt[q->mCount].mLen = *(s16 *)(*(u8 **)(e + 0x10) + 0x30);
    fn_800818FC(q->mEnt[q->mCount].mData, *(s32 *)(*(u8 **)(e + 0x10) + 0x34));
    q->mCount += 1;
    fn_8008C058(q, *(u8 **)(e + 0x10) + 8, *(s16 *)(e + 8), e + 0x28);
    fn_80081BF8(q);
}

u8 *fn_800931D8(arg0, arg1, arg2, arg3)
    u32 arg0;
    u32 arg1;
    s16 arg2;
    s16 arg3;
{
    u8 *e;
    s32 len;

    if (arg0 == 0U) {
        return NULL;
    }
    if (arg2 == 0 || arg1 == 0U) {
        return NULL;
    }
    if ((e = fn_800933D8(arg0, arg1, arg2)) == NULL) {
        return NULL;
    }
    switch (*(s16 *)(e + 6)) {
    case 0:
        e[3] = 1;
    case 1:
        fn_80074960(e + 0x16, (void *)arg0, 0x10);
        len = arg2;
        if ((u32)len > 0x20U) {
            len = 0x20;
        }
        *(s16 *)(e + 0x26) = (s16)len;
        fn_80074960(e + 0x28, (void *)arg1, *(s16 *)(e + 0x26));
        *(s16 *)(e + 4) = 2;
        *(s16 *)(e + 0xA) = *(s16 *)(lbl_804A2330 + 0x24);
        *(s16 *)(e + 8) = arg3;
        break;
    case 2:
        len = arg2;
        if ((u32)len > 0x20U) {
            len = 0x20;
        }
        *(s16 *)(e + 0x26) = (s16)len;
        fn_80074960(e + 0x28, (void *)arg1, *(s16 *)(e + 0x26));
        if (*(s16 *)(e + 4) == 0 && *(u8 **)(e + 0x10) != NULL) {
            Nd6FlushQueued(e);
            (*(u8 **)(e + 0x10))[3] = 0;
            *(u8 **)(e + 0x10) = NULL;
        }
        *(s16 *)(e + 4) = 2;
        *(s16 *)(e + 0xA) = *(s16 *)(lbl_804A2330 + 0x24);
        *(s16 *)(e + 8) = arg3;
        break;
    case 3:
        *(s16 *)(e + 8) = arg3;
        break;
    }
    return e;
}

u8 *fn_800933D8(s32 arg0, s32 arg1, s16 arg2) {
    u8 *e;
    s16 n;
    u8 *best1;
    u8 *best2;
    u8 *free;
    s16 min1;
    s16 min2;
    s16 init;

    best2 = NULL;
    free = NULL;
    init = FIELD(lbl_804A2330, s16 *, 0x24);
    min1 = init;
    min2 = init;
    if (arg0 == 0) {
        return NULL;
    }
    n = FIELD(lbl_804A2330, s16 *, 2);
    e = FIELD(lbl_804A2330, u8 **, 0xC);
    for (; n > 0; n--, e += 0x48) {
        if (e[3] != 1) {
            if (free == NULL) {
                free = e;
            }
            continue;
        }
        if (fn_80074920(e + 0x16, arg0, 0x10) == 0) {
            if (arg2 == 0) {
                if (*(s16 *)(e + 0x26) != 0) {
                    *(s16 *)(e + 6) = 2;
                } else {
                    *(s16 *)(e + 6) = 3;
                }
            } else if (*(s16 *)(e + 0x26) != arg2 || fn_80074920(e + 0x28, arg1, arg2) != 0) {
                *(s16 *)(e + 6) = 2;
            } else {
                *(s16 *)(e + 6) = 3;
            }
            return e;
        }
        switch (*(s16 *)(e + 4)) {
        case 2:
            if (*(s16 *)(e + 0xA) < min2) {
                best2 = e;
                min2 = *(s16 *)(e + 0xA);
            }
            break;
        default:
            if (*(s16 *)(e + 0xA) < min1) {
                best1 = e;
                min1 = *(s16 *)(e + 0xA);
            }
            break;
        }
    }
    if (free != NULL) {
        *(s16 *)(free + 6) = 0;
        return free;
    }
    if (best2 != NULL) {
        *(s16 *)(best2 + 6) = 1;
        return best2;
    }
    *(s16 *)(best1 + 6) = 1;
    return best1;
}

u8 *fn_8009356C(s32 arg0) {
    s16 n;
    u8 *e;
    u8 *match;
    u8 *best;

    match = NULL;
    best = NULL;
    n = FIELD(lbl_804A2330, s16 *, 4);
    e = FIELD(lbl_804A2330, u8 **, 0x10);
    for (; n > 0; n--, e += 0x24) {
        if (e[3] == 1) {
            if (fn_80074920(e + 0x14, arg0, 0x10) == 0) {
                match = e;
                *(s16 *)(e + 6) += 1;
            } else if (best == NULL) {
                best = e;
            } else if (*(s16 *)(e + 6) <= *(s16 *)(best + 6)) {
                best = e;
            }
        }
    }
    if (best == NULL) {
        return match;
    }
    return best;
}

/* A default router (0x24 bytes). */
typedef struct Nd6Router {
    /* 0x00 */ u8 unk0[3];
    /* 0x03 */ u8 mUsed;
    /* 0x04 */ s16 mLife;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s16 mPref;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 mReachable;
    /* 0x10 */ s32 mRetrans;
    /* 0x14 */ u8 mAddr[0x10];
} Nd6Router;

/* The parts of a router advertisement used here. */
typedef struct Nd6Ra {
    /* 0x0 */ u8 unk0[6];
    /* 0x6 */ s16 mPref;
    /* 0x8 */ u32 mReachable;
    /* 0xC */ u32 mRetrans;
} Nd6Ra;

/* The neighbour-discovery state (lbl_804A2330) as used here. */
typedef struct Nd6Glob {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s16 mRouterMax;
    /* 0x06 */ u8 unk6[0xA];
    /* 0x10 */ Nd6Router *mRouters;
    /* 0x14 */ u8 unk14[0x10];
    /* 0x24 */ s16 mPrefLimit;
    /* 0x26 */ s16 mReachableSec;
    /* 0x28 */ s16 mRetransSec;
    /* 0x2A */ s16 mRetransSec1;
} Nd6Glob;

/* Adds or refreshes the default router addr from advertisement ra: a free
 * slot, else the entry with the lowest preference. */
s32 fn_80093630(s32 addr, u8 *arg1, s16 life) {
    Nd6Glob *g = (Nd6Glob *)lbl_804A2330;
    Nd6Ra *ra = (Nd6Ra *)arg1;
    s16 n;
    Nd6Router *e;
    Nd6Router *lo;
    Nd6Router *fr;
    s16 best;

    fr = 0;
    best = g->mPrefLimit;
    n = g->mRouterMax;
    e = g->mRouters;
    for (; n > 0; n--, e++) {
        if (e->mUsed != 1) {
            if (fr == 0) {
                fr = e;
            }
            continue;
        }
        if (fn_80074920(e->mAddr, addr, 0x10) == 0) {
            e->mLife = life;
            e->mPref = ra->mPref;
            if (ra->mReachable != 0) {
                e->mReachable = ra->mReachable;
            }
            if (ra->mRetrans != 0) {
                e->mRetrans = ra->mRetrans;
            }
            return 0;
        }
        if (e->mPref < best) {
            lo = e;
            best = e->mPref;
        }
    }
    if (fr != 0) {
        fr->mUsed = 1;
        e = fr;
    } else if (lo != 0) {
        e = lo;
    } else {
        return -0x10E;
    }
    fn_80074960(e->mAddr, (void *)addr, 0x10);
    e->mLife = life;
    e->mPref = ra->mPref;
    if (ra->mReachable != 0) {
        e->mReachable = ra->mReachable;
        g->mReachableSec = e->mReachable / 1000;
    }
    if (ra->mRetrans != 0) {
        e->mRetrans = ra->mRetrans;
        g->mRetransSec = e->mRetrans / 1000;
        g->mRetransSec1 = e->mRetrans / 1000 + 1;
    }
    return 0;
}

/* The neighbour entry whose router is r (0: none). */
static inline u8 *Nd6FindByRouter(u8 *st, u8 *r) {
    u8 *e;
    s16 n;

    n = *(s16 *)(st + 2);
    e = *(u8 **)(st + 0xC);
    for (; n > 0; n--, e += 0x48) {
        if (e[3] == 1 && *(u8 **)(e + 0x10) == r) {
            return e;
        }
    }
    return 0;
}

u8 *fn_800937E0(void) {
    u8 *st;
    u8 *free;
    s16 n;
    u8 *e;
    u8 *best;
    s16 min;

    st = lbl_804A2330;
    min = *(s16 *)(st + 0x24);
    free = NULL;
    n = *(s16 *)(st + 0);
    e = *(u8 **)(st + 8);
    for (; n > 0; n--, e += 0x38) {
        if (e[3] != 1) {
            if (free == NULL) {
                free = e;
            }
        } else if (*(s16 *)(e + 4) < min) {
            best = e;
            min = *(s16 *)(e + 4);
        }
    }
    if (free != NULL) {
        free[3] = 1;
        return free;
    }
    e = Nd6FindByRouter(st, best);
    if (e != NULL) {
        *(u8 **)(e + 0x10) = 0;
    }
    return best;
}

/* The IPv6 interface settings fn_800938A8 defaults (only the fields set here). */
typedef struct Nd6Params {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s16 mMtu;
    /* 0x16 */ u8 unk16[6];
    /* 0x1C */ s16 m1C;
    /* 0x1E */ s16 m1E;
    /* 0x20 */ s16 m20;
    /* 0x22 */ s16 m22;
    /* 0x24 */ s16 m24;
    /* 0x26 */ s16 m26;
    /* 0x28 */ s16 m28;
    /* 0x2A */ s16 m2A;
    /* 0x2C */ s16 m2C;
} Nd6Params;

void fn_800938A8(u8 *arg0) {
    Nd6Params *p = (Nd6Params *)arg0;

    if (p->mMtu == 0) {
        p->mMtu = 0x5DC;
    }
    if (p->m1C == 0) {
        p->m1C = 3;
    }
    if (p->m1E == 0) {
        p->m1E = 3;
    }
    if (p->m20 == 0) {
        p->m20 = 1;
    }
    if (p->m22 == 0) {
        p->m22 = 3;
    }
    if (p->m24 == 0) {
        p->m24 = 0x1900;
    }
    if (p->m26 == 0) {
        p->m26 = 0x1E;
    }
    if (p->m28 == 0) {
        p->m28 = 1;
    }
    if (p->m2A == 0) {
        p->m2A = p->m28 + 1;
    }
    if (p->m2C == 0) {
        p->m2C = 6;
    }
}
