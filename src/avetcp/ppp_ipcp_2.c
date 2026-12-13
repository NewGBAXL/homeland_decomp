/* AVE-TCP: ppp_ipcp_2 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s32 ppp_open_mode;
extern u8 lcp_reject[];
extern u8 lcp_nak[];
extern u8 lcp_ack[];
extern u8 lcp_request[];
extern u8 lcp_makereq[];
extern u8 lbl_800F543C[];
extern u8 lbl_800F5450[];
extern u8 lbl_804A0BE8[];
extern u8 lbl_804A1FE8[];
extern u8 lbl_804D8B80;
extern u8 lbl_804D8B84;
extern const char lbl_804D9F30[4]; // (.sdata2)

s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 ppp_is_abort();
s32 PP_chap_remote();
s32 PP_chap_local();
s32 PP_chap_down();
s32 PP_doppp_active();
s32 PP_fsm_init();
s32 PP_fsm_close();
s32 PP_fsm_down();
s32 PP_fsm_start();
s32 PP_fsm_reset();
s32 PP_fsm_send();
s16 PP_ntohopt();
s32 dolcp_auth();
s16 PP_pullup();
u16 PP_len_p();
u32 PP_alloc_mbuf_work();
u16 PP_get16();
s32 PP_get32();
void * PP_put16();
u8 * PP_put32();
s32 PP_pap_remote();
s32 PP_pap_local();
s32 PP_pap_down();
s32 PP_timerproc();
s32 ppp_iostatus();

s32 ipcp_reject(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_nak(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_ack(u8 *arg0, u8 *arg1, u32 arg2);
/* The option-negotiation state ipcp_request works on (only the fields used). */
typedef struct PppOptCtx {
    u8 unk0[0x4C];
    u8 m4C[0x74 - 0x4C];
    s16 mMask; /* 0x74: the option kinds seen */
} PppOptCtx;

/* IPCP option parsing (ipcp_check): the negotiated addresses ... */
typedef struct IpcpCtx {
    u8 unk0[0x8];
    s32 m8;   /* 0x08 */
    s32 mC;   /* 0x0C */
    u8 unk10[0x8];
    s32 m18;  /* 0x18 */
    s32 m1C;  /* 0x1C */
    s32 m20;  /* 0x20 */
    s32 m24;  /* 0x24 */
    u8 unk28[0x4];
    s32 m2C;  /* 0x2C */
    s32 m30;  /* 0x30 */
    u8 unk34[0x20];
    s32 m54;  /* 0x54 */
    s32 m58;  /* 0x58 */
    u8 unk5C[0x8];
    s32 m64;  /* 0x64 */
    s32 m68;  /* 0x68 */
    s32 m6C;  /* 0x6C */
    s32 m70;  /* 0x70 */
    u8 unk74[0x4];
    s32 m78;  /* 0x78 */
    s32 m7C;  /* 0x7C */
    u8 unk80[0x8];
    s32 m88;  /* 0x88 */
    s32 m8C;  /* 0x8C */
} IpcpCtx;

typedef struct IpcpOpts {
    s16 mMask;     /* 0x00: the options allowed */
    u8 unk2[2];
    s16 m4;        /* 0x04 */
    u8 unk6[0xA];
    s16 m10;       /* 0x10: the default compression */
    s16 m12;
    u8 m14;
    u8 unk15[0x13];
    s16 m28;       /* 0x28 */
    u8 unk2A[2];
    s32 mAddr;     /* 0x2C */
    s32 mAddr2;    /* 0x30 */
    s16 mProto;    /* 0x34: the compression protocol (0x2D: VJ) */
    s16 mSlots;    /* 0x36 */
    u8 mCompSlot;  /* 0x38 */
    u8 unk39[3];
    s32 mDns1;     /* 0x3C */
    s32 mDns2;     /* 0x40 */
} IpcpOpts;

#define READ32(rd) ((s16) PP_pullup((rd), &lbl_804D8B80, 4) != 4 ? 0 : PP_get32(&lbl_804D8B80))
#define READ16(rd) ((s16) PP_pullup((rd), &lbl_804D8B80, 2) != 2 ? -1 : (u16) PP_get16(&lbl_804D8B80))
#define READ8(rd) ((s16) PP_pullup((rd), &lbl_804D8B84, 1) != 1 ? -1 : (s16) lbl_804D8B84)

s16 ipcp_request(u8 *arg0, u8 *arg1, s32 arg2);
s32 ipcp_check(s32 arg0, IpcpCtx *ctx, IpcpOpts *o, u8 *arg3, s16 arg4);
u32 ipcp_makereq(u8 *arg0);
void ipcp_makeoptions(u8 *arg0, s32 arg1, s16 arg2);
void ipcp_option(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4);
s32 PP_lcp_monitor(struct PppFsmHead *fsm);
void PP_lcp_init(u8 *arg0);
s32 PP_dolcp_open(u8 *arg0, u8 *arg1);
void lcp_free(void);
void lcp_opening(u8 *arg0);
void ppp_ready(u8 *arg0);
void lcp_closing(u8 *arg0);
void lcp_stopping(void);
void lcp_starting(u8 *arg0);
void lcp_reset(u8 *arg0);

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

s32 ipcp_reject(u8 *arg0, u8 *arg1, s32 arg2) {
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
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x28) & (1 << OptKind(opt[0])))) {
            return -1;
        }
        n = opt[1] - 2;
        while (n-- > 0) {
            if ((PP_pullup(&arg2, &lbl_804D8B84, 1) != 1 ? -1 : (s16)lbl_804D8B84) == -1) {
                return -1;
            }
        }
        *(s16 *)(st + 0x28) &= ~(1 << OptKind(opt[0]));
    }
    return 0;
}



s32 ipcp_nak(u8 *arg0, u8 *arg1, s32 arg2) {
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
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        if (!(*(s16 *)(st + 0x28) & (1 << OptKind(opt[0])))) {
            *(s16 *)(st + 0x28) |= 1 << OptKind(opt[0]);
        }
        r = ipcp_check((s32)&arg2, (IpcpCtx *)st, (IpcpOpts *)st2, opt, 0);
        if (r == -1) {
            return -1;
        }
        if (r == 4) {
            *(s16 *)(st + 0x28) &= ~(1 << OptKind(opt[0]));
        }
    }
    return 0;
}



s32 ipcp_ack(u8 *arg0, u8 *arg1, u32 arg2) {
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
    buf = PP_alloc_mbuf_work(0);
    if (buf == 0) {
    } else {
        ipcp_makeoptions((u8 *)&buf, (s32)(st + 0x28), *(s16 *)(st + 0x28));
        copy = buf;
    }
    cur = copy;
    if (*(s16 *)(arg1 + 2) != (u16)PP_len_p(cur)) {
        bad = 1;
    } else {
        while ((c = PP_pullup(&cur, &lbl_804D8B84, 1) != 1 ? -1 : (s16)lbl_804D8B84) != -1) {
            d = PP_pullup(&arg2, &lbl_804D8B84, 1) != 1 ? -1 : (s16)lbl_804D8B84;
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



s16 ipcp_request(u8 *arg0, u8 *arg1, s32 arg2) {
    s16 best;
    s32 result;
    PppOptCtx *ctx;
    s32 left;
    u8 opt[4];
    s16 rc;
    u32 type;
    s32 inRange;
    u8 n;

    best = 2;
    ctx = FIELD(arg0, PppOptCtx **, 0x30);
    left = FIELD(arg1, s16 *, 2);
    result = 0;
    ctx->mMask = 0;
    while (left > 0 && PP_ntohopt(opt, &arg2) != -1) {
        left -= opt[1];
        if (left < 0) {
            return -1;
        }
        rc = ipcp_check((s32) &arg2, (IpcpCtx *) ctx, (IpcpOpts *) ctx->m4C, opt, 1);
        if (rc == -1) {
            return -1;
        }
        if (rc < best) {
            continue;
        }
        if (rc > best) {
            result = 0;
            best = rc;
        }
        if (rc != 4) {
            type = opt[0];
            if (type < 8) {
            } else {
                inRange = 0;
                if (type >= 0x80 && type < 0x90) {
                    inRange = 1;
                }
                if (inRange) {
                    type -= 0x78;
                } else {
                    type = 0;
                }
            }
            ctx->mMask |= 1 << type;
        }
        ipcp_option((u8 **) &result, (u8 *) &ctx->mMask, opt[0], opt[1], (s32) &arg2);
    }
    if (best == 3) {
        n = arg0[6];
        if (n != 0) {
            arg0[6] = n - 1;
        } else {
            best = 4;
        }
    }
    PP_fsm_send(arg0, (u8) best, FIELD(arg1, u8 *, 1), result);
    return best != 2;
}



s32 ipcp_check(s32 arg0, IpcpCtx *ctx, IpcpOpts *o, u8 *arg3, s16 arg4) {
    s32 t;
    s32 rc;
    s16 left;
    s16 v;
    u32 type;
    s32 inRange;

    rc = 2;
    left = arg3[1] - 2;
    switch (arg3[0]) {
    case 1:
        o->mAddr = READ32(arg0);
        o->mAddr2 = READ32(arg0);
        left -= 8;
        if (arg4 == 0) {
            if (ctx->m54 != 0) {
                ctx->m30 = ctx->m54;
            }
            if (ctx->m8 != 0) {
                ctx->m2C = ctx->m8;
            }
        } else {
            t = ctx->m54;
            if (ctx->m78 == t) {
                if (t == 0) {
                    rc = 4;
                }
            } else if (t == 0) {
                ctx->m30 = ctx->m78;
            } else {
                ctx->m78 = t;
                rc = 3;
            }
            t = ctx->m8;
            if (ctx->m7C == t) {
                if (t == 0) {
                    rc = 4;
                }
            } else if (t == 0) {
                ctx->m2C = ctx->m7C;
            } else {
                ctx->m7C = t;
                rc = 3;
            }
        }
        break;
    case 2:
        o->mProto = READ16(arg0);
        left -= 2;
        if (!(o->mMask & 4)) {
            if (o->mProto == 0x2D) {
                v = READ8(arg0);
                if (v == -1) {
                    return -1;
                }
                o->mSlots = v + 1;
                v = READ8(arg0);
                if (v == -1) {
                    return -1;
                }
                o->mCompSlot = v;
            }
            o->m28 = o->m4 | 4;
            rc = 4;
        } else {
            switch (o->mProto) {
            case 0x2D:
                v = READ8(arg0);
                if (v == -1) {
                    return -1;
                }
                v = v + 1;
                o->mSlots = v;
                if ((s16) v < 1) {
                    o->mSlots = 1;
                    rc = 3;
                } else if (o->mSlots > 16) {
                    o->mSlots = 16;
                    rc = 3;
                }
                v = READ8(arg0);
                if (v == -1) {
                    return -1;
                }
                o->mCompSlot = v;
                if ((u8) v > 1) {
                    o->mCompSlot = 1;
                    rc = 3;
                }
                left -= 2;
                break;
            default:
                if (o->m4 & 4) {
                    o->mProto = o->m10;
                    o->mSlots = o->m12;
                    o->mCompSlot = o->m14;
                } else {
                    o->mProto = 0x2D;
                    o->mSlots = 16;
                    o->mCompSlot = 1;
                }
                rc = 3;
                break;
            }
        }
        break;
    case 3:
        o->mAddr = READ32(arg0);
        left -= 4;
        if (arg4 == 0) {
            ctx->m8 = o->mAddr;
            ctx->m58 = o->mAddr;
        } else if (o->mAddr != 0) {
            ctx->m54 = o->mAddr;
            ctx->mC = o->mAddr;
        } else {
            ctx->m78 = ctx->m54;
            rc = 3;
        }
        break;
    case 0x81:
        o->mDns1 = READ32(arg0);
        left -= 4;
        if (arg4 == 0) {
            ctx->m18 = o->mDns1;
            ctx->m6C = o->mDns1;
        } else if (o->mDns1 != 0) {
            ctx->m64 = o->mDns1;
            ctx->m20 = o->mDns1;
        } else {
            ctx->m88 = ctx->m64;
            rc = 3;
        }
        break;
    case 0x83:
        o->mDns2 = READ32(arg0);
        left -= 4;
        if (arg4 == 0) {
            ctx->m1C = o->mDns2;
            ctx->m70 = o->mDns2;
        } else if (o->mDns2 != 0) {
            ctx->m68 = o->mDns2;
            ctx->m24 = o->mDns2;
        } else {
            ctx->m8C = ctx->m68;
            rc = 3;
        }
        break;
    default:
        rc = 4;
        break;
    }
    type = arg3[0];
    if (type < 8) {
    } else {
        inRange = 0;
        if (type >= 0x80 && type < 0x90) {
            inRange = 1;
        }
        if (inRange) {
            type -= 0x78;
        } else {
            type = 0;
        }
    }
    if (!(o->mMask & (1 << type))) {
        rc = 4;
    }
    if (left < 0) {
        return -1;
    }
    if (arg4 == 0 && left > 0) {
        while (left-- > 0) {
            if (READ8(arg0) == -1) {
                return -1;
            }
        }
    }
    return rc;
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
        *buf = PP_alloc_mbuf_work(0);
        if (*buf == 0) {
            return;
        }
    }
    len = lbl_800F543C + 1;
    m = mask;
    for (i = 1; i < 0x20; i++, len++) {
        if (m & (1 << i)) {
            ipcp_option((u8 **)buf, (u8 *)maskp, OptCode(i), *len, 0);
        }
    }
}


u32 ipcp_makereq(u8 *arg0) {
    u32 buf;
    u8 *st;

    st = FIELD(arg0, u8 **, 0x30);
    buf = 0;
    buf = PP_alloc_mbuf_work(0);
    if (buf == 0) {
        return 0;
    }
    OptAddAll(&buf, (s32)(st + 0x28), *(s16 *)(st + 0x28));
    return buf;
}



void ipcp_makeoptions(u8 *arg0, s32 arg1, s16 arg2) {
    OptAddAll((u32 *)arg0, arg1, arg2);
}



void ipcp_option(u8 **arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4) {
    u8 *p;
    u8 *blk;
    s16 n;
    u8 *q;

    n = arg3 - 2;
    if (*arg0 != 0) {
        blk = *arg0;
    } else {
        blk = (u8 *)PP_alloc_mbuf_work(0);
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
    case 1:
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 4));
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 8));
        n -= 8;
        break;
    case 2:
        if (*(s16 *)(arg1 + 0xC) == 0x2D) {
            q = (u8 *)PP_put16(p, *(s16 *)(arg1 + 0xC));
            p = q;
            *p++ = *(s16 *)(arg1 + 0xE) - 1;
            *p++ = arg1[0x10];
            n -= 4;
        }
        break;
    case 3:
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 4));
        n -= 4;
        break;
    case 0x81:
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 0x14));
        n -= 4;
        break;
    case 0x83:
        p = (u8 *)PP_put32(p, *(u32 *)(arg1 + 0x18));
        n -= 4;
        break;
    }
    while (n-- > 0) {
        *p++ = PP_pullup(arg4, &lbl_804D8B84, 1) != 1 ? -1 : (s16)lbl_804D8B84;
    }
    *(u16 *)(blk + 4) += arg3;
}
